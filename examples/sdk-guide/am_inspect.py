#!/usr/bin/env python3
"""Read-only structural survey of line-oriented A:M text, tested on 19.5 samples.

No writes, link resolution, host calls, XML normalization or binary interpretation.
Each record keeps the original bytes (including line terminator) and byte offset.
Unknown row layouts remain opaque. The checks cover selected fields only.
"""
from __future__ import annotations
from collections import Counter
from dataclasses import dataclass
from pathlib import Path
import argparse
import hashlib
import math
import json
import re
import sys

ROOTS = {'.mdl': 'MODELFILE', '.act': 'ACTIONFILE', '.prj': 'PROJECT',
         '.cho': 'CHORFILE', '.mat': 'MATERIALFILE'}
TAG = re.compile(r'<(/?)([^<>]+)>(.*)')
KEY = re.compile(r'([^=<>]+)=(.*)')

@dataclass(frozen=True)
class Record:
    line: int
    offset: int
    path: tuple[str, ...]
    kind: str
    label: str
    value: str
    raw: bytes

def records(data: bytes):
    """Yield exact physical records. String comparisons are ASCII-oriented."""
    if b'\x00' in data:
        raise ValueError("NUL byte. Binary or wide-character files are unsupported")
    if not data.removeprefix(b'\xef\xbb\xbf').lstrip().startswith(b'<'):
        raise ValueError("Expected line-oriented A:M text starting with a tag")
    stack = []
    seen = False
    off = 0
    for n, raw in enumerate(data.splitlines(keepends=True), 1):
        buf = raw.removeprefix(b'\xef\xbb\xbf') if n == 1 else raw
        s = buf.decode('utf-8', 'surrogateescape').strip()
        kind, label, value = 'raw', '', s
        if m := TAG.fullmatch(s):
            slash, label, value = m.groups()
            if slash:
                if not stack or label != stack[-1]:
                    raise ValueError(f"line {n}: unexpected </{label}> under {stack[-1:]}")
                kind = 'end'
            else:
                if not stack:
                    if seen or label not in ROOTS.values():
                        raise ValueError(f"line {n}: unsupported or extra root <{label}>")
                    seen = True
                stack.append(label)
                kind = 'begin'
        elif s and not stack:
            raise ValueError(f"line {n}: data outside root")
        elif m := KEY.fullmatch(s):
            kind = 'key'
            label, value = m.groups()
            label = label.strip()
        yield Record(n, off, tuple(stack), kind, label, value, raw)
        if kind == 'end':
            stack.pop()
        off += len(raw)
    if stack or not seen:
        raise ValueError(f"missing or unfinished root, open blocks {stack[-6:]}")

def inspect_bytes(data: bytes, name='<bytes>'):
    counts, totals = Counter(), Counter()
    report = {'name': name, 'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest(),
              'tags': counts, 'metrics': totals, 'models': [], 'actions': [],
              'instances': [], 'links': [], 'offsets': [], 'observations': []}
    digest = hashlib.sha256()
    model = action = None
    refs, ids = [], set()
    def note(r, text):
        totals['notes'] += 1
        if len(report['observations']) < 25:
            report['observations'].append(f"line {r.line}: {text}")
    for r in records(data):
        digest.update(r.raw)
        p, k, v = r.path, r.label, r.value
        if not p:
            continue
        if r.kind == 'begin':
            counts[k] += 1
            if len(p) == 1:
                report['root'] = k
                ext = Path(name).suffix.lower()
                if ext in ROOTS and ROOTS[ext] != k:
                    note(r, 'extension and root disagree')
            if v.strip():
                totals['headers_with_payload'] += 1
            if k == 'MODEL' and p[-2:] == ('OBJECTS','MODEL'):
                model = {'line': r.line, 'Name': '', 'cp_ids': 0, 'mesh_splines': 0,
                         'patch_rows': 0, 'segments': 0, 'groups': 0}
                report['models'].append(model)
                refs, ids = [], set()
            elif k == 'ACTION' and p[-2:] == ('ACTIONS','ACTION'):
                action = {'line': r.line, 'curves': 0, 'key_rows': 0}
                report['actions'].append(action)
            if model is not None and k in {'SEGMENT','GROUP'}:
                model[k.lower()+'s'] += 1
            if k == 'SPLINE':
                if p[-2] == 'MESH':
                    totals['mesh_splines'] += 1
                    if model is not None:
                        model['mesh_splines'] += 1
                elif p[-2].endswith('CHANNELDRIVER'):
                    totals['channel_splines'] += 1
                    if action is not None:
                        action['curves'] += 1
                else:
                    totals['other_splines'] += 1
        elif r.kind == 'end':
            if p[-2:] == ('OBJECTS','MODEL') and model is not None:
                model['cp_ids'] = len(ids)
                for rec, ref in refs:
                    if ref not in ids:
                        note(rec, f"unresolved candidate CP ID {ref} in {model['Name']}")
                model = None
            if p[-2:] == ('ACTIONS','ACTION'):
                action = None
        elif r.kind == 'key':
            if len(p) == 1 and k in {'ProductVersion','Release','FPS'}:
                report[k] = v
            if model is not None and p[-2:] == ('OBJECTS','MODEL') and k == 'Name':
                model[k] = v
            if action is not None and p[-1] == 'ACTION' and k in {'Name','DefaultModel','PlayRange','Frames'}:
                action[k] = v
            if k.startswith('Linked'):
                report['links'].append([r.line, k, v])
            if k == 'Cache' and p[-1].endswith('SHORTCUT'):
                report['instances'].append([r.line, p[-1], v])
            if k == 'FileInfoPos':
                try:
                    pos = int(v)
                except ValueError:
                    pos = -1
                ok = pos >= 0 and data.startswith(b'<FileInfo>', pos)
                report['offsets'].append([r.line, pos, ok])
                if not ok:
                    note(r, "FileInfoPos does not point to <FileInfo> in these bytes")
        elif v:
            a = v.split()
            if p[-1] == 'SPLINE' and p[-2].endswith('CHANNELDRIVER'):
                totals['channel_rows'] += 1
                if action is not None:
                    action['key_rows'] += 1
            elif p[-2:] == ('MESH','SPLINE'):
                totals['mesh_rows'] += 1
                if model is None:
                    continue
                try:
                    if len(a) < 4 or a[1] not in ('0','1'):
                        raise ValueError
                    int(a[0])  # keep unknown flags opaque, require a numeric field
                    ident = int(a[2])
                    if a[1] == '1':
                        ref = int(a[3])
                        tail = a[4:]
                    else:
                        if len(a) < 6 or not all(math.isfinite(float(x)) for x in a[3:6]):
                            raise ValueError
                        tail = a[6:]
                    if tail != ['.', '.'] and (len(tail) != 6 or
                            not all(math.isfinite(float(x)) for x in tail)):
                        raise ValueError
                    if ident in ids:
                        note(r, f"duplicate candidate CP ID {ident}")
                    ids.add(ident)
                    if a[1] == '1':
                        refs.append((r, ref))
                        totals['reference_rows'] += 1
                    else:
                        totals['position_rows'] += 1
                except ValueError:
                    note(r, 'unrecognized mesh row kept opaque')
            elif model is not None and (p[-2:] == ('MESH','PATCHES') or p[-1] in ('CPS','NONSKINNEDCPS')):
                if p[-1] == 'PATCHES':
                    model['patch_rows'] += 1
                    totals['patch_rows'] += 1
                    if len(a) != 5:
                        note(r, "patch outside the sampled four-slot layout")
                        continue
                    a = a[1:]
                try:
                    refs.extend((r, ref) for ref in list(map(int, a)))
                except ValueError:
                    note(r, 'non-integer reference list kept opaque')
    report['record_bytes_match'] = digest.hexdigest() == report['sha256']
    return report

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('files', nargs='+', type=Path)
    parser.add_argument('--json', action='store_true', help='include tag counts, paths and offsets')
    args = parser.parse_args()
    out = []
    status = 0
    for path in args.files:
        try:
            r = inspect_bytes(path.read_bytes(), path.name)
            if r['observations']:
                status = max(status, 1)
        except (OSError,ValueError) as e:
            r = {'name':path.name, 'error':str(e)}
            status = 2
        out.append(r)
        if args.json:
            continue
        if 'error' in r:
            print(path.name, r['error'], file=sys.stderr)
            continue
        print(f"{path.name}  {r['root']}  v{r.get('ProductVersion','?')}  {r['bytes']:,} bytes")
        for group in ('models','actions'):
            for obj in r[group]:
                print(' ', json.dumps(obj, ensure_ascii=True))
        print('  metrics', dict(r['metrics']), 'cache paths', len(r['instances']),
              'linked labels', len(r['links']), 'offset tests', len(r['offsets']),
              'record bytes match', r['record_bytes_match'])
        for note in r['observations']:
            print('  ?',note)
    if args.json:
        print(json.dumps(out, indent=2))
    return status

if __name__ == '__main__':
    sys.exit(main())
