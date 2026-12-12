#!/usr/bin/env python3
"""Builds the preview page: compiles the voice to WebAssembly and puts it into the page.
Run from the preview folder: python3 build_preview.py out.html"""
import base64, subprocess, sys, tempfile, os
w = os.path.join(tempfile.mkdtemp(), "dragonfly.wasm")
subprocess.check_call(["clang", "--target=wasm32", "-O2", "-nostdlib", "-fno-exceptions", "-fno-rtti", "-Wl,--no-entry",
                       "-Wl,--export-dynamic", "-o", w, "wasm_glue.cpp"])
page = open("index.src.html").read().replace("%%WASM%%", base64.b64encode(open(w, "rb").read()).decode())
open(sys.argv[1] if len(sys.argv) > 1 else "dragonfly-preview.html", "w").write(page)
