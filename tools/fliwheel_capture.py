#!/usr/bin/env python3
"""Add an opt-in RGBA capture hook to a private, pinned Fliwheel checkout."""
import argparse
from pathlib import Path
import subprocess

PIN="110e74aaf509de62e32f0b1fcb7d6c301b69769a"
SOURCE="core/src/sys/eapp/live_gl.rs"
HOOK=Path(__file__).with_name("fliwheel_texture_hook.rs")

def patch_source(source,hook):
    replacements=[
        ("        LiveGlUpload {\n            index,",
         "        if let Some(ref tex) = texture { dc_capture_texture(index, tex_name, \"upload\", tex); }\n        LiveGlUpload {\n            index,"),
        ("        upload.format = Some(format);\n        true",
         "        upload.format = Some(format);\n        dc_capture_texture(upload.index, upload.tex_name, \"subimage\", texture);\n        true"),
        ("        Some(CompletedFrame {",
         "        if std::env::var_os(\"DC_TEXTURE_CAPTURE_DIR\").is_some() && (self.completed_frame_index == 1 || self.completed_frame_index % 60 == 0) {\n            for upload in &self.uploads {\n                if let Some(ref tex) = upload.texture { dc_capture_texture(upload.index, upload.tex_name, \"observed\", tex); }\n            }\n        }\n        Some(CompletedFrame {"),
    ]
    for old,new in replacements:
        if source.count(old)!=1:
            raise ValueError("Unexpected Fliwheel source; refusing to patch")
        source=source.replace(old,new,1)
    return source+"\n"+hook+"\n"

def git(root,*args):
    return subprocess.check_output(["git","-C",str(root),*args])

def apply(root,check=False):
    root=Path(root).resolve()
    if git(root,"rev-parse","HEAD").decode().strip()!=PIN:
        raise ValueError("Use the pinned Fliwheel commit: "+PIN)
    original=git(root,"show",f"HEAD:{SOURCE}").decode()
    path=root/SOURCE
    patched=patch_source(original,HOOK.read_text())
    current=path.read_text()
    if current==patched:
        print("Capture hook already installed");return
    if current!=original:
        raise ValueError("Local changes to live_gl.rs; refusing to overwrite")
    if not check:
        path.write_text(patched)
    print("Capture hook validated" if check else "Capture hook installed; rebuild fliwheel")

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("checkout",type=Path)
    p.add_argument("--check",action="store_true")
    a=p.parse_args()
    apply(a.checkout,a.check)
