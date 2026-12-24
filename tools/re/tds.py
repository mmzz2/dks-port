"""DKS.EXE 끝에 붙은 Turbo Debugger 심볼(TDS 2.08)과 MZ 이미지를 읽는다."""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_EXE = ROOT / "private" / "ELCID" / "DKS.EXE"
TDS_MAGIC = 0x52FB
DATA_SEG = 0x39B2                   # DGROUP
GAME_SEG_FIRST, GAME_SEG_END = 0x05A9, 0x30EA  # 게임 코드 세그먼트 [first, end)


class Exe:
    def __init__(self, path=DEFAULT_EXE):
        raw = Path(path).read_bytes()
        magic, last, pages, _, hdr_paras = struct.unpack_from("<5H", raw)
        if magic != 0x5A4D:
            raise ValueError(f"MZ 실행 파일이 아님: {path}")
        end = pages * 512 - (512 - last if last else 0)
        self.image = raw[hdr_paras * 16:end]
        self.symbols = self._parse_tds(raw[end:])

    @staticmethod
    def _parse_tds(t):
        """[(이름, 세그먼트, 오프셋)] 목록을 돌려준다. 이름 앞의 '_'는 그대로 둔다."""
        magic, _, pool, _, _, _, nsyms = struct.unpack_from("<2HI4H", t)
        if magic != TDS_MAGIC:
            raise ValueError("디버그 심볼이 없음")
        names = [n.decode("latin1") for n in t[-pool:].split(b"\0")]
        out = []
        for i in range(nsyms):
            name, _type, off, seg, _flags = struct.unpack_from("<4HB", t, 48 + i * 9)
            out.append((names[name - 1], seg, off))
        return out

    def functions(self):
        """게임 함수 [(이름, 세그먼트, 오프셋, 길이)]. 길이는 다음 코드 심볼까지."""
        code = sorted({(s * 16 + o, s, o, n) for n, s, o in self.symbols if s and s < DATA_SEG})
        return [(n, s, o, code[i + 1][0] - a) for i, (a, s, o, n) in enumerate(code[:-1])
                if GAME_SEG_FIRST <= s < GAME_SEG_END]

    def data(self, off, size):
        base = DATA_SEG * 16 + off
        return self.image[base:base + size]
