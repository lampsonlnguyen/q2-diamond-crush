import hashlib
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import zipfile
import assemble_private as a
import prepare_assets
import finalize_release as f

class ReleaseFinalizeTest(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root=Path(tmp.name)
        self.package=self.root/"ci.zip"
        self.title=self.root/"title.dct"
        self.out=self.root/"rc.zip"
        self.title.write_bytes(b"DCTITLE1"+bytes(prepare_assets.TITLE_BYTES-8))
        elf=bytearray(52)
        elf[:6]=b"\x7fELF\x01\x01"
        struct.pack_into("<H",elf,18,8)
        self.files={n:b"fixture" for n in a.REQUIRED}
        self.files["q2app"]=b"name=Diamond Crush\ngame=1\naudio=2\n"
        self.files["q2-diamond-crush"]=bytes(elf)
        self.files["gems-cc0.dct"]=b"fixture"
        self.files["gems-cc0.json"]=b"fixture"
        with zipfile.ZipFile(self.package,"w") as z:
            for n,d in self.files.items():
                z.writestr(a.PREFIX+n,d)

    def test_finalize(self):
        digest=hashlib.sha256(self.package.read_bytes()).hexdigest()
        with patch.object(prepare_assets,"TITLE_SHA",hashlib.sha256(self.title.read_bytes()).hexdigest()), patch.object(f.subprocess,"run") as validate:
            f.finalize(self.package,self.title,self.out,digest)
            self.assertEqual(validate.call_args.args[0][-1],"--require-title")
            self.assertTrue(validate.call_args.kwargs["check"])
            with zipfile.ZipFile(self.out) as z:
                self.assertIsNone(z.testzip())
                self.assertEqual(set(z.namelist()),{a.PREFIX+n for n in a.REQUIRED|{"title.dct","gems-cc0.dct","gems-cc0.json"}})
                self.assertEqual(z.read(a.PREFIX+"q2-diamond-crush"),self.files["q2-diamond-crush"])
                self.assertEqual(z.read(a.PREFIX+"title.dct"),self.title.read_bytes())
                self.assertTrue(z.getinfo(a.PREFIX+"q2-diamond-crush").external_attr>>16&0o111)
            with self.assertRaises(FileExistsError):
                f.finalize(self.package,self.title,self.out,digest)

    def test_reject_bad_digest_and_title(self):
        with self.assertRaises(ValueError):
            f.finalize(self.package,self.title,self.out,"0"*64)
        with self.assertRaises(ValueError):
            f.finalize(self.package,self.title,self.out)
        self.assertFalse(self.out.exists())
