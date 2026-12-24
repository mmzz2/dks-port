"""함수를 심볼 주석과 함께 디스어셈블한다. 예: python tools/re/disasm.py main putbbm"""
import argparse
import re
import sys
from capstone import CS_ARCH_X86, CS_MODE_16, Cs
from tds import DATA_SEG, DEFAULT_EXE, Exe

ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument("names", nargs="+")
ap.add_argument("--exe", default=DEFAULT_EXE)
a = ap.parse_args()
sys.stdout.reconfigure(encoding="utf-8")
exe = Exe(a.exe)
code = {(s, o): n for n, s, o in exe.symbols if s != DATA_SEG}
data = {o: n for n, s, o in exe.symbols if s == DATA_SEG}
funcs = {f[0]: f for f in exe.functions()}
md = Cs(CS_ARCH_X86, CS_MODE_16)
for want in a.names:
    f = funcs.get(want) or funcs.get("_" + want)
    if not f:
        sys.exit(f"없는 함수: {want}")
    name, seg, off, size = f
    print(f"\n==== {name} {seg:04x}:{off:04x} ({size} bytes)")
    for i in md.disasm(exe.image[seg * 16 + off:seg * 16 + off + size], off):
        notes = []
        m = re.fullmatch(r"(\w+), (\w+)", i.op_str) if i.mnemonic == "lcall" else None
        if m:
            notes.append(code.get((int(m[1], 0), int(m[2], 0)), "?"))
        elif i.mnemonic == "call" and i.op_str[0].isdigit():
            notes.append(code.get((seg, int(i.op_str, 0)), "?"))
        notes += [data[int(h, 16)] for h in re.findall(r"\[(0x[0-9a-f]+)\]", i.op_str) if int(h, 16) in data]
        print(f"{i.address:04x}  {i.mnemonic + ' ' + i.op_str:<42}{' '.join(notes)}".rstrip())
