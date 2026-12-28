import unittest
from am_inspect import inspect_bytes, records

class AMText(unittest.TestCase):
    def test_physical(self):
        src = b'\xef\xbb\xbf<MODELFILE>\r\n<ODD> Label\r\nA=b=c\n\xff\n</ODD>\n</MODELFILE>'
        rows = list(records(src))
        self.assertEqual(b''.join(r.raw for r in rows), src)
        self.assertEqual(rows[1].value, ' Label')
        self.assertEqual(rows[2].value, 'b=c')
        self.assertEqual(rows[3].offset, src.index(b'\xff'))
    def test_forward_reference(self):
        m = b'<MODEL>\n<MESH>\n<SPLINE>\n262145 1 1 2 . .\n262145 0 2 0 0 0 . .\n</SPLINE>\n</MESH>\n</MODEL>\n'
        src = b'<PROJECT>\n<OBJECTS>\n' + m + m + b'</OBJECTS>\n</PROJECT>'
        result = inspect_bytes(src)
        self.assertEqual(result['metrics']['mesh_splines'], 2)
        self.assertFalse(result['observations'])
        self.assertTrue(inspect_bytes(src.replace(b'1 1 2', b'1 1 3', 1))['observations'])
    def test_malformed_cp_never_resolves(self):
        for bad in (b'262145 1 9 X . .', b'262145 0 9 bad', b'262145 0 9 nan 0 0 . .',
                    b'262145 0 9 1 2 3 . 0'):
            src=b'<MODELFILE>\n<OBJECTS>\n<MODEL>\n<MESH>\n<SPLINE>\n'+bad+b'\n262145 1 1 9 . .\n</SPLINE>\n</MESH>\n</MODEL>\n</OBJECTS>\n</MODELFILE>'
            r=inspect_bytes(src)
            self.assertEqual(r['models'][0]['cp_ids'],1)
            self.assertIn('unresolved candidate CP ID 9',r['observations'][1])
    def test_context(self):
        src=b'<ACTIONFILE>\n<ACTIONS>\n<ACTION>\n<CHANNELDRIVER>\n<SPLINE>\n1 1:0 0\n</SPLINE>\n</CHANNELDRIVER>\n</ACTION>\n</ACTIONS>\n</ACTIONFILE>'
        r=inspect_bytes(src)
        self.assertEqual(r['metrics']['mesh_rows'],0)
        self.assertEqual(r['actions'][0]['key_rows'],1)
    def test_offset(self):
        src=b'<PROJECT>\r\n<FileInfo>\r\n</FileInfo>\r\nFileInfoPos=11\r\n</PROJECT>'
        self.assertTrue(inspect_bytes(src)['offsets'][0][2])
        self.assertFalse(inspect_bytes(src.replace(b'\r\n', b'\n'))['offsets'][0][2])
    def test_reject(self):
        for src in (b'\0binary',b'<CHORFILE>\n</ACTION>',b'<MODELFILE>',b'<PROJECT>\n</PROJECT>\n<PROJECT>\n</PROJECT>', b'<OTHER>'):
            with self.assertRaises(ValueError):
                list(records(src))
    def test_unknown_and_instances(self):
        src=b'<CHORFILE>\nLinkedModel=a.mdl\n<MODELSHORTCUT>\nCache=..|Objects|"a.mdl"\n</MODELSHORTCUT>\n<MYSTERY>\n<SPLINE>\nopaque\n</SPLINE>\n</MYSTERY>\n</CHORFILE>'
        r=inspect_bytes(src)
        self.assertEqual(r['metrics']['other_splines'],1)
        self.assertEqual(r['instances'][0][2], '..|Objects|"a.mdl"')
        self.assertEqual(r['links'][0][2], 'a.mdl')

if __name__ == '__main__':
    unittest.main()
