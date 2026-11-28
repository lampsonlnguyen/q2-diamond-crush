import hashlib,json,struct,tempfile,unittest
from pathlib import Path
from PIL import Image
import fliwheel_capture as patcher
import import_fliwheel as imp
from prepare_assets import valid_gems

class FliwheelTest(unittest.TestCase):
    def test_patch_is_guarded(self):
        fixture=("        LiveGlUpload {\n            index,\n"
                 "        upload.format = Some(format);\n        true\n"
                 "        Some(CompletedFrame {")
        out=patcher.patch_source(fixture,"// hook")
        self.assertIn('dc_capture_texture(index, tex_name, "upload", tex)',out)
        self.assertIn('dc_capture_texture(upload.index, upload.tex_name, "subimage", texture)',out)
        self.assertIn('"observed"',out)
        with self.assertRaises(ValueError):patcher.patch_source(fixture+fixture,"// hook")

    def test_inventory_and_import(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);im=Image.new("RGBA",(56,28),(80,120,180,255))
            im.putpixel((0,0),(0,0,0,0));im.putpixel((28,0),(0,0,0,0))
            data=b"DCTEX001"+struct.pack("<II",56,28)+im.tobytes()
            tex=root/"tex-0000.dctex";tex.write_bytes(data)
            imp.inventory(root,root/"review")
            self.assertTrue((root/"review/textures-000.png").exists())
            mapping={c:dict(file=tex.name,sha256=hashlib.sha256(data).hexdigest(),crop=[0,0,28,28]) for c in imp.COLORS}
            m=root/"map.json";m.write_text(json.dumps(mapping));out=root/"gems.dct"
            imp.import_gems(root,m,out);self.assertTrue(valid_gems(out.read_bytes()))
            self.assertEqual(out.read_bytes()[8:8+28*28*4],im.crop((0,0,28,28)).tobytes())
            self.assertTrue(out.with_suffix(".dct.provenance.json").exists())
            with self.assertRaises(ValueError):imp.import_gems(root,m,out)
            mapping["red"]["sha256"]="bad";m.write_text(json.dumps(mapping));before=out.read_bytes()
            with self.assertRaises(ValueError):imp.import_gems(root,m,out,True)
            self.assertEqual(out.read_bytes(),before)
            tex.write_bytes(data[:-1])
            with self.assertRaises(ValueError):imp.read_texture(tex)
