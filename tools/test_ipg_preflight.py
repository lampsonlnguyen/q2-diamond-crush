import pathlib, plistlib, struct, tempfile, unittest, zipfile
from ipg_preflight import scan

class PreflightTest(unittest.TestCase):
    def test_original_candidate_and_opaque_ipg(self):
        with tempfile.TemporaryDirectory() as td:
            root=pathlib.Path(td)
            bundle=root/"55555"
            bundle.mkdir()
            name="Executables/Bejeweled_1_1_2563296.bin"
            files={"Manifest.plist":plistlib.dumps({"GUID":"55555","Name":"Bejeweled","Version":"1.0","Platforms":[{"PlatformID":1,"BuildID":2563296,"ExecutablePath":name,"Size":80}]}),
                   "bejeweled_game1.ro":b"test", "bejeweled_game2.ro":b"test",
                   "tweakdata.txt":b"test","audio/swap.wav":b"test"}
            executable=bytearray(80)
            executable[:4]=b"eapp"
            struct.pack_into("<I",executable,16,0x18000000)
            files[name]=bytes(executable)
            for p,d in files.items():
                f=bundle/p
                f.parent.mkdir(parents=True,exist_ok=True)
                f.write_bytes(d)
            self.assertTrue(scan(bundle)["ready_for_host_probe"])
            (bundle/"audio/swap.wav").unlink()
            self.assertFalse(scan(bundle)["ready_for_host_probe"])
            path=root/"sample.ipg"
            files[name]=b"opaque"+b"\x01"*74
            files[name+".sinf"]=b"placeholder"
            with zipfile.ZipFile(path,"w") as z:
                for p,d in files.items():z.writestr(p,d)
            a=scan(path)
            self.assertFalse(a["eapp_magic"])
            self.assertFalse(a["ready_for_host_probe"])
            self.assertTrue(a["authorization_sidecar"])

if __name__=="__main__":
    unittest.main()
