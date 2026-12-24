"""이식판의 정지 화면을 DOSBox-X 녹화와 픽셀 단위로 비교한다.

  python tools/ref/dosbox.py --scenario opening   (먼저 한 번)
  python tools/ref/compare.py opening               오프닝부터 첫 마을까지
  python tools/ref/compare.py slot2                 불러오기, 필드 이동, 맵 전환

녹화에서 --still 초 이상 멈춘 화면마다 모든 픽셀의 6비트 RGB가 똑같은 화면이 이식판에도 있는지 찾는다.
두 쪽은 진행 시각이 조금씩 다르므로 시각은 비교하지 않는다. 못 찾은 화면은 가장 가까운 것과 함께 work/compare/에 저장한다.
"""
import argparse
import os
import subprocess
import sys
import tempfile
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from verify import SCRIPTS  # noqa: E402

# 암호 문제는 시작 시각이 난수 시드다. 녹화의 DOS 시계(1995-08-01 12:00)를 Turbo C의 time()이 미국 동부시간으로 보고 4시간을 더한다
START = 807278400 + 4 * 3600 + 16
LOAD = "7000:space 9000:down 9300:space 10500:down 10800:space 12500:down 12800:space 17000:down 17300:space 25000:space 41000:down 41200:down 41500:space "
OWN = {"slot2": (LOAD + "43000:down 43500:space 45000:down 45500:space " + " ".join(f"{t}:up" for t in range(48000, 78000, 1000)), 80000)}  # 녹화용 대본과 같은 일
W, H, FPS = 640, 350, 2190197 / 31250
SIZE = W * H


def runs_of_video(path, still):
    """(시작 초, 길이 초, 화면)"""
    p = subprocess.Popen(["ffmpeg", "-v", "error", "-i", str(path), "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], stdout=subprocess.PIPE)
    out, last, start, n = [], None, 0, 0
    while True:
        b = p.stdout.read(SIZE * 3)
        if len(b) < SIZE * 3 or b != last:
            if last is not None and (n - start) / FPS >= still:
                out.append((start / FPS, (n - start) / FPS, np.frombuffer(last, np.uint8) >> 2))
            last, start = b, n
        if len(b) < SIZE * 3:
            break
        n += 1
    p.wait()
    return out


def runs_of_port(exe, keys, limit, start=START, pixels=False):
    """(시작 초, 길이 초, CRC, 화면). 화면은 pixels일 때 80ms 넘게 멈춘 것만"""
    fd, name = tempfile.mkstemp(suffix=".frames", dir=ROOT / "work")
    os.close(fd)
    try:
        subprocess.run([exe, "--keys", keys, "--limit", str(limit), "--time", str(start), "--frames", name], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        out = []
        with open(name, "rb") as f:
            while head := f.read(16):
                t, d, crc, full = (int(v) for v in np.frombuffer(head, "<u4"))
                px = None
                if full and pixels:
                    pal = np.frombuffer(f.read(48), np.uint8).reshape(16, 3)
                    px = pal, np.frombuffer(f.read(SIZE), np.uint8)
                elif full:
                    f.seek(48 + SIZE, 1)
                out.append((t / 1000, d / 1000, crc, px))
        return out
    finally:
        os.remove(name)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("capture", help="work/dosbox/ 아래의 이름")
    ap.add_argument("--script", help="입력 대본. 보통은 녹화와 같은 이름")
    ap.add_argument("--exe", type=Path, default=ROOT / "work/build/dks_dev.exe")
    ap.add_argument("--still", type=float, default=0.25)
    ap.add_argument("--limit", type=int, default=10**9, help="이식판을 돌릴 가상 시간(ms)")
    ap.add_argument("--until", type=float, default=1e9, help="녹화의 이 시각(초)까지만")
    ap.add_argument("-v", action="store_true", help="짝지은 화면을 모두 표시")
    a = ap.parse_args()
    videos = sorted((ROOT / "work/dosbox" / a.capture / "capture").glob("*.avi"))
    if not videos:
        sys.exit("녹화가 없습니다. tools/ref/dosbox.py --scenario 로 만드세요")
    keys, total = OWN.get(a.script or a.capture) or (SCRIPTS[a.script or a.capture][0], 640000)
    total = min(total, a.limit)
    head = [k for k in keys.split() if int(k.split(":")[0]) < 60000]
    with ThreadPoolExecutor(6) as pool:
        video = pool.submit(runs_of_video, videos[-1], a.still)
        whole = pool.submit(runs_of_port, a.exe, keys, total, pixels=True)
        # 대사는 키로 넘기므로 누르는 때에 따라 안 나오는 장면이 있다. 간격을 바꿔서도 돌린다
        others = [pool.submit(runs_of_port, a.exe, " ".join(head + [f"{t}:space" for t in range(60000, total, gap)]), total) for gap in (4300, 7100, 20000)]
        # 암호는 문제마다 시각으로 난수를 새로 잡는다. 녹화와 같은 문제 셋(63쪽, 62쪽, 62쪽)이 나오는 시각에 맞춘 입력
        quiz = "6000:space 6325:down 6425:space 9275:down 9305:space 12300:down 12400:space"
        others.append(pool.submit(runs_of_port, a.exe, quiz, 17000, START + 2))
        port = whole.result()
        ref = [r for r in video.result() if r[2].any() and r[0] < a.until]  # 완전히 검은 화면은 뺀다
        extra = {r[2] for o in others for r in o.result()}
    where = {}
    for i, r in enumerate(port):
        where.setdefault(r[2], []).append(i)
    shown = [i for i, r in enumerate(port) if r[3]]
    out = ROOT / "work/compare"
    out.mkdir(exist_ok=True)
    for f in out.glob("*.png"):
        f.unlink()
    at = same = 0
    missing = []
    for k, (t, d, px) in enumerate(ref):
        crc = zlib.crc32(px.tobytes())
        hit = where.get(crc)
        if hit or crc in extra:
            same += 1
            if not hit:
                continue
            at = next((i for i in hit if i >= at), hit[-1])
            if a.v:
                print(f"녹화 {t:7.2f}초 ({d:5.2f}) = 이식 {port[at][0]:7.2f}초 ({port[at][1]:5.2f})")
            continue
        img = px.reshape(-1, 3)
        near = [i for i in shown if port[at][0] - 30 < port[i][0] < port[at][0] + 100]
        diff, i = min((int((port[i][3][0][port[i][3][1]] != img).any(1).sum()), i) for i in near)
        missing.append((t, d, diff, port[i][0]))
        print(f"녹화 {t:7.2f}초 ({d:5.2f}) 없음. 가장 가까운 이식 {port[i][0]:.2f}초와 {diff}픽셀 다름")
        both = np.concatenate([img.reshape(H, W, 3), port[i][3][0][port[i][3][1]].reshape(H, W, 3)], 1)
        Image.fromarray((both << 2).astype(np.uint8)).save(out / f"{k:04}_{t:.2f}.png")
    print(f"멈춘 화면 {len(ref)}개 중 {same}개가 똑같음, {len(missing)}개 다름 (이식판 후보 {len(port)}개)")
    sys.exit(bool(missing))


if __name__ == "__main__":
    main()
