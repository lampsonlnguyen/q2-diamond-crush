#!/usr/bin/env python3
"""Build private visual previews of original RO assets using the native decoder."""
import argparse
import json
import subprocess
import tempfile
import zipfile
from pathlib import Path
from inspect_original import inventory

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("ipg", type=Path)
    p.add_argument("output", type=Path)
    a=p.parse_args()
    root=Path(__file__).resolve().parents[1]
    a.output.mkdir(parents=True, exist_ok=True)
    subprocess.run(["make","preview"],cwd=root,check=True)
    with zipfile.ZipFile(a.ipg) as z, tempfile.TemporaryDirectory() as tmp:
        report=inventory(z)
        for bank in ("bejeweled_game1.ro","bejeweled_game2.ro"):
            source=Path(tmp)/bank
            source.write_bytes(z.read(bank))
            for item in report[bank]["resources"]:
                if item["kind"]!="aPLN":
                    continue
                dest=a.output/f"{source.stem}-plane-{item['id']}.ppm"
                with tempfile.TemporaryDirectory() as stage:
                    preview=Path(stage)/"preview.ppm"
                    result=subprocess.run([str(root/"build/plane-preview"),str(source),str(item["id"]),str(preview)])
                    item["preview_status"]="decoded" if result.returncode==0 else "unsupported"
                    if result.returncode==0:
                        dest.write_bytes(preview.read_bytes())
                        item["preview"]=dest.name
        (a.output/"inventory.json").write_text(json.dumps(report,indent=2)+"\n")
    print("Private previews and inventory written to",a.output)

if __name__=="__main__":
    main()
