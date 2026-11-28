import hashlib
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import zipfile
import prepare_assets
import assemble_private as a

class PrivateInstallTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.package = self.root/"build.zip"
        self.ipg = self.root/"original.ipg"
        self.title = self.root/"title.dct"
        self.gems = self.root/"gems.dct"
        self.output = self.root/"private.zip"
        elf = bytearray(52)
        elf[:6] = b"\x7fELF\x01\x01"
        struct.pack_into("<H", elf, 18, 8)
        self.files = {n: b"fixture" for n in a.REQUIRED}
        self.files["q2app"] = b"name=Diamond Crush\ngame=1\naudio=2\n"
        self.files["q2-diamond-crush"] = bytes(elf)
        self.write_package()
        with zipfile.ZipFile(self.ipg,"w") as z:
            for n in ("bejeweled_game1.ro","bejeweled_game2.ro","Resources/en/bejeweled.jpg"):
                z.writestr(n,b"fixture")
        self.title.write_bytes(b"DCTITLE1"+bytes(prepare_assets.TITLE_BYTES-8))
        self.gems.write_bytes(b"DCGEMS01"+bytes((3,4,5,255))*7*784)
    def write_package(self):
        with zipfile.ZipFile(self.package,"w") as z:
            for n,d in self.files.items():
                z.writestr(a.PREFIX+n,d)
    def test_private_bundle(self):
        with patch.object(prepare_assets,"TITLE_SHA",hashlib.sha256(self.title.read_bytes()).hexdigest()):
            a.assemble(self.package,self.ipg,self.output,self.title,self.gems)
            with zipfile.ZipFile(self.output) as z:
                self.assertIsNone(z.testzip())
                self.assertEqual(z.read(a.PREFIX+"Bejeweled 1.0.ipg"),self.ipg.read_bytes())
                self.assertEqual(z.read(a.PREFIX+"title.dct"),self.title.read_bytes())
                self.assertEqual(z.read(a.PREFIX+"gems.dct"),self.gems.read_bytes())
                self.assertTrue(z.getinfo(a.PREFIX+"q2-diamond-crush").external_attr>>16&0o111)
                self.assertFalse(any("diamond-save" in n for n in z.namelist()))
            with self.assertRaises(FileExistsError):
                a.assemble(self.package,self.ipg,self.output,self.title,self.gems)
    def test_outer_artifact(self):
        outer=self.root/"artifact.zip"
        with zipfile.ZipFile(outer,"w") as z:
            z.write(self.package,"q2-diamond-crush.zip")
        self.assertEqual(a.package_files(outer),self.files)
    def test_invalid_title_and_gems(self):
        with self.assertRaises(ValueError):
            a.assemble(self.package,self.ipg,self.output,self.title,self.gems)
        self.assertFalse(self.output.exists())
        self.gems.write_bytes(b"bad")
        with self.assertRaises(ValueError):
            a.assemble(self.package,self.ipg,self.output,self.title,self.gems)
    def test_reject_unexpected_members(self):
        for name in ("../evil","diamond-save.dat.bak","music/m1.s16"):
            with self.subTest(name=name):
                self.files[name]=b"bad"
                self.write_package()
                with self.assertRaises(ValueError):
                    a.package_files(self.package)
                del self.files[name]
