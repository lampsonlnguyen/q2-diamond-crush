import hashlib
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import zipfile
import prepare_assets as a

class AssetsTest(unittest.TestCase):
    def test_formats(self):
        tile=bytes((42,80,120,255))*784
        good=b"DCGEMS01"+tile*7
        self.assertTrue(a.valid_gems(good))
        self.assertFalse(a.valid_gems(good[:-1]))
        self.assertFalse(a.valid_gems(b"DCGEMS01"+bytes(7*784*4)))
        self.assertFalse(a.valid_title(b"DCTITLE1"+bytes(a.TITLE_BYTES-8)))
        self.assertFalse(a.valid_title(b""))

    def test_install_preserves_state(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp); card=root/"card";card.mkdir()
            ipg=root/"input.ipg";title=root/"title.dct"
            title.write_bytes(b"DCTITLE1"+bytes(a.TITLE_BYTES-8))
            with zipfile.ZipFile(ipg,"w") as z:
                for name in ("bejeweled_game1.ro","bejeweled_game2.ro","Resources/en/bejeweled.jpg"):
                    z.writestr(name,b"test")
            gems=b"DCGEMS01"+bytes((255,12,30,255))*7*784
            (card/"gems.dct").write_bytes(gems)
            (card/"diamond-save.dat").write_bytes(b"save")
            (card/"audio-source.cfg").write_bytes(b"system\n")
            with patch.object(a,"TITLE_SHA",hashlib.sha256(title.read_bytes()).hexdigest()):
                a.prepare(ipg,card,title)
                self.assertEqual((card/"gems.dct").read_bytes(),gems)
                self.assertEqual((card/"diamond-save.dat").read_bytes(),b"save")
                self.assertEqual((card/"audio-source.cfg").read_bytes(),b"system\n")
                self.assertEqual((card/"title.dct").read_bytes(),title.read_bytes())
                self.assertEqual((card/"Bejeweled 1.0.ipg").read_bytes(),ipg.read_bytes())
                (card/"Bejeweled 1.0.ipg").write_bytes(b"other")
                with self.assertRaises(ValueError):
                    a.prepare(ipg,card,title)
