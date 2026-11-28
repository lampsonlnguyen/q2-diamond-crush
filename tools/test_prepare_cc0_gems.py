import tempfile,unittest,json
from pathlib import Path
from PIL import Image,ImageDraw
from prepare_assets import valid_gems
from prepare_cc0_gems import convert,ROWS,SIZE

class CC0GemsTest(unittest.TestCase):
    def test_conversion(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);im=Image.new("RGBA",SIZE)
            draw=ImageDraw.Draw(im)
            for i,(_,row) in enumerate(ROWS):
                draw.rectangle((4,row*52+4,47,row*52+47),fill=(50+i*20,100,200,255))
            source=root/"source.png";im.save(source)
            card=root/"card";card.mkdir();(card/"gems.dct").write_bytes(b"local")
            convert(source,card,root/"preview.png")
            atlas=(card/"gems-cc0.dct").read_bytes()
            self.assertTrue(valid_gems(atlas));self.assertEqual((card/"gems.dct").read_bytes(),b"local")
            self.assertEqual(json.loads((card/"gems-cc0.json").read_text())["license"],"CC0-1.0")
            self.assertTrue((root/"preview.png").exists())
            Image.new("RGBA",(10,10)).save(source)
            with self.assertRaises(ValueError):convert(source,card,root/"preview.png")
            self.assertEqual((card/"gems-cc0.dct").read_bytes(),atlas)
