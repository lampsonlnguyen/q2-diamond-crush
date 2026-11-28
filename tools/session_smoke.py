#!/usr/bin/env python3
"""Run production game_main with synthetic assets and scripted host input."""
from pathlib import Path
import subprocess
import tempfile
import zipfile
from renderer_smoke import archive, plane, bank

def fixture(root):
    (root/".dc-session-fixture").touch()
    with zipfile.ZipFile(root/"Bejeweled 1.0.ipg","w",compression=zipfile.ZIP_DEFLATED) as z:
        z.writestr("bejeweled_game1.ro", archive([(b"aPLN",i,plane(320,240)) for i in range(1,7)]))
        z.writestr("bejeweled_game2.ro", archive([(b"aPLN",1,plane(240,240)),(b"aBST",1,bank(162,6)),(b"aBST",12,bank(169,10))]))
    # Synthetic valid art only, not original title or gems.
    (root/"title.dct").write_bytes(b"DCTITLE1"+bytes(286220-8))
    colors=[(230,20,20),(20,220,20),(20,20,230),(220,210,20),(180,20,200),(240,120,20),(230,230,230)]
    (root/"gems.dct").write_bytes(b"DCGEMS01"+b"".join(bytes((*rgb,255))*784 for rgb in colors))

def main():
    exe=Path("build/session-driver").resolve()
    for scenario in range(3):
        with tempfile.TemporaryDirectory(prefix="dc-session-") as tmp:
            root=Path(tmp);fixture(root)
            subprocess.run([str(exe),str(root),str(scenario)],check=True,timeout=30)
    print("Production game loop integration: 3 scenarios passed")
if __name__=="__main__": main()
