"""Compile the production GLB/quad core, then exercise binary fixtures and failures."""
import copy
import hashlib
import itertools
import json
import math
import os
from pathlib import Path
import random
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parents[1]
SOURCE = HERE / 'plugins/AMGLBImport'
sys.path.insert(0, str(HERE))
from build import visual_studio_environment


def fixture(points=None, indices=None):
    points = points or [(0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)]
    if indices is None:
        indices = [0, 1, 2, 0, 2, 3]
    binary = b''.join(struct.pack('<3f', *p) for p in points)
    offset = len(binary)
    binary += struct.pack('<' + 'I' * len(indices), *indices)
    data = {'asset': {'version': '2.0'}, 'buffers': [{'byteLength': len(binary)}],
            'bufferViews': [{'buffer': 0, 'byteLength': offset},
                            {'buffer': 0, 'byteOffset': offset, 'byteLength': len(indices) * 4}],
            'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': len(points), 'type': 'VEC3'},
                          {'bufferView': 1, 'componentType': 5125, 'count': len(indices), 'type': 'SCALAR'}],
            'meshes': [{'primitives': [{'attributes': {'POSITION': 0}, 'indices': 1}]}],
            'nodes': [{'mesh': 0, 'name': 'Test part'}], 'scenes': [{'nodes': [0]}], 'scene': 0}
    return data, binary


def sparse_overlay(data, binary, accessor, indices, values, index_type=5121):
    # Use both view and accessor offsets. Sparse data is packed independently
    # of the byteStride on the base vertex buffer.
    fmt = {5121: 'B', 5123: 'H', 5125: 'I'}[index_type]
    first = len(data['bufferViews'])
    for payload in (struct.pack('<' + fmt * len(indices), *indices), values):
        binary += b'\0' * (-len(binary) % 4)
        data['bufferViews'].append({'buffer': 0, 'byteOffset': len(binary),
                                    'byteLength': 4 + len(payload)})
        binary += b'\0' * 4 + payload
    data['buffers'][0]['byteLength'] = len(binary)
    data['accessors'][accessor]['sparse'] = {
        'count': len(indices),
        'indices': {'bufferView': first, 'byteOffset': 4, 'componentType': index_type},
        'values': {'bufferView': first + 1, 'byteOffset': 4}}
    return binary


def encode(data, binary):
    header = json.dumps(data, separators=(',', ':')).encode()
    header += b' ' * (-len(header) % 4)
    binary += b'\0' * (-len(binary) % 4)
    return struct.pack('<III', 0x46546C67, 2, 28 + len(header) + len(binary)) + struct.pack('<II', len(header), 0x4E4F534A) + header + struct.pack('<II', len(binary), 0x004E4942) + binary


def color_grid(size=3, colors=None):
    points=[(x,y,0) for y in range(size+1) for x in range(size+1)]
    data,binary=fixture(points,[])
    data['bufferViews']=data['bufferViews'][:1]
    data['accessors']=data['accessors'][:1]
    data['meshes'][0]['primitives']=[]
    colors=colors if colors is not None else [int(x==size//2 and y==size//2) for y in range(size) for x in range(size)]
    for material in sorted(set(colors)):
        indices=[]
        for y in range(size):
            for x in range(size):
                if colors[y*size+x]!=material:continue
                a=y*(size+1)+x
                indices.extend([a,a+1,a+size+2,a,a+size+2,a+size+1])
        offset=len(binary);binary+=struct.pack('<'+'I'*len(indices),*indices)
        data['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':len(binary)-offset})
        accessor=len(data['accessors'])
        data['accessors'].append({'bufferView':len(data['bufferViews'])-1,'componentType':5125,'count':len(indices),'type':'SCALAR'})
        data['meshes'][0]['primitives'].append({'attributes':{'POSITION':0},'indices':accessor,'material':material})
    data['buffers'][0]['byteLength']=len(binary)
    data['materials']=[{'name':name,'pbrMetallicRoughness':{'baseColorFactor':color,'metallicFactor':0,'roughnessFactor':1}} for name,color in [('Red',[1,0,0,1]),('Blue',[0,0,1,1]),('Green',[0,1,0,1])]]
    return data,binary


def cube_sphere(div=4):
    points=[];lookup={};faces=[]
    for axis in range(3):
        a,b=[k for k in range(3) if k!=axis]
        for sign in [-1,1]:
            for j in range(div):
                for i in range(div):
                    quad=[]
                    for u,v in [(i,j),(i+1,j),(i+1,j+1),(i,j+1)]:
                        key=[0,0,0];key[axis]=sign*div;key[a]=2*u-div;key[b]=2*v-div;key=tuple(key)
                        if key not in lookup:
                            length=math.sqrt(sum(x*x for x in key));lookup[key]=len(points);points.append(tuple(x/length for x in key))
                        quad.append(lookup[key])
                    xyz=[points[k] for k in quad];u=[xyz[1][k]-xyz[0][k] for k in range(3)];v=[xyz[2][k]-xyz[0][k] for k in range(3)]
                    normal=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]]
                    if normal[axis]*sign<0:quad.reverse()
                    faces.extend([quad[0],quad[1],quad[2],quad[0],quad[2],quad[3]])
    return points,faces


def icosphere(level=1):
    phi=(1+math.sqrt(5))/2
    points=[(0,a,b*phi) for a in (-1,1) for b in (-1,1)]+[(a,b*phi,0) for a in (-1,1) for b in (-1,1)]+[(b*phi,0,a) for a in (-1,1) for b in (-1,1)]
    faces=[]
    for face in itertools.combinations(range(12),3):
        if not all(abs(sum((points[a][k]-points[b][k])**2 for k in range(3))-4)<1e-9 for a,b in itertools.combinations(face,2)):continue
        a,b,c=[points[i] for i in face];u=[b[k]-a[k] for k in range(3)];v=[c[k]-a[k] for k in range(3)]
        normal=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]]
        faces.append(face if sum(normal[k]*a[k] for k in range(3))>0 else (face[0],face[2],face[1]))
    def unit(point):
        length=math.sqrt(sum(v*v for v in point));return tuple(v/length for v in point)
    points=[unit(p) for p in points]
    for _ in range(level):
        edges={};result=[]
        def mid(a,b):
            key=tuple(sorted((a,b)))
            if key not in edges:
                edges[key]=len(points);points.append(unit(tuple((points[a][k]+points[b][k])*.5 for k in range(3))))
            return edges[key]
        for a,b,c in faces:
            ab,bc,ca=mid(a,b),mid(b,c),mid(c,a)
            result.extend([(a,ab,ca),(ab,b,bc),(ca,bc,c),(ab,bc,ca)])
        faces=result
    return points,[v for f in faces for v in f]


def colored_mesh(points,triangles,materials):
    data,binary=fixture(points,[])
    data['bufferViews']=data['bufferViews'][:1];data['accessors']=data['accessors'][:1];data['meshes'][0]['primitives']=[]
    for material in sorted(set(materials)):
        indices=[v for face,m in zip(triangles,materials) if m==material for v in face]
        offset=len(binary);binary+=struct.pack('<'+'I'*len(indices),*indices)
        data['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':len(binary)-offset})
        accessor=len(data['accessors']);data['accessors'].append({'bufferView':len(data['bufferViews'])-1,'componentType':5125,'count':len(indices),'type':'SCALAR'})
        data['meshes'][0]['primitives'].append({'attributes':{'POSITION':0},'indices':accessor,'material':material})
    data['buffers'][0]['byteLength']=len(binary)
    data['materials']=[{'pbrMetallicRoughness':{'baseColorFactor':c}} for c in ([1,0,0,1],[0,0,1,1],[0,1,0,1],[1,1,0,1])]
    return data,binary


def pipe_fixture(rows, sides=32, caps=False, reverse=False):
    points, indices = [], []
    for z, radius, x in rows:
        for j in range(sides):
            a=2*math.pi*j/sides
            points.append((x+radius*math.cos(a), radius*math.sin(a), z))
    def quad(a,b,c,d):
        if reverse:b,d=d,b
        indices.extend((a,b,c,a,c,d))
    for i in range(len(rows)-1):
        for j in range(sides):
            a=i*sides+j
            b=i*sides+(j+1)%sides
            quad(a,b,b+sides,a+sides)
    if caps:
        t=(len(rows)-1)*sides
        for j in range(sides//2-1):
            k=sides-1-j
            quad(j,k,k-1,j+1)
            quad(t+k,t+j,t+j+1,t+k-1)
    return fixture(points,indices)


class GLBImportTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        (HERE / '.work').mkdir(exist_ok=True)
        cls.temporary = tempfile.TemporaryDirectory(dir=HERE / '.work')
        cls.work = Path(cls.temporary.name)
        cls.env = None
        sources = [str(SOURCE / name) for name in ('CoreTests.cpp', 'GLBReader.cpp', 'QuadConversion.cpp', 'SplineRouting.cpp', 'MaterialGroups.cpp', 'DensityReduction.cpp', 'third_party/meshoptimizer/simplifier.cpp', 'third_party/meshoptimizer/allocator.cpp')]
        if os.name == 'nt':
            cls.env, _ = visual_studio_environment(cls.work, json.loads((HERE / 'toolchain.lock.json').read_text()))
            compiler = shutil.which('cl.exe', path=cls.env['PATH'])
            cls.executable = cls.work / 'core-tests.exe'
            command = [compiler, '/nologo', '/EHsc', '/std:c++20', '/W4', '/WX', '/sdl', *sources, '/Fe:' + str(cls.executable)]
        else:
            compiler = shutil.which('g++') or shutil.which('clang++')
            if not compiler:
                raise RuntimeError('A C++20 compiler is required for GLB tests')
            cls.executable = cls.work / 'core-tests'
            flags = ['-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-g'] if os.environ.get('AM_GLB_SANITIZE') else []
            command = [compiler, '-std=c++20', '-Wall', '-Wextra', '-Werror', *flags, *sources, '-o', str(cls.executable)]
        result = subprocess.run(command, cwd=cls.work, env=cls.env, capture_output=True, text=True, timeout=120)
        if result.returncode:
            raise RuntimeError(result.stdout + result.stderr)

    @classmethod
    def tearDownClass(cls):
        cls.temporary.cleanup()

    def run_file(self, data=None, binary=None, raw=None, valid=True, target=0, omit=False, name='fixture.glb', part=0, fit=False, save=None):
        path = self.work / name
        path.write_bytes(raw if raw is not None else encode(data, binary))
        args=[str(self.executable), str(path), str(target)]
        if omit or part or fit or save:args.append('omit' if omit else 'keep')
        if part or fit or save:args.append(str(part))
        if fit or save:args.append('fit' if fit else 'plain')
        if save:args.append(save)
        result = subprocess.run(args, cwd=self.work, env=self.env, capture_output=True, text=True, timeout=30 if target else 10)
        self.assertIn(result.returncode, (0, 1), result.stderr)
        self.assertNotIn('Sanitizer', result.stderr)
        if valid:
            self.assertEqual(result.returncode, 0, result.stderr)
            return json.loads(result.stdout)
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertTrue(result.stderr.strip())
        return result.stderr

    def test_loop_tail_is_visited_without_fetching_a_successor(self):
        subprocess.run([str(self.executable),'--walk'],cwd=self.work,env=self.env,check=True,timeout=10)

    def test_shared_position_buffers_only_retain_referenced_vertices(self):
        points=[(0,0,0),(1,0,0),(1,1,0),(0,1,0)]+[(k/16384,2,0) for k in range(16380)]
        data,binary=fixture(points)
        data['nodes']=[{'mesh':0,'translation':[3*k,0,0]} for k in range(24)]
        data['scenes'][0]['nodes']=list(range(24))
        p=self.run_file(data,binary)
        self.assertEqual((p['parts'],p['quads'],p['source_vertices']),(24,24,96))

    def check_mdl(self, summary):
        raw=(self.work/'fixture.mdl').read_bytes()
        self.assertEqual(int(re.search(rb'FileInfoPos=(\d+)',raw)[1]),raw.index(b'<FileInfo>'))
        self.assertNotIn(b'\n',raw.replace(b'\r\n',b''))
        self.assertNotIn(b'Name=BOGUS',raw)
        content=raw.decode('ascii').replace('\r\n','\n')
        def blocks(tag):
            return re.findall('<'+tag+'>\n(.*?)</'+tag+'>',content,re.S)
        positions,head,forward,backward={},{},{},{}
        paths=blocks('SPLINE')
        self.assertEqual(len(paths),summary['splines'])
        smooth=0
        for path in paths:
            ids=[]
            for line in path.splitlines():
                flags,kind,cp,*rest=line.split()
                flags,kind,cp=map(int,(flags,kind,cp))
                self.assertIn(flags,(262144,262145,262148,262149))
                smooth+=flags&1
                self.assertEqual(cp,len(head)+1)
                head[cp]=int(rest[0]) if kind else cp
                if not kind:positions[cp]=tuple(map(float,rest[:3]))
                ids.append(cp)
            if flags&4:ids.append(ids[0])
            for a,b in zip(ids,ids[1:]):
                forward[a]=b
                backward[b]=a
        self.assertEqual((len(head),len(positions),smooth),
                         (summary['control_points'],summary['vertices'],summary['smooth']))
        self.assertEqual(set(head.values()),set(positions))
        corners=[]
        for row in blocks('PATCHES')[0].splitlines():
            flags,*points=map(int,row.split())
            self.assertEqual(len(points),4)
            ring=[head[cp] for cp in points]
            self.assertEqual(len(set(ring)),4)
            for i,cp in enumerate(points):
                neighbor=(forward if flags&(8<<i) else backward)[cp]
                self.assertEqual(head[neighbor],ring[(i+1)%4])
            corners.append(ring)
        self.assertEqual(len(corners),summary['quads'])
        self.assertEqual(len(blocks('GROUP')),summary['parts']+summary['seamed_parts']+summary['material_groups'])
        self.assertEqual(content.count('DiffuseColor='),summary['material_groups'])
        return positions,corners

    def test_mdl_pipe_turns_positions_and_mirror_winding(self):
        data,binary=pipe_fixture([(i,1,0) for i in range(21)])
        results=[]
        for mode in ('mdl','mirror'):
            p=self.run_file(data,binary,target=7000,fit=True,save=mode,name='Pipe_cm.glb')
            self.assertEqual((p['quads'],p['smooth']),(4,8))
            results.append(self.check_mdl(p))
        (pos,faces),(reflected,flipped)=results
        self.assertEqual(max(p[2] for p in pos.values()),20)
        self.assertEqual(reflected,{cp:(x,y,-z) for cp,(x,y,z) in pos.items()})
        self.assertEqual(flipped,[[a,d,c,b] for a,b,c,d in faces])

    def test_mdl_colors_seams_and_omission(self):
        for name in ('simple_sword','two_color_parts','mixed_region'):
            with self.subTest(model=name):
                p=self.run_file(raw=(SOURCE/'examples'/(name+'.glb')).read_bytes(),save='mdl',omit=name=='mixed_region')
                self.check_mdl(p)
        error=self.run_file(*fixture([(0,0,0),(1,0,0),(0,1,0)],[0,1,2]),valid=False,save='mdl',omit=True)
        self.assertIn('No four-sided patches',error)

    def test_quad_reconstruction_and_area(self):
        p = self.run_file(*fixture())
        self.assertEqual((p['triangles'], p['quads'], p['paired'], p['vertices'], p['boundary']), (2, 1, 1, 4, 4))
        self.assertAlmostEqual(p['area'], 1)

    def test_single_triangle_three_quads(self):
        p = self.run_file(*fixture(indices=[0, 1, 2]))
        self.assertEqual((p['quads'], p['vertices'], p['boundary']), (3, 7, 6))
        self.assertAlmostEqual(p['area'], .5)
        self.assertEqual((p['three_way'], p['high_valence']), (4, 0))

    def test_mixed_region_has_shared_midpoints(self):
        data, binary = fixture(points=[(0,0,0),(1,0,0),(1,1,0),(0,1,0),(2,1,0)], indices=[0,1,2,0,2,3,1,4,2])
        p = self.run_file(data, binary)
        self.assertEqual((p['paired'], p['quads'], p['boundary']), (1, 7, 10))
        self.assertAlmostEqual(p['area'], 1.5)
        # Euler disk identity would fail with unshared internal edge midpoints.
        self.assertEqual(p['vertices'] - (4*p['quads']+p['boundary'])//2 + p['quads'], 1)

    def test_material_boundary_not_dissolved(self):
        data, binary = fixture()
        data['materials'] = [{'pbrMetallicRoughness': {'baseColorFactor': [1,0,0,1]}}, {}]
        data['bufferViews'][1]['byteLength'] = 12
        data['bufferViews'].append({'buffer':0,'byteOffset':60,'byteLength':12})
        data['accessors'][1]['count'] = 3
        data['accessors'].append({'bufferView':2,'componentType':5125,'count':3,'type':'SCALAR'})
        data['meshes'][0]['primitives'][0]['material'] = 0
        data['meshes'][0]['primitives'].append({'attributes':{'POSITION':0},'indices':2,'material':1})
        p = self.run_file(data,binary)
        self.assertEqual((p['paired'],p['quads'],p['boundary']), (0,6,8))
        self.assertAlmostEqual(p['area'],1)
        self.assertEqual(p['materials'], [{'faces':3,'rgba':[1,0,0,1]}, {'faces':3,'rgba':[.8,.8,.8,1]}])

    def test_nonindexed_strip_fan_and_instancing(self):
        data,binary = fixture(points=[(0,0,0),(1,0,0),(1,1,0)],indices=[0,1,2])
        del data['meshes'][0]['primitives'][0]['indices']
        self.assertEqual(self.run_file(data,binary)['quads'],3)
        for mode,indices in ((5,[0,1,3,2]),(6,[0,1,2,3])):
            data,binary = fixture(indices=indices)
            data['meshes'][0]['primitives'][0]['mode']=mode
            self.assertEqual(self.run_file(data,binary)['quads'],1)
        data,binary=fixture()
        data['nodes']=[{'mesh':0,'translation':[2,3,4],'scale':[-2,1,1]},{'mesh':0,'translation':[10,0,0]}]
        data['scenes'][0]['nodes']=[0,1]
        p=self.run_file(data,binary)
        self.assertEqual((p['parts'],p['quads'],p['area']),(2,2,3))
        self.assertEqual(p['min'],[0,0,0]);self.assertEqual(p['max'],[11,4,4])

    def test_sparse_positions(self):
        data,binary=fixture()
        data['accessors'][0].pop('bufferView')
        offset=len(binary)
        binary+=bytes([0,1,2,3])
        data['buffers'][0]['byteLength']=len(binary)
        data['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':4})
        data['accessors'][0]['sparse']={'count':4,'indices':{'bufferView':2,'componentType':5121},'values':{'bufferView':0}}
        self.assertEqual(self.run_file(data,binary)['quads'],1)
        self.run_file(data,binary[:-4]+bytes([0,2,1,3]),valid=False)

    def test_sparse_positions_with_interleaved_base(self):
        # Each 16-byte base record has UVs followed by a position. The two
        # 12-byte replacements restore the off-diagonal corners of a square.
        points = [(0, 0, 0), (9, 9, 9), (1, 1, 0), (8, 8, 8)]
        expected = self.run_file(*fixture())
        for index_type in (5121, 5123, 5125):
            with self.subTest(index_type=index_type):
                data, original = fixture(points)
                records = b''.join(struct.pack('<2H3f', 0, 0, *p) for p in points)
                binary = records + original[48:]
                data['bufferViews'][0].update(byteLength=len(records), byteStride=16)
                data['bufferViews'][1]['byteOffset'] = len(records)
                data['accessors'][0]['byteOffset'] = 4
                data['accessors'].append({'bufferView': 0, 'type': 'VEC2', 'count': 4,
                                          'componentType': 5123, 'normalized': True})
                data['meshes'][0]['primitives'][0]['attributes']['TEXCOORD_0'] = 2
                values = struct.pack('<6f', 1, 0, 0, 0, 1, 0)
                binary = sparse_overlay(data, binary, 0, [1, 3], values, index_type)
                self.assertEqual(self.run_file(data, binary), expected)
                for view in data['bufferViews'][-2:]:
                    view['byteStride'] = 16
                    self.run_file(data, binary, valid=False)
                    del view['byteStride']
                data['bufferViews'][-1]['byteLength'] -= 1
                self.run_file(data, binary, valid=False)

    def test_sparse_interleaved_uv_and_normal_seams(self):
        # Duplicated vertices 0/3 and 2/4 must match across the diagonal.
        points = [(0,0,0), (1,0,0), (1,1,0), (0,0,0), (1,1,0), (0,1,0)]
        for kind, fmt, component, good, bad in (
                ('TEXCOORD_0', '2H', 5123, (32768, 65535), (0, 0)),
                ('NORMAL', '3f', 5126, (0, 0, 1), (0, 1, 0))):
            with self.subTest(kind=kind):
                data, binary = fixture(points, list(range(6)))
                stride = struct.calcsize('<' + fmt) + 4
                data['bufferViews'].append({'buffer': 0, 'byteOffset': len(binary),
                                            'byteLength': 6 * stride, 'byteStride': stride})
                for i in range(6):
                    binary += struct.pack('<' + fmt + '4x', *(bad if i in (0, 4) else good))
                data['accessors'].append({'bufferView': 2, 'type': 'VEC' + str(len(good)),
                                          'componentType': component, 'count': 6,
                                          'normalized': component == 5123})
                data['meshes'][0]['primitives'][0]['attributes'][kind] = 2
                binary = sparse_overlay(data, binary, 2, [0, 4], struct.pack('<' + fmt, *good) * 2)
                self.assertEqual(self.run_file(data, binary)['paired'], 1)
                seam = struct.pack('<' + fmt, *bad)
                self.assertEqual(self.run_file(data, binary[:-len(seam)] + seam)['paired'], 0)

    def test_uv_and_normal_seams_not_dissolved(self):
        for kind,components,values in (
            ('TEXCOORD_0',2,[(0,0),(1,0),(1,1),(.2,0),(1,1),(0,1)]),
            ('NORMAL',3,[(0,0,1)]*3+[(0,1,1)]*3)):
            data,binary=fixture(points=[(0,0,0),(1,0,0),(1,1,0),(0,0,0),(1,1,0),(0,1,0)],indices=[0,1,2,3,4,5])
            offset=len(binary)
            binary+=b''.join(struct.pack('<'+'f'*components,*v) for v in values)
            data['buffers'][0]['byteLength']=len(binary)
            data['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':len(binary)-offset})
            data['accessors'].append({'bufferView':2,'componentType':5126,'count':6,'type':'VEC'+str(components)})
            data['meshes'][0]['primitives'][0]['attributes'][kind]=2
            with self.subTest(kind=kind):
                p=self.run_file(data,binary)
                self.assertEqual((p['paired'],p['quads'],p['boundary']),(0,6,8))

    def test_closed_cube(self):
        p=self.run_file(raw=(SOURCE/'examples/cube.glb').read_bytes())
        self.assertEqual((p['triangles'],p['quads'],p['vertices'],p['boundary'],p['area']),(12,6,8,0,6))

    def test_hinge_box_single_spline_face_regression(self):
        # The owner's saved 0.1.5 model omitted the back of each 5.2 x 5.4 x
        # 6.6 mm hinge: one closed spline surrounded all four patch edges.
        # Reproduce the GLB face/vertex order without publishing the owner MDL.
        for sign in (-1,1):
            points=[];indices=[]
            for axis in range(3):
                a,b=[k for k in range(3) if k!=axis]
                for side in (-1,1):
                    quad=[]
                    for u,v in ((-1,-1),(1,-1),(1,1),(-1,1)):
                        xyz=[0.,0.,0.];xyz[axis]=side;xyz[a]=u;xyz[b]=v;quad.append(xyz)
                    normal=[(quad[1][(k+1)%3]-quad[0][(k+1)%3])*(quad[2][(k+2)%3]-quad[0][(k+2)%3])-(quad[1][(k+2)%3]-quad[0][(k+2)%3])*(quad[2][(k+1)%3]-quad[0][(k+1)%3]) for k in range(3)]
                    if normal[axis]*side<0:quad.reverse()
                    base=len(points)
                    points.extend([(x*.0026+sign*.0645,y*.0027+.008,z*.0033-.0054) for x,y,z in quad])
                    indices.extend([base,base+1,base+2,base,base+2,base+3])
            for omit in (False,True):
                with self.subTest(side=sign,omit=omit):
                    p=self.run_file(*fixture(points,indices),omit=omit)
                    self.assertEqual((p['quads'],p['vertices'],p['seam_edges'],p['omitted_triangles']),(6,8,0,0))
                    self.assertAlmostEqual(p['area'],2*(.0052*.0054+.0052*.0066+.0054*.0066),places=9)
            triangles=[indices[i:i+3] for i in range(0,len(indices),3)]
            for seed in range(12):
                random.Random(seed).shuffle(triangles)
                p=self.run_file(*fixture(points,[v for f in triangles for v in f]))
                self.assertEqual((p['quads'],p['vertices'],p['seam_edges']),(6,8,0))

    def test_box_routing_across_disconnected_rotated_solids(self):
        base,faces=cube_sphere(1);points=[];indices=[]
        for i in range(64):
            angle=i*.17;c,s=math.cos(angle),math.sin(angle);offset=len(points)
            for x,y,z in base:
                x*=.0026*math.sqrt(3);y*=.0027*math.sqrt(3);z*=.0033*math.sqrt(3)
                points.append((c*x-s*z+(i%8)*.02,y,s*x+c*z+(i//8)*.02))
            indices.extend(offset+j for j in faces)
        triangles=[indices[i:i+3] for i in range(0,len(indices),3)]
        random.Random(195).shuffle(triangles)
        p=self.run_file(*fixture(points,[v for f in triangles for v in f]))
        self.assertEqual((p['parts'],p['quads'],p['vertices'],p['surface_components']),(1,384,512,64))
        self.assertEqual((p['boundary'],p['seam_edges'],p['high_valence']),(0,0,0))
        self.assertAlmostEqual(p['area'],64*2*(.0052*.0054+.0052*.0066+.0054*.0066),places=7)

    def test_nonmanifold_and_duplicate_faces_rejected(self):
        cases=[([(0,0,0),(1,0,0),(1,1,0),(0,1,0)],[0,1,2,0,1,2]),
               ([(0,0,0),(1,0,0),(1,1,0),(0,1,0)],[0,1,2,0,3,2]),
               ([(0,0,0),(1,0,0),(0,1,0),(-1,0,0),(0,-1,0)],[0,1,2,0,3,4]),
               ([(0,0,0),(1,0,0),(0,1,0),(0,-1,0),(0,0,1)],[0,1,2,1,0,3,0,1,4])]
        for points,indices in cases:
            with self.subTest(indices=indices):self.run_file(*fixture(points,indices),valid=False)

    def test_invalid_or_unsupported_inputs(self):
        data,binary=fixture()
        changes=[lambda d:d.update(extensionsRequired=['KHR_draco_mesh_compression']),
                 lambda d:d['buffers'][0].update(uri='secret.bin'),
                 lambda d:d['accessors'][0].update(count=2**62),
                 lambda d:d['accessors'][0].update(byteOffset=2**63),
                 lambda d:d['bufferViews'][0].update(byteLength=2**63),
                 lambda d:d['nodes'][0].update(children=[0]),
                 lambda d:d['nodes'][0].update(scale=[0,1,1]),
                 lambda d:d['meshes'][0]['primitives'][0].update(mode=1),
                 lambda d:d['meshes'][0]['primitives'][0].update(targets=[{'POSITION':0}]),
                 lambda d:d.update(materials=[{'pbrMetallicRoughness':{'metallicFactor':2}}])]
        for i,change in enumerate(changes):
            d=copy.deepcopy(data);change(d)
            with self.subTest(case=i):self.run_file(d,binary,valid=False)
        self.run_file(data,struct.pack('<f',float('nan'))+binary[4:],valid=False)
        self.run_file(data,binary[:-4]+struct.pack('<I',99),valid=False)
        raw=encode(data,binary)
        for n in (0,12,20,len(raw)-1):self.run_file(raw=raw[:n],valid=False)

    def test_deterministic_malformed_corpus(self):
        data,binary=fixture();original=encode(data,binary);rng=random.Random(20260908)
        for i in range(80):
            raw=bytearray(original)
            for _ in range(3):raw[rng.randrange(len(raw))]=rng.randrange(256)
            path=self.work/'mutant.glb';path.write_bytes(raw)
            result=subprocess.run([str(self.executable),str(path)],cwd=self.work,env=self.env,capture_output=True,text=True,timeout=5)
            self.assertIn(result.returncode,(0,1),f'mutation {i}: {result.stderr}')
            self.assertNotIn('Sanitizer',result.stderr)

    def test_original_sword_imports_with_quad_seam_fallback(self):
        # Previously 23 attachments paired two occurrences on the same
        # spline. The driver now rejects every such route, open or closed.
        p=self.run_file(raw=(SOURCE/'examples/simple_sword.glb').read_bytes())
        self.assertEqual((p['triangles'],p['parts'],p['material_groups'],p['high_valence']),(2324,13,13,0))
        self.assertEqual(p['quads'],5544)
        self.assertEqual(len(p['materials']),6)
        self.assertEqual(sum(m['faces'] for m in p['materials']),p['quads'])
        self.assertGreater(p['seam_edges'],0)
        self.assertLess(p['seamed_parts'],p['parts'])
        self.assertLess(p['surface_components'],p['quads']//4)
        self.assertEqual(p['geometric_boundary'],20)

    def test_named_parts_keep_explicit_colors_without_unused_default(self):
        data,binary=fixture()
        data['materials']=[{'pbrMetallicRoughness':{'baseColorFactor':color}} for color in ([1,0,0,1],[0,0,1,.5])]
        data['materials'][1]['alphaMode']='BLEND'
        data['meshes'][0]['primitives'][0]['material']=0
        data['meshes'].append(copy.deepcopy(data['meshes'][0]))
        data['meshes'][1]['primitives'][0]['material']=1
        data['nodes']=[{'mesh':0,'name':'Red'},{'mesh':1,'name':'Blue','translation':[2,0,0]}]
        data['scenes'][0]['nodes']=[0,1]
        p=self.run_file(data,binary)
        self.assertEqual(p['parts'],2)
        self.assertEqual(p['materials'],[{'faces':1,'rgba':[1,0,0,1]},{'faces':1,'rgba':[0,0,1,.5]}])

    def test_one_part_import_preserves_world_position_and_material(self):
        data,binary=fixture()
        data['materials']=[{'pbrMetallicRoughness':{'baseColorFactor':color}}
                           for color in ([1,0,0,1],[0,1,0,1])]
        data['meshes'].append(copy.deepcopy(data['meshes'][0]))
        for i,mesh in enumerate(data['meshes']):
            mesh['primitives'][0]['material']=i
        data['nodes']=[{'children':[1,2],'translation':[10,0,0]},
                       {'mesh':0},{'mesh':1,'translation':[2,3,4]}]
        p=self.run_file(data,binary,part=2,omit=True,target=1)
        self.assertEqual((p['parts'],p['triangles'],p['quads'],p['material_groups']),(1,2,1,1))
        self.assertEqual((p['min'],p['max']),([12,3,4],[13,4,4]))
        self.assertEqual(p['materials'],[{'faces':1,'rgba':[0,1,0,1]}])
        self.assertEqual(self.run_file(data,binary,part=1)['min'],[10,0,0])
        self.assertIn('Selected part',self.run_file(data,binary,part=3,valid=False))
        self.assertEqual(self.run_file(data,binary)['parts'],2)

    def test_spline_routing_on_regular_grid_and_poles(self):
        points=[(x,y,0) for y in range(5) for x in range(5)]
        indices=[]
        for y in range(4):
            for x in range(4):
                a=y*5+x
                indices.extend([a,a+1,a+6,a,a+6,a+5])
        p=self.run_file(*fixture(points,indices))
        self.assertEqual((p['quads'],p['high_valence']),(16,0))
        self.assertAlmostEqual(p['area'],16)
        self.assertEqual(p['seam_edges'],0)
        # Unpairable fans now import using matching, independently editable
        # seam boundaries, while the driver verifies every routed CP/quad.
        for n in (5,6,7,8,9,64):
            points=[(0,0,1)]+[(math.cos(i*2*math.pi/n),math.sin(i*2*math.pi/n),0) for i in range(n)]
            indices=[v for i in range(n) for v in (0,i+1,(i+1)%n+1)]
            with self.subTest(valence=n):
                p=self.run_file(*fixture(points,indices))
                self.assertEqual(p['high_valence'],0)
                self.assertGreater(p['seam_edges'],0)
                self.assertEqual(p['geometric_boundary'],2*n)
                self.assertLess(p['surface_components'],p['quads']//2)

    def test_material_groups_do_not_enclose_another_color(self):
        p=self.run_file(*color_grid())
        self.assertEqual(p['quads'],9)
        self.assertEqual(p['materials'],[{'faces':8,'rgba':[1,0,0,1]},{'faces':1,'rgba':[0,0,1,1]}])
        # One combined red CP group would also enclose the blue center. The
        # production driver independently verifies each group's induced faces.
        self.assertGreater(p['material_groups'],2)
        rng=random.Random(20260908)
        for i in range(12):
            colors=[rng.randrange(3) for _ in range(25)]
            with self.subTest(pattern=i):
                p=self.run_file(*color_grid(5,colors))
                self.assertEqual(p['quads'],25)
                self.assertEqual(p['high_valence'],0)

    def test_packaged_color_regressions(self):
        p=self.run_file(raw=(SOURCE/'examples/two_color_parts.glb').read_bytes())
        self.assertEqual((p['parts'],p['material_groups']),(2,2))
        self.assertEqual(p['materials'],[{'faces':1,'rgba':[1,0,0,1]},{'faces':1,'rgba':[0,0,1,1]}])
        p=self.run_file(raw=(SOURCE/'examples/color_boundary.glb').read_bytes())
        self.assertEqual(p['quads'],9)
        self.assertGreater(p['material_groups'],2)

    def test_curved_spheres_reconstruct_four_sided_layout(self):
        for div in (4,8):
            with self.subTest(divisions=div):
                points,indices=cube_sphere(div)
                p=self.run_file(*fixture(points,indices))
                self.assertEqual((p['quads'],p['paired'],p['subdivided']),(6*div*div,6*div*div,0))
                self.assertEqual((p['boundary'],p['high_valence'],p['three_way']),(0,0,8))
                self.assertEqual(p['seam_edges'],0)
                self.assertGreater(p['curved_pairs'],0)
                self.assertEqual(p['vertices'],len(points))
                self.assertEqual(p['min'],[-1,-1,-1]);self.assertEqual(p['max'],[1,1,1])
                # Face ordering must not turn a reconstructible sphere into a fan.
                faces=[indices[i:i+3] for i in range(0,len(indices),3)]
                random.Random(19).shuffle(faces)
                q=self.run_file(*fixture(points,[v for face in faces for v in face]))
                self.assertEqual((q['quads'],q['subdivided'],q['high_valence']),(6*div*div,0,0))

    def test_curved_pair_preserves_source_corners(self):
        points=[(0,0,0),(1,0,0),(1,1,.2),(0,1,0)]
        p=self.run_file(*fixture(points))
        self.assertEqual((p['quads'],p['vertices'],p['curved_pairs']),(1,4,1))
        self.assertEqual(p['subdivided'],0)
        self.assertAlmostEqual(p['max'][2],.2)

    def test_sharp_crease_is_not_paired(self):
        p=self.run_file(*fixture([(0,0,0),(1,0,0),(1,1,2),(0,1,0)]))
        self.assertEqual((p['paired'],p['curved_pairs'],p['quads']),(0,0,6))
        self.assertEqual(p['high_valence'],0)

    def test_pair_search_recovers_from_a_greedy_trap(self):
        points=[(-1.2,0,0),(0,-1,0),(0,1,0),(-2,1,0),(2,-1,0),(1.2,0,0)]
        indices=[0,1,2,0,2,3,1,4,5,1,5,2]
        # The central diamond is the best individual pair, but choosing it
        # strands the outer triangles. Re-pairing the region gives two quads.
        p=self.run_file(*fixture(points,indices))
        self.assertEqual((p['paired'],p['quads'],p['subdivided']),(2,2,0))
        self.assertEqual(p['vertices'],6)

    def test_shallow_fan_is_rebuilt_before_subdivision(self):
        for n in (6,8):
            points=[(0,0,.1)]+[(math.cos(i*2*math.pi/n),math.sin(i*2*math.pi/n),0) for i in range(n)]
            indices=[v for i in range(n) for v in (0,i+1,(i+1)%n+1)]
            with self.subTest(edges=n):
                p=self.run_file(*fixture(points,indices))
                self.assertEqual((p['paired'],p['quads'],p['subdivided']),(n//2,n//2,0))
                self.assertEqual(p['high_valence'],0)
                self.assertEqual(p['vertices'],len(points))

    def test_packaged_topology_examples(self):
        p=self.run_file(raw=(SOURCE/'examples/curved_quad_sphere.glb').read_bytes())
        self.assertEqual((p['quads'],p['curved_pairs'],p['subdivided'],p['high_valence']),(96,96,0,0))
        p=self.run_file(raw=(SOURCE/'examples/shallow_fan.glb').read_bytes())
        self.assertEqual((p['quads'],p['paired'],p['subdivided'],p['high_valence']),(3,3,0,0))
        p=self.run_file(raw=(SOURCE/'examples/crowded_pole.glb').read_bytes())
        self.assertEqual((p['quads'],p['high_valence'],p['seamed_parts']),(24,0,1))
        self.assertGreater(p['seam_edges'],0)
        self.assertEqual(p['geometric_boundary'],24)

    def test_icospheres_and_boundary_poles_use_seams_without_holes(self):
        for level in (1,2):
            points,indices=icosphere(level)
            faces=[indices[i:i+3] for i in range(0,len(indices),3)]
            for seed in (0,19):
                random.Random(seed).shuffle(faces)
                with self.subTest(level=level,order=seed):
                    p=self.run_file(*fixture(points,[v for f in faces for v in f]))
                    self.assertEqual((p['high_valence'],p['geometric_boundary']),(0,0))
                    self.assertLess(p['surface_components'],p['quads']//4)
        # A boundary pole has an open fan, so its sector limits differ from
        # a closed star. Geometry remains the same planar half disk.
        n=11
        points=[(0,0,0)]+[(math.cos(i*math.pi/n),math.sin(i*math.pi/n),0) for i in range(n+1)]
        indices=[v for i in range(n) for v in (0,i+1,i+2)]
        p=self.run_file(*fixture(points,indices))
        self.assertEqual(p['high_valence'],0)
        self.assertGreater(p['seam_edges'],0)
        self.assertAlmostEqual(p['area'],n*math.sin(math.pi/n)/2,places=6)
        self.assertEqual(p['geometric_boundary'],2*(n+2))

    def test_seam_fallback_preserves_alternating_colors_and_surface_area(self):
        n=12
        points=[(0,0,1)]+[(math.cos(i*2*math.pi/n),math.sin(i*2*math.pi/n),0) for i in range(n)]
        indices=[v for i in range(n) for v in (0,i+1,(i+1)%n+1)]
        data,binary=fixture(points,[])
        data['bufferViews']=data['bufferViews'][:1];data['accessors']=data['accessors'][:1]
        data['meshes'][0]['primitives']=[]
        for color in (0,1):
            selected=[v for i in range(color,n,2) for v in indices[3*i:3*i+3]]
            offset=len(binary);binary+=struct.pack('<'+'I'*len(selected),*selected)
            data['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':len(binary)-offset})
            data['accessors'].append({'bufferView':color+1,'componentType':5125,'count':len(selected),'type':'SCALAR'})
            data['meshes'][0]['primitives'].append({'attributes':{'POSITION':0},'indices':color+1,'material':color})
        data['buffers'][0]['byteLength']=len(binary)
        data['materials']=[{'pbrMetallicRoughness':{'baseColorFactor':c}} for c in ([1,0,0,1],[0,0,1,1])]
        p=self.run_file(data,binary)
        self.assertEqual((p['paired'],p['quads'],p['high_valence']),(0,36,0))
        self.assertEqual(p['materials'],[{'faces':18,'rgba':[1,0,0,1]},{'faces':18,'rgba':[0,0,1,1]}])
        self.assertGreater(p['seam_edges'],0)
        self.assertEqual(p['geometric_boundary'],24)
        expected=n*math.sin(math.pi/n)*math.sqrt(1+math.cos(math.pi/n)**2)
        self.assertAlmostEqual(p['area'],expected,places=6)

    def test_independent_solids_touch_only_after_subdivision(self):
        # As on the fender stays, one named part contains separate surfaces.
        # Only their generated edge midpoints coincide, exactly or after rounding.
        for delta in (0., .00001):
            data,binary=fixture([(-1,0,0),(1,0,0),(0,1,0),
                                 (delta,0,-1),(delta,0,1),(delta,-1,0)],list(range(6)))
            data['nodes']=[{'translation':[1000,0,0],'children':[1]}, {'mesh':0}]
            for name in ('bars_cm.glb','bars.glb'):
                with self.subTest(delta=delta,name=name):
                    p=self.run_file(data,binary,name=name)
                    self.assertEqual((p['parts'],p['surface_components'],p['native_contacts']),(1,2,1))
                    self.assertEqual((p['quads'],p['vertices'],p['seam_copies'],p['area']),(6,14,0,2))
                    self.assertEqual((p['material_groups'],p['omitted_triangles'],p['high_valence']),(1,0,0))

    def test_capped_stays_keep_separate_surfaces_and_colors(self):
        # Two closed octagonal bars in one mesh, turned relative to each other.
        # The translated cap centers round together only after subdivision.
        points,triangles=[],[]
        for sign in (1,-1):
            base=len(points)
            for z in (0,sign*5):
                for i in range(8):
                    angle=(i+.25*sign)*math.pi/4
                    points.append((math.cos(angle),math.sin(angle),z-(.00001 if sign<0 else 0)))
            faces=[]
            for i in range(8):
                j=(i+1)%8
                faces.extend([(i,j,j+8),(i,j+8,i+8)])
            for i in range(0,8,2):
                j=(i+2)%8
                faces.extend([(i,j,i+1),(8+i,9+i,8+j)])
            faces.extend([(0,4,2),(0,6,4),(8,10,12),(8,12,14)])
            triangles.extend(tuple(base+v for v in face[::sign]) for face in faces)
        data,binary=colored_mesh(points,triangles,[0]*28+[1]*28)
        data['nodes']=[{'translation':[10,20,1000],'children':[1]}, {'mesh':0}]
        p=self.run_file(data,binary,name='stays_cm.glb')
        self.assertEqual((p['parts'],p['triangles'],p['native_contacts']),(1,56,1))
        self.assertEqual((p['subdivided'],p['geometric_boundary'],p['omitted_triangles']),(2,0,0))
        self.assertEqual(p['material_groups'],2)
        self.assertEqual([m['faces'] for m in p['materials']],[p['quads']//2]*2)

    def test_rounding_must_not_superimpose_whole_patches(self):
        points=[(x,y,z) for x in (0.,.00001) for y,z in ((0,0),(1,0),(1,1),(0,1))]
        data,binary=fixture(points,[0,1,2,0,2,3,4,5,6,4,6,7])
        data['nodes'][0]['translation']=[1000,0,0]
        error=self.run_file(data,binary,valid=False)
        self.assertIn('patches coincide',error)

    def test_centimeter_hint_only_for_terminal_suffix(self):
        for stem,scale in [('model_cm',1),('model.v2_CM',1),('model_Cm',1),
                           ('model',100),('model_cm_copy',100),('modelcm',100),('x',100)]:
            with self.subTest(stem=stem):
                p=self.run_file(*fixture(),name=stem+'.glb')
                self.assertEqual(p['cm_per_unit'],scale)

    def test_unrelated_vertices_still_reject_native_precision_collapse(self):
        data,binary=fixture([(0,0,0),(.00001,0,0),(.00001,.00001,0),(0,.00001,0)])
        data['nodes'][0]['translation']=[1000,0,0]
        error=self.run_file(data,binary,valid=False)
        self.assertIn('precision collapse distinct vertices',error)

    def test_vendor_identity(self):
        for directory in (SOURCE/'third_party',SOURCE/'third_party/meshoptimizer'):
            manifest=json.loads((directory/'provenance.json').read_text())
            for name,digest in manifest['sha256'].items():
                self.assertEqual(hashlib.sha256((directory/name).read_bytes()).hexdigest(),digest)

    def test_omit_unpaired_leaves_empty_and_retains_neighbor_quad(self):
        p=self.run_file(*fixture([(0,0,0),(1,0,0),(0,1,0)],[0,1,2]),omit=True)
        self.assertEqual((p['quads'],p['vertices'],p['parts'],p['omitted_triangles'],p['omitted_parts']),(0,0,0,1,1))
        p=self.run_file(raw=(SOURCE/'examples/mixed_region.glb').read_bytes(),omit=True)
        self.assertEqual((p['quads'],p['paired'],p['subdivided'],p['omitted_triangles']),(1,1,0,1))
        self.assertEqual(p['vertices'],4)
        self.assertAlmostEqual(p['area'],1)

    def test_omit_enclosed_triangle_stays_open_without_removing_quads(self):
        points=[(0,0,0),(1,0,0),(.5,1,0),(-1,-1,0),(2,-1,0),(.5,3,0)]
        quads=[(0,3,4,1),(1,4,5,2),(2,5,3,0)]
        triangles=[t for a,b,c,d in quads for t in [(a,b,c),(a,c,d)]]+[(0,1,2)]
        p=self.run_file(*colored_mesh(points,triangles,[0,0,1,1,2,2,3]),omit=True)
        self.assertEqual((p['quads'],p['paired'],p['omitted_triangles'],p['high_valence']),(3,3,1,0))
        self.assertAlmostEqual(p['area'],5.5)
        self.assertEqual(len(p['materials']),3)
        self.assertGreater(p['seam_copies'],0)

    def test_smooth_open_pipe_has_four_side_patches_and_two_smooth_rims(self):
        for reverse in (False,True):
            data,binary=pipe_fixture([(i,1,0) for i in range(21)],reverse=reverse)
            p=self.run_file(data,binary,target=7000,fit=True)
            self.assertEqual((p['quads'],p['fitted_shells'],p['vertices']),(4,1,8))
            self.assertEqual((p['control_points'],p['smooth'],p['closed_splines']),(16,8,2))
            self.assertEqual((p['splines'],p['geometric_boundary'],p['seam_edges']),(6,8,0))
            self.assertEqual((p['min'],p['max']),([-1,-1,0],[1,1,20]))
            full=self.run_file(data,binary,fit=True)
            self.assertEqual(full,self.run_file(data,binary))
            self.assertEqual((full['quads'],full['smooth']),(640,0))
            omitted=self.run_file(data,binary,target=7000,omit=True,fit=True)
            self.assertGreaterEqual(omitted['boundary'],12)

    def test_shuffled_pipe_triangles_fit_the_same_four_patches(self):
        data,binary=pipe_fixture([(i,1,0) for i in range(5)])
        start=data['bufferViews'][1]['byteOffset']
        faces=[binary[i:i+12] for i in range(start,len(binary),12)]
        random.Random(47).shuffle(faces)
        p=self.run_file(data,binary[:start]+b''.join(faces),target=64,fit=True)
        self.assertEqual((p['quads'],p['closed_splines'],p['smooth']),(4,2,8))
        self.assertEqual((p['boundary'],p['seam_edges'],p['omitted_triangles']),(8,0,0))

    def test_fitted_pipe_retains_caps_radius_changes_and_bends(self):
        for reverse in (False,True):
            data,binary=pipe_fixture([(0,1,0),(1,1,0),(2,2,0),(4,1,1),(5,1,2),(6,1,2)],caps=True,reverse=reverse)
            p=self.run_file(data,binary,fit=True,target=100)
            self.assertEqual((p['fitted_shells'],p['boundary'],p['omitted_triangles']),(1,0,0))
            self.assertEqual((p['min'],p['max']),([-2,-2,0],[3,2,6]))
            self.assertGreater(p['smooth'],0)
            self.assertLess(p['smooth'],p['control_points'])
            self.assertLess(p['quads'],100)
            self.assertEqual(p['high_valence'],0)

    def test_fitted_torus_has_no_boundary_and_preserves_bounds(self):
        rows=[(math.sin(i*math.pi/8),5+math.cos(i*math.pi/8),0) for i in range(16)]
        data,binary=pipe_fixture(rows+[rows[0]],sides=64)
        p=self.run_file(data,binary,target=100,fit=True)
        self.assertEqual((p['fitted_shells'],p['boundary'],p['seam_edges']),(1,0,0))
        self.assertEqual(p['fitted_quads'],p['quads'])
        self.assertLessEqual(p['quads'],100)
        self.assertEqual((p['min'],p['max']),([-6,-6,-1],[6,6,1]))
        self.assertGreater(p['smooth'],0)

    def test_spline_fit_mixed_scene_and_part_selection(self):
        data,binary=pipe_fixture([(0,1,0),(8,1,0)])
        data['meshes'].append({'primitives':[{'attributes':{'POSITION':0},'indices':2}]})
        data['nodes'].append({'mesh':1,'translation':[10,0,0]})
        data['scenes'][0]['nodes'].insert(0,1)
        data['bufferViews'].append({'buffer':0,'byteOffset':len(binary),'byteLength':12})
        data['accessors'].append({'bufferView':2,'componentType':5125,'count':3,'type':'SCALAR'})
        binary+=struct.pack('<3I',0,8,16)
        data['buffers'][0]['byteLength']=len(binary)
        p=self.run_file(data,binary,target=64,fit=True)
        self.assertEqual((p['parts'],p['quads'],p['fitted_quads'],p['material_groups']),(2,7,4,2))
        self.assertEqual(p['max'][0],11)
        only=self.run_file(data,binary,target=64,fit=True,part=1)
        self.assertEqual((only['parts'],only['quads'],only['smooth']),(1,4,8))
        omitted=self.run_file(data,binary,target=64,fit=True,omit=True)
        self.assertEqual((omitted['parts'],omitted['omitted_parts'],omitted['omitted_triangles']),(1,1,1))

    def test_spline_fit_falls_back_at_a_material_change_or_incomplete_row(self):
        data,binary=pipe_fixture([(0,1,0),(2,1,0),(4,1,0)],sides=16)
        positions=struct.unpack('<144f',binary[:576])
        points=list(zip(*(iter(positions),)*3))
        triangles=list(zip(*(iter(struct.unpack('<192I',binary[576:])),)*3))
        for colors in ([0]*32+[1]*32,[0]*63):
            d,b=colored_mesh(points,triangles[:len(colors)],colors)
            p=self.run_file(d,b,target=1000,fit=True)
            self.assertEqual(p,self.run_file(d,b,target=1000))
            self.assertEqual(p['fitted_shells'],0)
            self.assertEqual(len(p['materials']),len(set(colors)))

    def test_density_target_reduces_final_patch_count(self):
        data,binary=fixture(*icosphere(2))
        full=self.run_file(data,binary)
        for target in (200,100):
            with self.subTest(target=target):
                p=self.run_file(data,binary,target=target)
                self.assertEqual(p['target'],target)
                self.assertGreater(p['reduced_triangles'],0)
                self.assertLess(p['quads'],full['quads'])
                if target==200:self.assertLessEqual(p['quads'],target)
                self.assertEqual(p['density_target_met'],p['quads']<=target)
                self.assertEqual((p['high_valence'],p['geometric_boundary']),(0,0))
                self.assertEqual(p['min'],full['min']);self.assertEqual(p['max'],full['max'])
                self.assertGreater(p['area'],full['area']*.85)
        # A larger budget never adds density; zero preserves the existing build.
        self.assertEqual(self.run_file(data,binary,target=10000)['quads'],full['quads'])

    def test_density_locks_color_boundaries_and_reports_unreachable_target(self):
        data,binary=color_grid(8,[int(x>=4) for y in range(8) for x in range(8)])
        p=self.run_file(data,binary,target=32)
        self.assertGreater(p['reduced_triangles'],0)
        self.assertEqual(len(p['materials']),2)
        self.assertAlmostEqual(p['area'],64)
        self.assertEqual(p['min'],[0,0,0]);self.assertEqual(p['max'],[8,8,0])
        self.assertLessEqual(p['quads'],32)
        for area in p['material_areas']:self.assertAlmostEqual(area,32)
        cube=self.run_file(raw=(SOURCE/'examples/cube.glb').read_bytes(),target=1)
        self.assertEqual((cube['quads'],cube['target'],cube['reduced_triangles']),(6,1,0))
        self.assertFalse(cube['density_target_met'])
        error=self.run_file(*fixture(),target=100001,valid=False)
        self.assertIn('Target patches',error)

    def test_density_and_omission_options_work_together(self):
        data,binary=fixture(*icosphere(2))
        full=self.run_file(data,binary,omit=True)
        p=self.run_file(data,binary,target=80,omit=True)
        self.assertGreater(p['reduced_triangles'],0)
        self.assertGreater(p['quads'],0)
        self.assertLess(p['quads'],full['quads'])
        self.assertEqual(p['density_target_met'],p['quads']<=80)
        self.assertEqual(p['high_valence'],0)
        sword=self.run_file(raw=(SOURCE/'examples/simple_sword.glb').read_bytes(),omit=True)
        self.assertGreater(sword['omitted_triangles'],0)
        self.assertLess(sword['quads'],5544)
        self.assertEqual(sword['high_valence'],0)

    def test_color_fixture_surface_percentages(self):
        p=self.run_file(raw=(SOURCE/'examples/two_color_parts.glb').read_bytes())
        # The owner's saved MDL had correct red/blue diffuse colors but white
        # highlights at size 8000%, intensity 2000%. StoreValue expects fractions.
        expected={'specular_size':80,'specular_intensity':20,'reflectivity':0,'transparency':0}
        self.assertEqual(len(p['surface_fractions']),2)
        for surface in p['surface_fractions']:
            self.assertEqual({key:100*value for key,value in surface.items()},expected)

    def test_material_percentages_at_limits_and_midpoint(self):
        for roughness,metallic,alpha,expected in (
                (0,0,0,(5,20,0,100)),
                (1,1,1,(80,80,35,0)),
                (.5,.5,.25,(42.5,50,17.5,75))):
            with self.subTest(roughness=roughness,metallic=metallic,alpha=alpha):
                data,binary=fixture()
                data['materials']=[{'alphaMode':'BLEND','pbrMetallicRoughness':{
                    'roughnessFactor':roughness,'metallicFactor':metallic,'baseColorFactor':[1,0,0,alpha]}}]
                data['meshes'][0]['primitives'][0]['material']=0
                p=self.run_file(data,binary)
                surface=p['surface_fractions'][0]
                for key,percentage in zip(('specular_size','specular_intensity','reflectivity','transparency'),expected):
                    self.assertAlmostEqual(100*surface[key],percentage)
                    self.assertGreaterEqual(surface[key],0)
                    self.assertLessEqual(surface[key],1)

    def test_opaque_material_does_not_become_transparent(self):
        data,binary=fixture()
        data['materials']=[{'alphaMode':'OPAQUE','pbrMetallicRoughness':{'baseColorFactor':[0,0,1,.25]}}]
        data['meshes'][0]['primitives'][0]['material']=0
        p=self.run_file(data,binary)
        self.assertEqual(p['surface_fractions'][0]['transparency'],0)

if __name__=='__main__':unittest.main()
