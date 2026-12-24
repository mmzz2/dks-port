"""원본 음악 드라이버(TCSND1)를 Unicorn에서 실행해, OPL2에 쓰는 값이 이식판과 같은지 곡마다 비교한다.

타이머 인터럽트 한 번마다의 쓰기를 순서까지 비교한다. 하나라도 다르면 종료 코드 1.
"""
import argparse
import os
import struct
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/re"), str(ROOT / "tools/assets")]
import formats as F  # noqa: E402
from bgi import LOAD, RET, STACK, X, Bgi  # noqa: E402

DRIVER, SONG, STUB = LOAD + 12629, 0x6000, 0x8E00


class Music(Bgi):
    def __init__(self):
        super().__init__()
        self.log, self.reg = [], 0
        uc, base = self.uc, DRIVER * 16
        near = 0x78F  # 초기화는 가까운 호출이라 원거리로 부를 수 있게 감싼다. 자리는 저작권 문구 위
        self.sym["init"] = (12629, 0x1E0)
        uc.mem_write(base + 0x1E0, b"\xe8" + struct.pack("<h", near - 0x1E3) + b"\xcb")
        self.sym["isr"] = (12629, 0x388)
        self.call("init")
        uc.mem_write(STUB * 16, b"\xcf")  # 이전 타이머 인터럽트 대신 iret
        uc.mem_write(base + 0x27B, struct.pack("<HH", 0, STUB))
        self.log.clear()

    def on_out(self, uc, port, size, value, _):
        if port == 0x388:
            self.reg = value & 255
        elif port == 0x389:
            self.log.append(self.reg << 8 | value & 255)

    def tick(self):
        uc = self.uc
        sp = 0xF000 - 6
        uc.mem_write(STACK * 16 + sp, struct.pack("<3H", 0, RET, 2))
        for r, v in ((X.UC_X86_REG_SS, STACK), (X.UC_X86_REG_SP, sp), (X.UC_X86_REG_CS, DRIVER)):
            uc.reg_write(r, v)
        uc.emu_start(DRIVER * 16 + 0x388, RET * 16, count=2_000_000)


def original(args):
    song, ticks = args
    m = Music()
    m.uc.mem_write(SONG * 16, bytes(F.entry("SOUND.0", song)))
    m.call("_playsong", 0xFFFF, 0, SONG)
    m.call("_setvolume", 70)
    for _ in range(ticks):
        m.log.append(0xFFFF)
        m.tick()
    m.log.append(0xFFFF)
    m.call("_stopsong")
    return np.array(m.log, np.uint16)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--exe", type=Path, default=ROOT / "work/build/dks_dev.exe")
    ap.add_argument("--seconds", type=float, default=100, help="곡마다 비교할 길이. 되풀이까지 보려면 곡(최대 88초)보다 길게")
    a = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    ticks = int(a.seconds * 1e6 / 3434)
    out = ROOT / "work/music.bin"
    subprocess.run([a.exe, "music", "private/ELCID", out, str(ticks)], cwd=ROOT, check=True)
    data, port = out.read_bytes(), []
    out.unlink()
    while data:
        n = struct.unpack_from("<I", data)[0]
        port.append(np.frombuffer(data, "<u2", n, 4))
        data = data[4 + n * 2:]
    bad = 0
    with ProcessPoolExecutor(max(1, (os.cpu_count() or 2) - 2)) as pool:
        for i, ref in enumerate(pool.map(original, [(i, ticks) for i in range(len(port))])):
            mine, n = port[i], min(len(ref), len(port[i]))
            diff = np.nonzero(ref[:n] != mine[:n])[0]
            if len(diff) or len(ref) != len(mine):
                bad += 1
                k = int(diff[0]) if len(diff) else n
                at = int((ref[:k] == 0xFFFF).sum()) * 3434 / 1e6
                print(f"곡 {i}: {at:.2f}초에서 다름. 원본 {[f'{v:04x}' for v in ref[k:k + 8]]} 이식 {[f'{v:04x}' for v in mine[k:k + 8]]}")
            else:
                print(f"곡 {i}: 쓰기 {int((ref != 0xFFFF).sum())}번 일치")
    print("모두 일치" if not bad else f"{bad}곡 다름")
    sys.exit(bool(bad))


if __name__ == "__main__":
    main()
