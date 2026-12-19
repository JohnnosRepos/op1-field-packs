#!/usr/bin/env python3
"""No division for the unit: fails if Dragonfly's source divides in a way the base cannot serve.

The unit's Blackfin has no divide instruction and the base offers no ___divsi3, ___udivsi3, ___modsi3 or ___umodsi3: a
pack that calls one is left out at boot ("nobody offers the name it needs, ___divsi3"; 14 Dec 2026, from 21 signed
divides by constants such as (res * 3) / 5). gcc calls them even for a constant divisor that is not a power of two.
So: divide only by a power of two (a shift), or through the helpers (df::udiv, gfx::sdiv, or a multiply and a shift).

Two checks, run before sending a patch:
  1. the source: every / and % outside comments and strings must divide by a power-of-two literal, or be one of the
     compile-time constants listed in ALLOWED;
  2. the object: dragonfly.cpp built by clang for armv6m (no divide instruction either) must call no signed divide
     (__aeabi_idiv, __aeabi_idivmod). (Unsigned __aeabi_uidiv shows up from clang turning df::udivmod's loop back
     into a division; gcc for the unit does not, so it is not checked here. The Mac's build greps its .s for all four.)

  python3 tools/div_check.py [<open-field>/module]
"""
import os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FILES = ["dragonfly.cpp", "swamp.h", "synth.h", "duo.h", "duo_morph.h", "fx.h", "gfx.h", "dfaa.h", "aalink.h", "duolink.h", "arp.h"]
ALLOWED = ["FRAMES / SUB", "16384 / DBLEND", "0xffffffffu / 192u"]   # folded by the compiler


def strip(s):
    out, i, n = [], 0, len(s)
    while i < n:
        if s.startswith("//", i):
            j = s.find("\n", i); i = n if j < 0 else j; continue
        if s.startswith("/*", i):
            j = s.find("*/", i + 2); out.append("\n" * s.count("\n", i, n if j < 0 else j)); i = n if j < 0 else j + 2; continue
        c = s[i]
        if c in "\"'":
            j = i + 1
            while j < n and s[j] != c:
                j += 2 if s[j] == "\\" else 1
            out.append(c + c); i = j + 1; continue
        out.append(c); i += 1
    return "".join(out)


def source_check():
    bad = []
    for f in FILES:
        path = os.path.join(HERE, f)
        if not os.path.exists(path):
            continue
        for ln, line in enumerate(strip(open(path).read()).split("\n"), 1):
            if line.lstrip().startswith("#") or "static_assert" in line:
                continue
            for m in re.finditer(r"(?<![/*])([/%])(=?)(?![/*])\s*([^\s;,)]*)", line):
                rhs = m.group(3)
                num = re.match(r"^\(?\s*(0x[0-9a-fA-F]+|\d+)[uUlL]*$", rhs.rstrip(")"))
                if num:
                    v = int(num.group(1), 0)
                    if v and not (v & (v - 1)):
                        continue
                if any(a in line for a in ALLOWED):
                    continue
                bad.append(f"{f}:{ln}: {line.strip()[:120]}")
    return bad


def object_check(module):
    with tempfile.TemporaryDirectory() as t:
        obj = os.path.join(t, "df.o")
        r = subprocess.run(["clang", "--target=armv6m-none-eabi", "-O2", "-c", "-ffreestanding", "-fno-exceptions",
                            "-fno-rtti", "-I" + module, "-o", obj, os.path.join(HERE, "dragonfly.cpp")],
                           capture_output=True, text=True)
        if r.returncode:
            return ["clang failed: " + r.stderr[-400:]]
        nm = subprocess.run(["llvm-nm", obj], capture_output=True, text=True).stdout
        return [l.strip() for l in nm.splitlines() if re.search(r"U __aeabi_(idiv|idivmod)\b", l)]


if __name__ == "__main__":
    bad = source_check()
    module = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("OPEN_FIELD_MODULE", "")
    if module:
        bad += object_check(module)
    for b in bad:
        print("divides:", b)
    print("div_check:", "FAILED" if bad else "ok", f"({len(bad)})")
    sys.exit(1 if bad else 0)
