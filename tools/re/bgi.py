"""원본 EXE에 든 BGI 코드를 Unicorn에서 실행해 그려지는 픽셀을 얻는다. 호환 계층의 도형이 맞는지 확인하는 용도.

  python tools/re/bgi.py                  게임이 쓰는 타원들의 모양
  python tools/re/bgi.py 24 4 16 2        반지름을 지정
"""
import struct
import sys

from tds import DATA_SEG, DEFAULT_EXE, Exe
from unicorn import UC_ARCH_X86, UC_HOOK_INSN, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_MODE_16, Uc
from unicorn import x86_const as X

LOAD, STACK, RET = 0x1000, 0x9000, 0x8F00


class Bgi:
    def __init__(self, path=DEFAULT_EXE):
        exe = Exe(path)
        self.sym = {n: (s, o) for n, s, o in exe.symbols}
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_16)
        uc.mem_map(0, 0x110000)
        image = bytearray(exe.image)
        raw = open(path, "rb").read()
        count, table = struct.unpack_from("<H", raw, 6)[0], struct.unpack_from("<H", raw, 24)[0]
        for i in range(count):
            o, s = struct.unpack_from("<HH", raw, table + i * 4)
            at = s * 16 + o
            struct.pack_into("<H", image, at, (struct.unpack_from("<H", image, at)[0] + LOAD) & 0xFFFF)
        struct.pack_into("<H", image, self.sym["DGROUP@"][1], LOAD + DATA_SEG)  # C 시작 코드가 채우는 값
        uc.mem_write(LOAD * 16, bytes(image))
        self.index, self.gc, self.pixels = 0, [0] * 256, set()
        uc.hook_add(UC_HOOK_MEM_WRITE, self.on_write, begin=0xA0000, end=0xAFFFF)
        uc.hook_add(UC_HOOK_INTR, lambda *a: None)  # BIOS 호출은 무시
        uc.hook_add(UC_HOOK_INSN, self.on_out, None, 1, 0, X.UC_X86_INS_OUT)
        uc.hook_add(UC_HOOK_INSN, lambda *a: 0, None, 1, 0, X.UC_X86_INS_IN)

        # 힙이 준비되지 않았으므로 할당 함수를 "부를 때마다 64KB씩 뒤를 준다"로 바꾼다
        # mov dx, cs:[값]; add word cs:[값], 0x1000; xor ax, ax; retf
        seg, off = self.sym["__graphgetmem"]
        var = off + 15
        uc.mem_write((LOAD + seg) * 16 + off, b"\x2e\x8b\x16" + struct.pack("<H", var) + b"\x2e\x81\x06" + struct.pack("<HH", var, 0x1000)
                     + b"\x31\xc0\xcb" + struct.pack("<H", 0x6000))

    def on_out(self, uc, port, size, value, _):
        if port == 0x3CE:
            self.index = value & 255
            if size == 2:
                self.gc[self.index] = value >> 8
        elif port == 0x3CF:
            self.gc[self.index] = value & 255

    def on_write(self, uc, _access, addr, size, value, _):
        for i in range(size):
            byte = value >> (8 * i) & 255
            mode = self.gc[5] & 3
            bits = self.gc[8] & (byte if mode == 3 else 255 if mode == 2 or self.gc[1] & 15 else byte)
            at = addr + i - 0xA0000
            for b in range(8):
                if bits >> (7 - b) & 1:
                    self.pixels.add((at % 80 * 8 + b, at // 80))

    def call(self, name, *args):
        uc, (seg, off) = self.uc, self.sym[name]
        words = struct.pack(f"<2H{len(args)}H", 0, RET, *[a & 0xFFFF for a in args])
        sp = 0xF000 - len(words)
        uc.mem_write(STACK * 16 + sp, words)
        for r, v in ((X.UC_X86_REG_SS, STACK), (X.UC_X86_REG_SP, sp), (X.UC_X86_REG_DS, LOAD + DATA_SEG), (X.UC_X86_REG_ES, 0), (X.UC_X86_REG_CS, LOAD + seg)):
            uc.reg_write(r, v)
        uc.emu_start((LOAD + seg) * 16 + off, RET * 16, count=5_000_000)
        if uc.reg_read(X.UC_X86_REG_CS) != RET:
            raise RuntimeError(f"{name}이 돌아오지 않음")
        return uc.reg_read(X.UC_X86_REG_AX)

    def start(self):
        """게임처럼 드라이버 9, 모드 1로 초기화"""
        self.call("_registerbgidriver", self.sym["_EGAVGA_driver"][1], LOAD + self.sym["_EGAVGA_driver"][0])
        self.uc.mem_write(STACK * 16, struct.pack("<HHB", 9, 1, 0))
        self.call("_initgraph", 0, STACK, 2, STACK, 4, STACK)
        err = self.call("_graphresult")
        if err:
            raise RuntimeError(f"graphresult {err - 65536 if err > 32767 else err}")

    def ellipse(self, rx, ry, x=320, y=100):
        self.call("_setcolor", 15), self.call("_setfillstyle", 1, 15)
        self.pixels.clear()
        self.call("_fillellipse", x, y, rx, ry)
        return self.pixels


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    a = [int(v) for v in sys.argv[1:]] or [24, 4, 16, 2]
    g = Bgi()
    g.start()
    for rx, ry in zip(a[::2], a[1::2]):
        p = g.ellipse(rx, ry)
        print(f"rx={rx} ry={ry}: 가운데에서 잰 줄마다의 (왼쪽, 오른쪽)")
        for y in sorted({q[1] for q in p}):
            xs = sorted(q[0] - 320 for q in p if q[1] == y)
            holes = "" if len(xs) == xs[-1] - xs[0] + 1 else "  빈 곳 있음"
            print(f"  {y - 100:+d}: {xs[0]:+d} .. {xs[-1]:+d}{holes}")
