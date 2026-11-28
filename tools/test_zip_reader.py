#!/usr/bin/env python3
"""Exercise the real target ZIP decoder using local synthetic archives."""
import io, pathlib, struct, subprocess, tempfile, unittest, zipfile,zlib

class ZipReaderTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp=tempfile.TemporaryDirectory()
        cls.root=pathlib.Path(cls.temp.name)
        cls.exe=cls.root/"zip-probe"
        subprocess.run(["cc","-std=c11","-Wall","-Wextra","-Werror","-Isrc","tests/zip_probe.c","src/zip.c","-o",str(cls.exe)],check=True)
    @classmethod
    def tearDownClass(cls):cls.temp.cleanup()
    def archive(self,data,method=zipfile.ZIP_DEFLATED,comment=b""):
        b=io.BytesIO()
        with zipfile.ZipFile(b,"w",compression=method) as z:
            z.writestr("asset",data);z.comment=comment
        return bytearray(b.getvalue())
    def run_probe(self,raw,expected,data=b"",name="asset"):
        p=self.root/"test.zip";p.write_bytes(raw)
        r=subprocess.run([str(self.exe),str(p),name],capture_output=True,timeout=5)
        self.assertEqual(r.returncode,expected,r.stderr)
        if expected==0:self.assertEqual(r.stdout,data)
    def test_valid(self):
        for method in (zipfile.ZIP_STORED,zipfile.ZIP_DEFLATED):
            for data in (b"",b"hello",b"abc"*10000,bytes(range(256))*512):
                self.run_probe(self.archive(data,method,b"comment PK\x05\x06"),0,data,"ASSET")
    def test_corrupt(self):
        raw=self.archive(b"abcdef",zipfile.ZIP_STORED)
        broken=bytearray(raw);broken[35]^=1;self.run_probe(broken,2)
        self.run_probe(raw[:-1],1)
        end=raw.rfind(b"PK\x05\x06");cd=raw.index(b"PK\x01\x02")
        broken=bytearray(raw);struct.pack_into("<I",broken,end+12,0xffffffff);self.run_probe(broken,1)
        broken=bytearray(raw);struct.pack_into("<I",broken,cd+24,0xffffffff);self.run_probe(broken,2)
        broken=bytearray(raw);struct.pack_into("<I",broken,cd+42,0xffffffff);self.run_probe(broken,1)
        broken=bytearray(raw);broken[30]=ord("x");self.run_probe(broken,2)
        broken=bytearray(raw);struct.pack_into("<H",broken,end+10,2);self.run_probe(broken,1)
        broken=bytearray(raw);struct.pack_into("<H",broken,cd+8,1);self.run_probe(broken,2)
    def test_case_collision(self):
        b=io.BytesIO()
        with zipfile.ZipFile(b,"w") as z:z.writestr("asset",b"a");z.writestr("ASSET",b"b")
        self.run_probe(b.getvalue(),2)
    def test_data_descriptor(self):
        class Stream(io.BytesIO):
            def seekable(self):return False
            def seek(self,*args):raise OSError("not seekable")
        b=Stream();data=b"hello"*100
        with zipfile.ZipFile(b,"w",compression=zipfile.ZIP_DEFLATED) as z:z.writestr("asset",data)
        self.run_probe(b.getvalue(),0,data)
