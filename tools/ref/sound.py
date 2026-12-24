"""이식판의 소리를 DOSBox-X 녹음과 비교한다. 진행 시각이 달라 구간마다 가장 비슷한 자리를 찾는다.

  python tools/ref/sound.py opening 이식판.wav      (WAV는 dks_dev --wav로 만든다)

출력은 구간별 상관(1이면 같음), 그 자리의 시각, 음량 비율이다.
"""
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
HOP, RATE = 0.02, 11025


def load(path):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", str(path), "-vn", "-f", "s16le", "-ac", "1", "-ar", str(RATE), "-"], stdout=subprocess.PIPE, check=True).stdout
    return np.frombuffer(raw, "<i2").astype(float)


def spectrum(x):
    """시간 × 64대역의 로그 크기"""
    n, hop = 1024, int(HOP * RATE)
    frames = np.lib.stride_tricks.sliding_window_view(x, n)[::hop]
    edges = np.unique(np.geomspace(4, n // 2, 65).astype(int))
    out = []
    for i in range(0, len(frames), 2000):
        m = np.abs(np.fft.rfft(frames[i:i + 2000] * np.hanning(n), axis=1))
        out.append(np.stack([m[:, a:b].mean(1) for a, b in zip(edges, edges[1:])], 1))
    return np.log1p(np.concatenate(out) / 200).astype(np.float32)


def find(ref, part):
    """ref에서 part와 가장 비슷한 자리. 대역 평균을 뺀 정규화 상관"""
    p = part - part.mean(0)
    n, size = len(p), 1 << int(np.ceil(np.log2(len(ref) + len(p))))
    num = np.fft.irfft((np.fft.rfft(ref, size, axis=0) * np.conj(np.fft.rfft(p, size, axis=0))).sum(1), size)[:len(ref) - n]
    c1 = np.concatenate([np.zeros((1, ref.shape[1])), np.cumsum(ref, 0, dtype=float)])
    c2 = np.concatenate([[0], np.cumsum((ref.astype(float) ** 2).sum(1))])
    var = c2[n:-1] - c2[:-n - 1] - ((c1[n:-1] - c1[:-n - 1]) ** 2).sum(1) / n
    score = num / np.sqrt(np.maximum(var, 1e-3) * (p ** 2).sum() + 1e-9)
    i = int(score.argmax())
    return i, float(score[i])


def main():
    ref = load(sorted((ROOT / "work/dosbox" / sys.argv[1] / "capture").glob("*.avi"))[-1])
    port = load(sys.argv[2])
    R, P = spectrum(ref), spectrum(port)
    n = int(6 / HOP)
    for t in range(0, len(P) - n, int(12 / HOP)):
        a = port[int(t * HOP * RATE):int((t + n) * HOP * RATE)]
        if a.std() < 30:
            continue
        i, s = find(R, P[t:t + n])
        b = ref[int(i * HOP * RATE):int((i + n) * HOP * RATE)]
        print(f"이식 {t * HOP:6.1f}초  녹음 {i * HOP:6.1f}초  상관 {s:.3f}  음량 {a.std() / max(b.std(), 1):.2f}배")


if __name__ == "__main__":
    main()
