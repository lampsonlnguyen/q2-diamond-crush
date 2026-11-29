import tempfile
import unittest
import zipfile
import wave
import io
from pathlib import Path
from renderer_smoke import archive, plane, bank
from review_original_assets import review

class AssetReviewTest(unittest.TestCase):
    def test_review(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            ipg=root/"original.ipg"
            with zipfile.ZipFile(ipg,"w") as z:
                z.writestr("bejeweled_game1.ro",archive([(b"aPLN",1,plane(10,10))]))
                z.writestr("bejeweled_game2.ro",archive([(b"aBST",1,bank(162,6)),(b"aBST",12,bank(169,10))]))
                wav=io.BytesIO()
                with wave.open(wav,"wb") as w:
                    w.setnchannels(1);w.setsampwidth(2);w.setframerate(22050);w.writeframes(b"\0\0"*22)
                z.writestr("audio/swap.wav",wav.getvalue())
                z.writestr("audio/click.wav",wav.getvalue())
                z.writestr("m1.m4a",b"synthetic metadata fixture")
            out=root/"review"
            report=review(ipg,out,Path("build"))
            self.assertEqual(report["decoded"],{"planes":1,"sprites":16,"unsupported":0})
            self.assertTrue(report["wav"][0]["runtime_cue"])
            self.assertFalse(report["wav"][1]["runtime_cue"])
            self.assertEqual(report["bejeweled_game2.ro"]["resources"][0]["sprites"][0]["visible_pixels"],1)
            self.assertEqual(len(report["music"]),1)
            self.assertTrue((out/"sprites-01.png").is_file())
            self.assertTrue((out/"inventory.json").is_file())
            with self.assertRaises(FileExistsError):
                review(ipg,out,Path("build"))

if __name__=="__main__":
    unittest.main()
