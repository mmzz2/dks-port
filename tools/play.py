"""새 게임부터 엔딩까지 키 입력만으로 자동 플레이한다. 게임의 메모리는 읽기만 하고 고치지 않는다.

  python tools/play.py              끝난 데서 이어서. 처음이면 새 게임부터 (엔딩까지 3~4분, --total로 시간 제한)
  python tools/play.py --from 12    12째 구간부터 다시
  python tools/play.py --check -v   기록을 원본 코드와 이식판에서 다시 돌려 화면, 메모리, 저장을 비교한다

이야기가 나아갈 때마다 게임 안에서 저장하고 구간을 끊는다. work/play/NNN.lbr3가 그 구간의 시작, NNN.keys가 누른 키다.
사람처럼 전투에서 지면 마지막 저장에서 다시 하며, 난수가 다른 여러 시도를 동시에 해서 먼저 끝난 것을 쓴다.
구간이 저장으로 이어져 있으므로 비교는 구간마다 따로 할 수 있다.

원본 게임 폴더(private/ELCID)가 필요하다.
"""
import argparse
import functools
import json
import random
import shutil
import struct
import subprocess
import sys
import time
from collections import deque
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor, as_completed
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import verify_field as field  # noqa: E402

EXE, OUT = ROOT / "work/build/dks_dev.exe", ROOT / "work/play"
NONE, WALK, WORLD, LIST, BAG_, SPELLS, COMMAND, ORDER, TARGET, TEXT, AUTO = range(11)
KEYS = dict(space=0x3920, esc=0x011B, up=0x4800, down=0x5000, left=0x4B00, right=0x4D00, enter=0x1C0D, t=0x1474, d=0x2064)
DS = 0x49B20
data = field.data
L5, L6, L7, L8, L9, LB2, LB3, L0 = (data(n) for n in ("LBR5", "LBR6", "LBR7", "LBR8", "LBR9", "LBR2", "LBR3", "LBR0"))
exe = field.tds.Exe(field.tds.DEFAULT_EXE)
STEPS = exe.data(0xE4C, 94)
AFFINITY = struct.unpack("<121h", exe.data(0x420, 242))
ONCE = exe.data(0xFD4, 320)  # 물건마다 (쓰면 없어지는지, 버릴 수 없는지)
CAMP, WARP = 13, 7
TOWNS, TOWN_AT = 0x404, 0x3DC  # 가 본 마을, 마을의 월드맵 칸


CHAIN = OUT / "chain.json"


class Stop(Exception):
    pass


class Game:
    """게임이 입력을 기다릴 때마다의 상태와 키 보내기"""

    def __init__(self, save, keys, log=None, limit=10**9, extra=()):
        cmd = [EXE, "--play", "--release", "--lbr3", save, "--keys", keys, "--limit", str(limit), *map(str, extra)]
        self.p = subprocess.Popen([str(c) for c in cmd], cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=log or subprocess.DEVNULL, bufsize=1 << 16)
        self.asked = 0
        self.read()

    def read(self):
        b = self.p.stdout.read(26 + 0x3400)
        if len(b) < 26 + 0x3400:
            raise Stop(f"게임이 끝남 (종료 코드 {self.p.wait()})")
        self.us = struct.unpack_from("<Q", b)[0]
        self.wait = struct.unpack_from("<9h", b, 8)
        self.kind = self.wait[0]
        self.ds = b[26:]
        self.asked += 1

    def press(self, key, pause=1):
        self.p.stdin.write(b"K" + struct.pack("<2H", KEYS[key] if key else 0, pause))
        self.p.stdin.flush()
        self.read()

    def peek(self, at, n):
        self.p.stdin.write(b"R" + struct.pack("<2I", at, n))
        self.p.stdin.flush()
        return self.p.stdout.read(n)

    def quit(self):
        if self.p.poll() is None:
            self.p.stdin.write(b"Q")
            self.p.stdin.close()
            self.p.stdout.read()
            self.p.wait()

    # 데이터 세그먼트
    def u8(self, at): return self.ds[at]
    def u16(self, at): return struct.unpack_from("<H", self.ds, at)[0]
    def i16(self, at): return struct.unpack_from("<h", self.ds, at)[0]
    def far(self, at): return self.u16(at + 2) * 16 + self.u16(at)
    def stat(self, who, k): return struct.unpack_from("<2H", self.ds, 0x910 + who * 0x34 + k * 4)  # 최대, 현재
    def op(self, who): return self.ds[0xB4C + who * 20:][:20]
    def spells(self, who): return self.ds[0xC2A + who * 20:][:20]
    def gear(self, who): return self.ds[0xD06 + who * 8:][:8]
    def have(self, item): return sum(self.ds[0xD5E + i * 2 + 1] for i in range(45) if self.ds[0xD5E + i * 2] == item)
    def slot(self, item): return next(i for i in range(45) if self.ds[0xD5E + i * 2] == item)
    def party(self): return [i for i in range(5) if self.stat(i, 0)[0]]

    map = property(lambda s: s.u8(0x8B8))
    progress = property(lambda s: s.u8(0x8B9))
    money = property(lambda s: s.u16(0xC28))
    cell = property(lambda s: (s.i16(0x2478) + 5) * s.i16(0x2482) + s.i16(0x246E) + 7)
    width = property(lambda s: s.i16(0x2482))
    cursor = property(lambda s: (s.u16(0x900), s.u16(0x902)))


# ── 맵 ──
TRAPS = {(54, 2), (56, 7), (121, 0)}  # 원본에서 벽 속으로 떨어지는 출구. 이식판은 고쳤지만 기록을 원본과 비교하려고 피한다


class Map:
    """진행도와 연 문에 따른 맵 한 장의 충돌, 출구, 사건"""

    def __init__(self, m, progress, gkans, sheep=None):
        r = L7[m * 70:][:70]
        self.no, self.npcs = m, m != 1 and r[20] == 1
        lay = 1 if m == 1 else r[28]
        self.w, self.h = field.size_of(m)
        n = self.w * self.h
        walls = field.lump(field.DITO[1], lay)
        self.walls = bytearray(walls[24:][:n] if self.npcs else walls[:n])
        self.events = bytearray(field.lump(field.DITO[2], lay)[:n])
        self.tiles = field.lump(field.DITO[0], lay)[4:][:n]
        self.exits, self.at = bytearray(r[34:42]), struct.unpack("<8h", r[49:65])
        self.gkan = bytearray(r[65:70])
        self.rate, self.enemies = r[25], r[27]
        self.ba, self.bano = r[0:6], r[6:12]
        p = LB2[(m - 1) * 63 + 2500:][:63]
        if m > 1 and p[0] < progress:
            for i in range(8):
                if p[1] and p[5 + i]:
                    self.exits[i] = p[5 + i]
            for i in range(5):
                if p[2] and p[13 + i]:
                    self.gkan[i] = p[13 + i]
            for i in range(9):
                at = struct.unpack_from("<H", p, 18 + i * 2)[0]
                if p[3] and at and at < n:
                    self.walls[at], self.events[at] = p[36 + i * 3 + 1], p[36 + i * 3 + 2]
        for g in self.gkan:
            if g and gkans[g - 1] == 12:
                self.open(g)
        self.sheep = sheep
        self.table = {}
        self.chests = [c for c, ev in enumerate(self.events) if 25 <= ev < 31]

    def open(self, g):
        p = device(g)
        if p[2] > 0:
            self.walls[p[2]] = 0
        if p[0] >= 0 and (self.walls[p[0]] < 10 or self.walls[p[0]] == 18):
            self.walls[p[0]] = 0

    def steps(self, c):  # moves를 기억해 둔 것
        r = self.table.get(c)
        if r is None:
            r = self.table[c] = [(k, (*t, False)) for k, t in self.moves(c)] if 0 <= c < len(self.walls) else []
        return list(r)

    def moves(self, c, here=None):
        """(키, 도착 (맵, 칸))"""
        w, x, y = self.w, c % self.w, c // self.w
        under = self.walls[c] if here is None else here
        world = self.no == 1
        up_from, down_from = ((1, 3), (2, 3)) if world else ((7, 9), (8, 9))
        for key, d, ok in (("left", -1, x > (8 if world else 7)), ("right", 1, x < (w - 9 if world else w - 7)),
                           ("up", -w, y > (6 if world else 5)),
                           ("down", w, y < (self.h - 8 if world else self.h - 5))):
            if not ok:
                continue
            t = c + d
            v = self.walls[t]
            if world:
                if v == 4:
                    continue
                if v > 4:
                    gate = v - 5
                    if gate < 21 and (gate != 16 or self.sheep[2] < 0x25):
                        yield key, (self.sheep[0][gate], self.sheep[1][gate])
                    continue
            else:
                if v >= 18 or (key == "down" and v in (7, 9)):
                    continue
                if (self.no, v - 10) in TRAPS:
                    continue
                if v > 9 and self.exits[v - 10]:
                    yield key, (self.exits[v - 10], self.at[v - 10])
                    continue
            if (key == "up" and under in up_from) or (key == "down" and under in down_from):
                continue  # 한쪽이 막힌 칸이라도 출구로는 나갈 수 있다
            yield key, (self.no, t)


def device(g):  # 장치의 표: 바꿀 칸과 타일 두 쌍(또는 맵과 칸), 이야기가 넘어가는지, 그리는지
    return struct.unpack_from("<6h", LB3, (g - 1) * 12 + 9510)


class Atlas:
    def __init__(self, g):
        self.progress, self.gkans = g.progress, bytes(g.ds[0x716:0x816])
        self.sheep = (g.ds[0x39F:0x39F + 21], struct.unpack_from("<21h", g.ds, 0x3B4), g.progress)
        self.maps = {}

    def fresh(self, g):
        return self.progress == g.progress and self.gkans == g.ds[0x716:0x816]

    def __getitem__(self, m):
        if m not in self.maps:
            self.maps[m] = Map(m, self.progress, self.gkans, self.sheep)
        return self.maps[m]

    def search(self, start, goal=None, here=None, avoid=(), boat=None, only=None):
        """start에서 갈 수 있는 모든 곳의 (이전 자리, 키). goal(맵, 칸)이 참이면 멈춘다. 배는 칸에 True가 붙는다"""
        start = (*start, False) if len(start) == 2 else start
        seen, q = {start: None}, deque([start])
        while q:
            s = q.popleft()
            m, c, sail = s
            if goal and s != start and goal(m, c):
                return seen, s
            mp = self[m]
            if sail:  # 배는 물 타일로만 가고, 뭍에 닿으면 내린다
                nxt = []
                for key, d in (("left", -1), ("right", 1), ("up", -mp.w), ("down", mp.w)):
                    t = c + d
                    x, y = t % mp.w, t // mp.w
                    if not (8 <= x < mp.w - 8 and 6 <= y < mp.h - 7):
                        continue
                    if mp.tiles[t] == 0x29:
                        nxt.append((key, (1, t, True)))
                    elif mp.walls[t] == 0:
                        nxt.append((key, (1, t, False)))
            else:
                nxt = mp.steps(c) if s != start else [(k, (*t, False)) for k, t in mp.moves(c, here)]
                if m == 1 and boat is not None and c == boat:
                    for key, d in (("left", -1), ("right", 1), ("up", -mp.w), ("down", mp.w)):
                        if mp.tiles[c + d] == 0x29:
                            nxt.append((key, (1, c + d, True)))
                ev = mp.events[c] if m != 1 else 0
                if 35 <= ev < 40 and mp.gkan[ev - 35] and self.gkans[mp.gkan[ev - 35] - 1] == 3:
                    p = device(mp.gkan[ev - 35])
                    nxt.append(("d", (p[0], p[1], False)))
            for key, t in nxt:
                if t not in seen and (not avoid or t[:2] not in avoid) and (only is None or t[0] == only) and 0 < t[0] < 255:
                    seen[t] = (s, key)
                    q.append(t)
        return seen, None


def route(seen, s):
    out = []
    while seen[s]:
        s, key = seen[s]
        out.append((key, s))
    return out[::-1]


# ── 물건과 기술 ──
def spell(n):
    r = L6[(n - 1) * 49:][:49]
    hp, eff = struct.unpack_from("<2h", r, 45)
    cost = struct.unpack_from("<6h", r, 8)
    return dict(n=n, usable=r[0], kind=r[2], now=struct.unpack_from("b", r, 3)[0], nature=r[4], what=r[5], all=r[7] == 1, chp=cost[0], cmp=cost[1], hp=hp, eff=eff, field=cost[2], func=cost[3])


SPELL = [None] + [spell(n) for n in range(1, 289)]


@functools.lru_cache(None)
def item(i):
    r = struct.unpack_from("<14h", L5, i * 28)
    return dict(who=r[0], slot=r[1], stats=r[2:9], mood=r[9], weapon=r[10], nature=r[11], sell=r[12], buy=r[13])


def fits(it, job):
    w = it["who"]
    return w == 0 or (0 < w < 9 and job + 1 == w) or (w == 9 and job < 3) or (w == 10 and (job < 3 or job == 5)) or (w == 11 and job > 4) or (w == 12 and job < 2) or (w == 13 and job > 5)


WEIGHT = (.05, 1, 1, .8, .3, .3, .7)


@functools.lru_cache(None)
def worth(i):
    return sum(a * b for a, b in zip(item(i)["stats"], WEIGHT)) if i else 0


# ── 플레이어 ──
def jobs(m):  # 맵의 인물들이 하는 일. 1~4 상점, 5 여관
    r = L7[m * 70:][:70]
    return L8[r[21] * 0xE0 + 56:][:12] if r[28] and r[20] == 1 else b""


INNS = {m: jobs(m).index(5) for m in range(2, 256) if 5 in jobs(m)}


def stock(m):
    """맵의 상점에서 파는 것: (인물, 몇째 줄, 물건, 깎은 값, 깎을 횟수, 물건 가짓수)"""
    r = L7[m * 70:][:70]
    if r[22] != 1:
        return []
    d, out = L9[r[23] * 0xB8:][:0xB8], []
    for who, j in enumerate(jobs(m)):
        if 1 <= j <= 4:
            goods = d[(j - 1) * 10:][:10]
            goods = goods[:goods.index(0)] if 0 in goods else goods
            haggle = d[120 + (j - 1) * 5:][:5]
            cut = 0 if not haggle[0] else 1 if not haggle[1] else 2
            for i, it in enumerate(goods):
                out.append((who, i + 1, it, struct.unpack_from("<H", d, 40 + (j - 1) * 20 + i * 2)[0] * (10, 8, 6)[cut] / 10, cut, len(goods)))
    return out


SHOPS = {m: stock(m) for m in range(2, 256) if stock(m)}


class Player:
    def __init__(self, g, seed=1, say=print):
        self.g, self.rnd, self.say = g, random.Random(seed), say
        self.atlas = None
        self.empty = set()      # 뒤져 본 상자 (맵, 칸)
        self.guards = set()     # 비켜 주지 않는 인물의 자리 (맵, 칸)
        self.kept = set()       # 버릴 수 없는 물건
        self.unfit = set()      # 바꿔 봐야 소용없는 장비
        self.battle = 0
        self.stuck = 0
        self.shopped = {}
        self.where = None

    # ── 화면 조작 ──
    def settle(self, key="space"):
        """대사와 연출을 넘기고 다음에 고를 것이 나올 때까지"""
        g = self.g
        n = 0
        while g.kind in (NONE, TEXT, AUTO):
            if g.kind == AUTO:
                g.press(None, 50)
            else:
                g.press(key, 60 if g.kind == TEXT else 700)
            n += 1
            if n > 20000:
                raise Stop("대사가 끝나지 않음")

    def move(self, x0, y0, w, h):
        g = self.g
        for _ in range(120):
            x, y = g.cursor
            if y < y0:
                k = "down"
            elif y >= y0 + h:
                k = "up"
            elif x < x0:
                k = "right"
            elif x >= x0 + w:
                k = "left"
            else:
                return True
            g.press(k)
        raise Stop(f"커서가 가지 않음 {g.wait} {g.cursor} {(x0, y0, w, h)}")

    def click(self, x0, y0, w, h):
        self.move(x0, y0, w, h)
        self.g.press("space")

    def choose(self, row):
        """List에서 row(1부터). 0이면 취소"""
        g = self.g
        self.settle()
        if g.kind != LIST:
            raise Stop(f"고를 목록이 없음 {g.wait}")
        _, x, y, rows, w, *_ = g.wait
        if row == 0:
            return g.press("esc")
        if w == 0:  # 세이브 칸
            for _ in range(row - 1):
                g.press("down")
            return g.press("space")
        self.click(x, y + (row - 1) * 20, w, 20)

    def bag(self, slot):
        g = self.g
        self.settle()
        _, x, y, *_ = g.wait
        self.click(x + slot // 15 * 120, y + slot % 15 * 20, 80, 20)

    def field(self):
        """필드로 돌아올 때까지 취소한다"""
        g = self.g
        for _ in range(60):
            self.settle("esc")  # Space로 넘기면 남은 키가 다음 목록에서 무언가를 고른다
            if g.kind in (WALK, WORLD, COMMAND, TARGET):
                return
            before = g.wait
            g.press("esc")
            if g.wait == before and g.kind == LIST:  # Esc가 안 되는 질문은 둘째(그만둔다)를 고른다
                self.choose(2)
        raise Stop(f"메뉴에서 못 나옴 {g.wait}")

    def menu(self, row):
        for _ in range(8):
            self.g.press("space")
            if self.g.kind == LIST:
                break
            if self.g.kind not in (WALK, WORLD):
                self.settle()
        self.choose(row)

    # ── 메뉴로 하는 일 ──
    def use(self, it, who=None):
        """소지품을 쓴다. who는 인물 번호"""
        g = self.g
        self.menu(5)
        self.settle()
        self.bag(g.slot(it))
        self.choose(1)
        if who is not None:
            self.choose(g.party().index(who) + 1)

    def cast(self, who, slot, target):
        g = self.g
        self.menu(4)
        self.choose(g.party().index(who) + 1)
        self.settle()
        if g.kind != SPELLS:
            return self.field()
        self.click(g.wait[1] + slot // 10 * 96, g.wait[2] + slot % 10 * 20, 96, 20)
        if target is not None:
            self.settle()
            if g.kind == LIST:
                self.choose(g.party().index(target) + 1)
        self.field()

    def save(self):
        self.menu(7)
        self.choose(1)
        self.choose(1)
        self.choose(1)
        self.field()

    # ── 몸 상태 ──
    def health(self):
        g = self.g
        p = g.party()
        now = [g.stat(i, 0) for i in p]
        return min((c / m if m else 1) for m, c in now), sum(c == 0 for _, c in now)

    def mana(self):
        s = [self.g.stat(i, 1) for i in self.g.party()]
        return sum(c for _, c in s) / max(1, sum(m for m, _ in s))

    def care(self):
        """다친 곳을 고친다. 무언가 했으면 True"""
        g = self.g
        low, dead = self.health()
        party = g.party()
        if (dead or low < .45 or self.mana() < .2) and g.have(CAMP) and self.where != "town":
            self.use(CAMP)
            self.field()
            return True
        poisoned = [i for i in party if g.op(i)[13] == 1 and g.stat(i, 0)[1]]
        for i in party:
            m, c = g.stat(i, 0)
            if c == 0:
                kinds, need = lambda s: s["what"] == 20 and s["eff"] > 0, True
            elif i in poisoned:
                kinds, need = lambda s: s["what"] == 10 and s["eff"] > 0, True
            elif c < m * .55:
                kinds, need = lambda s: s["hp"] > 0, True
            else:
                continue
            for who in party:
                if g.stat(who, 0)[1] == 0:
                    continue
                for slot, n in enumerate(g.spells(who)):
                    if n and n < 129 and SPELL[n]["usable"] == 1 and SPELL[n]["field"] == 0 and kinds(SPELL[n]) and g.stat(who, 1)[1] >= SPELL[n]["cmp"] and g.stat(who, 0)[1] > SPELL[n]["chp"]:
                        self.cast(who, slot, i)
                        return True
            for k in range(45):
                it = g.ds[0xD5E + k * 2]
                if it and SPELL[it + 128]["usable"] == 1 and SPELL[it + 128]["field"] == 0 and kinds(SPELL[it + 128]) and (c < m * .4 or c == 0 or i in poisoned):
                    self.use(it, i)
                    self.field()
                    return True
        return False

    def dress(self):
        """더 나은 장비로 갈아입는다"""
        g = self.g
        party = g.party()
        for row, who in enumerate(party):
            if row != who:
                continue  # 빈 사람 뒤의 인물은 원본의 실수로 갈아입힐 수 없다
            gear, job = g.gear(who), g.op(who)[7]
            for k in range(45):
                it = g.ds[0xD5E + k * 2]
                if not it or (who, it, gear) in self.unfit:
                    continue
                t = item(it)
                if not 0 <= t["slot"] <= 3 or t["who"] < 0 or not fits(t, job):
                    continue
                part = t["slot"]
                if part == 3:
                    part = next((i for i in range(3, 8) if not gear[i]), min(range(3, 8), key=lambda i: worth(gear[i])))
                if worth(it) <= worth(gear[part]) + (0 if not gear[part] else 1):
                    continue
                self.menu(3)
                self.choose(row + 1)
                self.settle()
                if t["slot"] == 3 and gear[part]:  # 장신구는 먼저 벗어야 자리가 난다
                    self.click(g.wait[5], g.wait[6] + part * 20, 80, 20)
                    self.settle()
                    self.bag(g.slot(it))
                else:
                    self.bag(k)
                self.field()
                self.unfit.add((who, it, gear))
                self.say(f"    장비 {who}번 {part}: {gear[part]} -> {it} ({g.gear(who).hex()})")
                return True
        return False

    def tidy(self):
        """가방이 차기 전에 아무에게도 필요 없는 장비를 버린다"""
        g = self.g
        bag = [g.ds[0xD5E + k * 2] for k in range(45)]
        if bag.count(0) > 6:
            return False

        def spare(it):
            t = item(it)
            if not it or not 0 <= t["slot"] <= 7 or t["who"] < 0 or not t["sell"] or it in self.kept:
                return None
            gain = [worth(it) - min(worth(x) for x in (g.gear(i)[3:] if t["slot"] == 3 else g.gear(i)[t["slot"]:][:1])) for i in g.party() if fits(t, g.op(i)[7])]
            return max(gain, default=-999)
        out = [(v, k) for k, it in enumerate(bag) if (v := spare(it)) is not None]
        if not out:
            return False
        _, k = min(out)
        self.menu(5)
        self.settle()
        self.bag(k)
        self.choose(2)
        for _ in range(3):
            self.settle("esc")
            if g.kind != LIST:
                break
            self.choose(1)
        self.field()
        g.press(None, 1)
        if g.ds[0xD5E + k * 2] == bag[k]:
            self.kept.add(bag[k])
        return True

    # ── 전투 ──
    def damage(self, s, who, t):
        """예상 피해 (killai의 식에서 운을 뺀 것)"""
        g = self.g
        atk, mag = g.stat(who, 2)[1], g.stat(who, 7)[1]
        o = g.op(t)
        clear = 1 - o[3]
        magic = mag + mag // 6
        if s["kind"] == 0:
            d = atk - s["hp"] - g.stat(t, 3)[1]
        elif s["kind"] == 1:
            d = (magic - s["hp"] - g.stat(t, 7)[1]) * clear
        else:
            d = atk + max(0, (magic - g.stat(t, 7)[1]) * clear) - g.stat(t, 3)[1]
        if s["nature"] == 2 and o[6] == 1:
            return 0
        return max(0, d) * AFFINITY[s["nature"] * 11 + min(o[5], 10)] / 100

    def options(self, who):
        """쓸 수 있는 (기술, 고르는 법)"""
        g = self.g
        yield SPELL[g.op(who)[10] + 1], ("attack", 0)
        if g.op(who)[15] != 1:
            for slot, n in enumerate(g.spells(who)):
                if n and SPELL[n]["usable"] > 0 and SPELL[n]["now"] >= 0 and g.stat(who, 1)[1] >= SPELL[n]["cmp"] and g.stat(who, 0)[1] > SPELL[n]["chp"]:
                    yield SPELL[n], ("magic", slot)
        for k in range(45):
            it = g.ds[0xD5E + k * 2]
            if it and SPELL[it + 128]["usable"] > 0 and SPELL[it + 128]["now"] >= 0:
                yield SPELL[it + 128], ("item", k)

    def fight(self):
        """명령 하나를 고른다"""
        g = self.g
        who = g.wait[1]
        foes = [i for i in range(5, 11) if g.stat(i, 0)[1]]
        party = [i for i in g.party()]
        alive = [i for i in party if g.stat(i, 0)[1]]
        boss = g.u8(0x41E) == 1
        threat = sum(max(0, g.stat(f, 2)[1] - min(g.stat(a, 3)[1] for a in alive)) for f in foes)
        hard = boss or threat > sum(g.stat(a, 0)[1] for a in alive) * .25
        best, act = -1, None
        for s, how in self.options(who):
            cost = s["cmp"] * (.2 if hard else 1.2) + s["chp"] * .5
            if how[0] == "item" and ONCE[(s["n"] - 129) * 2] == 1:
                cost += 60 if hard else 150
            if s["what"] == 20 and s["eff"] > 0:
                fallen = [i for i in party if g.stat(i, 0)[1] == 0]
                if fallen and hard:
                    v, t = 3000 if boss else 400, fallen[0]
                else:
                    continue
            elif s["hp"] > 0:
                heal = s["hp"] + (g.stat(who, 7)[1] >> 3 if s["kind"] < 4 else 0)
                gain, t = 0, None
                for i in alive:
                    m, c = g.stat(i, 0)
                    if c < m * (.5 if hard else .35):
                        d = min(heal, m - c) * 3 + (300 if c < m * .3 else 0)
                        if s["all"]:
                            gain, t = gain + d, i
                        elif d > gain:
                            gain, t = d, i
                if not gain:
                    continue
                v = gain
            elif boss and s["what"] in (2, 17) and s["eff"] > 0 and s["hp"] == 0 or boss and s["what"] == 17 and s["eff"] > 0:
                # 오래 끄는 싸움이면 공격력부터 쌓는다. 같은 값이 남은 바퀴마다 돌아온다
                mine = {a: max((self.damage(o, a, max(foes, key=lambda f: g.stat(f, 0)[1])) for o, h in self.options(a) if h[0] != "magic" and o["hp"] <= 0 and o["what"] != 17), default=0) for a in alive}
                rounds = min(25, sum(g.stat(f, 0)[1] for f in foes) / max(1, sum(mine.values()) - 2500 * (g.stat(foes[0], 0)[0] == 20000)) if sum(mine.values()) > 2500 else 25)
                t = max(mine, key=mine.get)
                v = s["eff"] * rounds * .7 * (len(alive) if s["all"] else 1)
            elif s["hp"] < 0 or s["kind"] in (0, 2, 3):
                hits = {f: min(self.damage(s, who, f), g.stat(f, 0)[1]) for f in foes}
                kill = {f: h * 1.0 + (40 + g.stat(f, 2)[1] * .3 if h >= g.stat(f, 0)[1] else 0) for f, h in hits.items()}
                if s["all"]:
                    v, t = sum(kill.values()), foes[0]
                else:
                    t = max(foes, key=lambda f: (kill[f], -g.stat(f, 0)[1]))
                    v = kill[t]
            else:
                continue
            v -= cost
            if v > best or act is None:
                best, act = v, (s, how, t)
        s, how, t = act
        self.did = s["n"], how, t, round(best)
        if how[0] == "attack":
            self.click(0xCC, 0x11F, 80, 20)
        elif how[0] == "magic":
            self.click(0xCC, 0x133, 80, 20)
            if g.kind == SPELLS:
                self.click(g.wait[1] + how[1] // 10 * 96, g.wait[2] + how[1] % 10 * 20, 96, 20)
        else:
            self.click(0x180, 0x133, 80, 13)
            if g.kind == BAG_:
                self.bag(how[1])
        if g.kind != TARGET:
            return
        if (t >= 5) != (g.wait[1] >= 5):
            g.press("enter")
        for _ in range(12):
            if g.kind != TARGET or g.wait[1] == t:
                break
            g.press("down")
        if g.kind == TARGET:
            g.press("space")

    # ── 다니기 ──
    def here(self):
        return self.g.map, self.g.cell

    def live(self):
        """움직이는 인물이 막은 칸과, 주인공이 선 칸의 원래 값"""
        g = self.g
        if g.map == 1:
            return set(), g.u8(0x90A)
        m = self.atlas[g.map]
        if not m.npcs:
            return set(), g.u8(0x90A)
        w = g.peek(g.far(0x31FE + 7 * 4), m.w * m.h)
        me = g.cell
        return {(g.map, i) for i, v in enumerate(w) if v >= 18 and m.walls[i] < 18 and i != me}, g.u8(0x90A)

    def plan(self, goal):
        g = self.g
        boat = g.u16(0x90C) if g.u8(0x8BA) != 2 else None
        block, under = self.live()
        start = (*self.here(), g.map == 1 and g.u8(0x8BA) == 2)
        ways = []
        fixed = self.shun()
        if g.map != 1 and self.atlas[g.map].npcs:  # 늘 서 있기만 하는 인물은 벽과 같다
            self.guards |= {(g.map, g.u16(0x3226 + i * 2)) for i in range(12) if g.ds[0x32E3 + i] == 1} & block
        fixed |= self.guards
        for avoid in (block | fixed, fixed):
            seen, end = self.atlas.search(start, goal, under, avoid, boat)
            ways.append(route(seen, end) if end else None)
            if not block or not end and len(ways) == 2:
                break
        around, straight = ways[0], ways[-1]
        # 사람이 막았을 때 멀리 돌아가느니 비켜 주기를 기다린다. 오래 안 비키면 돌아간다
        if around and (self.stuck > 25 or len(around) < len(straight or around) + 12):
            return around, True
        return straight, False

    def go(self, goal, name=""):
        """goal(맵, 칸)인 곳으로 한 걸음. 갈 수 없으면 False"""
        g = self.g
        self.goal = goal
        if self.path and self.path_goal == name and self.path[0][1][:2] == self.here() and (self.path_age < 25 or g.map == 1 or not self.atlas[g.map].npcs):
            self.path_age += 1
        else:
            self.path, _ = self.plan(goal)
            self.path_goal, self.path_age = name, 0
            if not self.path:
                return False
        key, at = self.path[0]
        before = self.here()
        g.press(key)
        if g.kind in (WALK, WORLD) and self.here() == before:
            self.stuck += 1
            self.path = None
            if self.stuck > 2:
                g.press(None, self.rnd.randint(100, 900))
            if self.stuck > 400:
                raise Stop(f"막힘 {before} {key} {name}")
        else:
            self.stuck = 0
            self.path = self.path[1:]
        return True

    path, path_goal, path_age = None, "", 0

    # ── 목적지 ──
    def shun(self):
        """아직 지나갈 수 없어 되돌려지는 칸"""
        g = self.g
        p, out = g.progress, set()
        rows = {34: (26, 19), 101: (27, 19), 144: (28, 15)}
        for m, (until, b) in rows.items():
            if p < until:
                w = self.atlas[m].w
                out |= {(m, c) for c in range((b + 6) * w)}
        if p < 2:
            w, h = self.atlas[3].w, self.atlas[3].h
            out |= {(3, c) for c in range(46 * w, h * w)}
        return out - {self.here()}

    def story(self):
        """(이름, 갈 곳, 가서 할 일)"""
        g = self.g
        p = g.progress
        if p == 12:
            return "이야기 상대", ("talk", 74, 0)
        if p == 14:
            return "이야기 상대", ("talk", 76, 0)
        if p == 17:
            m, c = next((m, c) for m in range(2, 256) if L7[m * 70 + 28] and len(field.lump(field.DITO[0], L7[m * 70 + 28])) > 4
                        for c, ev in enumerate(self.atlas[m].events) if 35 <= ev < 40 and self.atlas[m].gkan[ev - 35] and device(self.atlas[m].gkan[ev - 35])[4] > 0 and g.u8(0x716 + self.atlas[m].gkan[ev - 35] - 1) == 2)
            return "장치", ("look", m, c)
        if p == 24:
            return "회상", ("use", 38, 0x1A5, 22)
        if p == 46:
            return "결말", ("enter", 176)
        if STEPS[p * 2]:
            return "이야기", ("enter", STEPS[p * 2])
        m, when, a, b, _ = struct.unpack_from("<2B3b", LB2, p * 10)
        return "사건", ("step", m, when, a, b)

    def near(self, npc):
        """맵의 인물 옆 칸인지"""
        g = self.g
        c, w = g.u16(0x3226 + npc * 2), g.width
        return {c - 1, c + 1, c - w, c + w}

    def pursue(self, what):
        """목적지로 한 걸음, 도착했으면 할 일을 한다. 길이 없으면 False"""
        g = self.g
        kind, m = what[:2]
        if kind == "enter":
            if g.map == m:
                return self.leave()
            return self.go(lambda mm, c: mm == m, str(what))
        if kind == "talk":
            if g.map != m:
                return self.go(lambda mm, c: mm == m, str(what))
            at = self.near(what[2])
            if g.cell in at:
                g.press("t")
                return True
            self.path = None
            return self.go(lambda mm, c: mm == m and c in at, str(what))
        if kind in ("look", "use"):
            if self.here() == (m, what[2]):
                if kind == "look":
                    g.press("d")
                else:
                    self.use(what[3])
                self.field()
                self.done.add(what)
                return True
            return self.go(lambda mm, c: (mm, c) == (m, what[2]), str(what))
        _, _, when, a, b = what
        w = self.atlas[m].w

        def on(mm, c):
            x, y = c % w - 7, c // w - 5
            return mm == m and {1: x == a and y == b, 2: x <= a, 3: x >= a, 4: y <= b, 5: y >= b}[when]
        if on(*self.here()):
            return self.leave()
        spot = (b + 5) * w + a + 7
        if when == 1 and self.atlas[m].walls[spot] >= 18:  # 벽 위의 칸. 그쪽으로 걸으면 벽에 막히기 전에 시작한다
            beside = {spot + w: "up", spot - w: "down", spot + 1: "left", spot - 1: "right"}
            if g.map == m and g.cell in beside:
                g.press(beside[g.cell])
                return True
            return self.go(lambda mm, c: mm == m and c in beside, str(what))
        if m == 28:  # 윗방에서 시작하면 원본은 전투 뒤 벽 속에 갇힌다. 아랫길로 간다
            return self.go(lambda mm, c: on(mm, c) and c // w > 30, str(what))
        return self.go(on, str(what))

    def warp(self, goal):
        """가 본 마을 가운데 목적지에 갈 수 있는 곳으로 날아간다"""
        g = self.g
        if not g.have(WARP) or g.map == 1:
            return False
        towns = [i for i in range(20) if g.u8(TOWNS + i)]
        boat = g.u16(0x90C) if g.u8(0x8BA) != 2 else 0x3060
        best = None
        for row, i in enumerate(towns):
            seen, end = self.atlas.search((1, g.u16(TOWN_AT + i * 2)), goal, None, self.shun() | self.guards, boat)
            if end and (best is None or len(route(seen, end)) < best[0]):
                best = len(route(seen, end)), row, i
        if not best:
            return False
        self.say(f"    순간이동 {g.map} -> 마을 {best[2]}")
        self.use(WARP)
        self.choose(best[1] + 1)
        self.field()
        return True

    def leave(self):
        m = self.g.map
        return self.go(lambda mm, c: mm != m, f"나가기 {m}")

    def unlock(self, goal=None):
        """갈 수 있는 문 여는 장치 가운데 하나로"""
        g = self.g

        def lever(m, c):
            if m == 1:
                return False
            ev = self.atlas[m].events[c]
            k = self.atlas[m].gkan[ev - 35] if 35 <= ev < 40 else 0
            return bool(k) and self.gk(k) == 2
        if lever(*self.here()):
            self.say(f"    장치 {self.here()}")
            g.press("d")
            self.field()
            return True
        if self.path and self.path_goal == "문 여는 장치":
            return self.go(self.lever, "문 여는 장치")
        # 갈 수 있는 장치 가운데 목적지 맵에 가장 가까운 것
        block, under = self.live()
        boat = g.u16(0x90C) if g.u8(0x8BA) != 2 else None
        seen, _ = self.atlas.search((*self.here(), g.map == 1 and boat is None), None, under, self.shun() | self.guards, boat)
        far = self.distance(goal)
        found = [(far.get(m, 99), i, m, c) for i, (m, c, _) in enumerate(seen) if lever(m, c)]
        if not found:
            return False
        to = min(found)[2:]
        self.lever = lambda m, c: (m, c) == to
        return self.go(self.lever, "문 여는 장치")

    lever = did = None

    def distance(self, goal):
        """출구만 보고 센, 목적지 맵까지의 맵 수"""
        back = {}
        for m in range(1, 256):
            if m == 1 or L7[m * 70 + 28] and len(field.lump(field.DITO[0], L7[m * 70 + 28])) > 4:
                for e in (self.atlas.sheep[0] if m == 1 else self.atlas[m].exits):
                    back.setdefault(e, set()).add(m)
        far, q = {goal: 0}, deque([goal])
        while q:
            m = q.popleft()
            for k in back.get(m, ()):
                if k not in far:
                    far[k] = far[m] + 1
                    q.append(k)
        return far

    def gk(self, k):
        return self.g.u8(0x716 + k - 1)

    def chest(self):
        """지금 맵의 갈 수 있는 상자"""
        g = self.g
        if g.map == 1:
            return False
        m = self.atlas[g.map]

        def full(mm, c):
            ev = m.events[c] if mm == g.map else 0
            if not 25 <= ev < 31 or (mm, c) in self.empty:
                return False
            return m.ba[ev - 25] and g.u16(0x512 + m.bano[ev - 25] * 2) != 0
        if full(*self.here()):
            at = self.here()
            before = bytes(g.ds[0xD5E:0xDB8]), g.money
            g.press("d")
            for _ in range(8):
                self.settle()
                if g.kind != LIST:
                    break
                self.choose(1)
            self.field()
            self.empty.add(at)
            got = [g.ds[0xD5E + i] for i in range(0, 90, 2) if g.ds[0xD5E + i:0xD60 + i] != before[0][i:i + 2]]
            self.say(f"    상자 {at}: 물건 {got} 돈 {before[1]} -> {g.money}")
            return True
        if not any(full(g.map, c) for c in m.chests):
            return False
        block, under = self.live()
        seen, end = self.atlas.search(self.here(), full, under, block | self.shun(), only=g.map)
        if not end:
            return False
        self.path, self.path_goal, self.path_age = route(seen, end), "상자", 0
        return self.go(full, "상자")

    def rest(self):
        """가까운 여관으로"""
        g = self.g
        if g.map in INNS:
            return self.pursue(("talk", g.map, INNS[g.map]))
        return self.go(lambda m, c: m in INNS, "여관")

    # ── 장보기 ──
    def wants(self, goods, money):
        """살 것 (값어치, 품목, 개수)"""
        g = self.g
        out = []
        for entry in goods:
            _, _, it, price, _, _ = entry
            t = item(it)
            if price / (1, .8, .6)[entry[4]] > money or price <= 0:  # 담을 때는 깎지 않은 값이 있어야 한다
                continue
            if 0 <= t["slot"] <= 7 and t["who"] >= 0:
                for row, who in enumerate(g.party()):
                    if row != who or not fits(t, g.op(who)[7]):
                        continue
                    gear = g.gear(who)
                    part = t["slot"]
                    if part == 3:
                        part = next((i for i in range(3, 8) if not gear[i]), min(range(3, 8), key=lambda i: worth(gear[i])))
                    gain = worth(it) - worth(gear[part])
                    if gain > max(2, worth(gear[part]) * .08) and not g.have(it):
                        out.append((gain / (price + 50), entry, 1))
            elif it == CAMP and g.have(it) < 9:
                out.append((1, entry, 1))
            elif it == WARP and g.have(it) < 4:
                out.append((2, entry, 1))
            elif t["slot"] not in range(8) and SPELL[it + 128]["usable"] == 1 and SPELL[it + 128]["field"] == 0:
                s = SPELL[it + 128]
                if s["what"] == 20 and s["eff"] > 0 and g.have(it) < 3 and price < money * .3:
                    out.append((.5, entry, 1))
                elif s["hp"] > 100 and price < money * .08 and g.have(it) < 12:
                    out.append((.3 + s["hp"] / price / 1000, entry, 1))
        return sorted(out, key=lambda o: -o[0])

    def shopping(self):
        g = self.g
        if g.map in SHOPS and self.shopped.get(g.map, -1) < g.money:
            w = self.wants(SHOPS[g.map], g.money - 30)
            if w:
                who, *_ = w[0][1]
                at = self.near(who)
                if g.cell not in at:
                    self.path = None
                    m = g.map
                    if self.go(lambda mm, c: mm == m and c in at, f"상점 {m}"):
                        return True
                    self.say(f"    상점 {m}: 주인 {who}에게 갈 수 없음")
                    self.shopped[m] = 10 ** 9
                    return False
                return self.buy(w[0][1][0])
            self.shopped[g.map] = g.money * 1.5 + 300
        state = g.money // 40, bytes(g.ds[0xD06:0xDB8])
        if state == self.poor:  # 지난번과 달라진 것이 없다
            return False
        good = {m for m, goods in SHOPS.items() if m != g.map and self.shopped.get(m, -1) < g.money and self.wants(goods, g.money - 30)}
        if not good:
            self.poor = state
            return False
        want = lambda m, c: m in good
        if self.path_goal != "장보기" or not self.path:
            self.path, _ = self.plan(want)
            self.path_goal, self.path_age = "장보기", 0
        if self.path and len(self.path) < 40 + g.op(0)[4] * 12 and self.go(want, "장보기"):
            return True
        self.path = None
        self.poor = state
        for m in good:
            self.shopped[m] = g.money + 500
        return False

    def buy(self, who):
        """상점 주인 하나와 거래한다"""
        g = self.g
        before, m = g.money, g.map
        g.press("t")
        self.settle()
        if g.kind != LIST:
            self.shopped[m] = g.money + 100
            return True
        self.choose(1)
        left, got, cut, kinds = g.money - 30, [], 0, 0
        while len(got) < 6:
            # 이미 고른 것은 뺀다
            w = [o for o in self.wants([e for e in SHOPS[m] if e[0] == who], left) if o[1][2] not in got or o[1][2] in (CAMP, WARP)]
            if not w:
                break
            _, (_, row, it, price, cut, kinds), n = w[0]
            # 계산대에 가기 전에는 깎지 않은 값을 낼 수 있어야 한다
            full = price / (1, .8, .6)[cut]
            if full > g.money - self.cart(got, m, who):
                break
            self.choose(row)
            self.choose(1)
            got.append(it)
            left -= price
        if not got:
            self.shopped[m] = g.money + 200
            return self.field() or True
        self.choose(next(e[5] for e in SHOPS[m] if e[0] == who) + 1)
        for r in [3] * cut + [1]:
            self.settle()
            if g.kind != LIST:  # 대사를 넘기던 키로 이미 셈을 마쳤다
                break
            self.choose(r)
        self.field()
        self.say(f"    샀음 맵 {m}: {got} 돈 {before} -> {g.money}")
        if g.money == before:
            self.shopped[m] = g.money + 300
        return True

    @staticmethod
    def cart(got, m, who):
        return sum(e[3] / (1, .8, .6)[e[4]] for it in got for e in SHOPS[m] if e[0] == who and e[2] == it)

    # ── 레벨 올리기 ──
    def grind(self):
        """적이 나오는 곳을 돌아다닌다"""
        g = self.g
        x, y = g.cell % g.width, g.cell // g.width
        if self.where == "wild" and self.anchor and self.anchor[0] == g.map and abs(x - self.anchor[1]) + abs(y - self.anchor[2]) > 7:
            ax, ay = self.anchor[1:]
            self.path = None
            if self.go(lambda m, c: m == g.map and abs(c % g.width - ax) + abs(c // g.width - ay) < 3, "제자리"):
                return True
        if self.where == "wild":
            if not self.anchor or self.anchor[0] != g.map:
                self.anchor = g.map, x, y
            key, to = self.rnd.choice([(k, t) for k, t in self.atlas[g.map].moves(g.cell, g.u8(0x90A)) if t[0] == g.map] or [("left", None)])
            self.path = None
            for _ in range(self.rnd.randint(1, 5)):
                if g.kind in (WALK, WORLD):
                    g.press(key)
            return True
        return self.go(lambda m, c: m == 1 or self.atlas[m].rate > 0, "레벨 올리기")

    # ── 전체 ──
    def turn(self):
        g = self.g
        if g.kind in (NONE, TEXT, AUTO):
            return self.settle()
        if g.kind == LIST:
            if g.wait[4] == 0:
                raise Stop("전멸")
            if g.wait[3] == 3 and g.wait[4] == 80 and g.u8(0xE4A) == 1:
                self.battle += self.tries == 0
                danger, hp = self.threat()
                if g.u8(0x41E) != 1 and danger > hp * .8 and self.tries < 8:
                    self.tries += 1
                    return self.choose(3)
                self.tries = 0
            return self.choose(1)
        if g.kind == COMMAND:
            return self.fight()
        if g.kind not in (WALK, WORLD):
            return g.press("esc")
        if self.atlas is None or not self.atlas.fresh(g):
            self.atlas, self.path = Atlas(g), None
            self.done = set()
        self.where = "town" if self.atlas[g.map].rate == 0 and g.map != 1 else "wild"
        if all(g.stat(i, 0)[1] == 0 for i in g.party()):
            raise Stop("전멸")
        if self.dress() or self.tidy() or self.chest():
            return
        low, dead = self.health()
        if low < .55 or dead or self.mana() < .15:
            self.resting = True
        if self.resting:
            if low > .85 and not dead and self.mana() > .5:
                self.resting = False
            elif self.care():
                return
            elif (low < .55 or dead) and self.rest():
                return
        if self.shopping():
            return
        if g.op(0)[4] + 1 < self.level and self.grind():
            return
        name, what = self.story()
        if what in self.done:
            self.done.discard(what)
            return self.leave()
        state = what, self.atlas.gkans, g.map == 1
        if self.closed != state:
            if self.pursue(what):
                return
            self.wish = self.goal
            self.closed = state  # 문을 열거나 하기 전에는 다시 찾지 않는다
        if self.unlock(what[1]):
            return
        if self.warp(self.wish):
            self.closed = None
            return
        block, under = self.live()
        boat = g.u16(0x90C) if g.u8(0x8BA) != 2 else None
        seen, _ = self.atlas.search((*self.here(), g.map == 1 and boat is None), None, under, self.shun(), boat)
        self.say(f"    갈 수 있는 맵 {sorted({s[0] for s in seen})} 배 {boat} 문 {[(i, m) for i, m in enumerate(self.atlas.sheep[0])]}")
        raise Stop(f"{name}(으)로 가는 길이 없음: {what}, 지금 {self.here()}")

    def threat(self):
        """이길 때까지 받을 피해와 남은 체력"""
        g = self.g
        foes = [i for i in range(5, 11) if g.stat(i, 0)[1]]
        alive = [i for i in g.party() if g.stat(i, 0)[1]]

        def hit(f):
            d = sum(g.stat(a, 3)[1] for a in alive) / len(alive), sum(g.stat(a, 7)[1] for a in alive) / len(alive)
            mag = g.stat(f, 7)[1]
            return max(5, g.stat(f, 2)[1] - d[0], (mag * 1.17 - d[1]) * .7 if g.stat(f, 1)[1] else 0)
        mine = {f: sum(max([self.damage(s, a, f) for s, how in self.options(a) if how[0] != "item" and s["hp"] <= 0 and g.stat(a, 1)[0] >= s["cmp"] * 3] or [0]) for a in alive) for f in foes}
        total, left = 0, sorted(foes, key=lambda f: -hit(f))
        while left:
            f = left[0]
            total += g.stat(f, 0)[1] / max(1, mine[f]) * sum(hit(k) for k in left)
            left = left[1:]
        hp = sum(g.stat(a, 0)[1] for a in alive)
        if self.verbose:
            self.say(f"      전투 {[(g.stat(f, 0)[1], g.stat(f, 2)[1], g.stat(f, 3)[1], g.stat(f, 7)[1]) for f in foes]} 예상 피해 {total:.0f}/{hp} {self.summary()} 공격 {g.stat(0, 2)[1]} 방어 {g.stat(0, 3)[1]}")
        return total, hp

    anchor = poor = closed = goal = wish = None
    tries, verbose = 0, False
    resting = False
    level = 0
    done = set()

    def summary(self):
        g = self.g
        return " ".join(f"{i}:L{g.op(i)[4] + 1} {g.stat(i, 0)[1]}/{g.stat(i, 0)[0]}" for i in g.party())


def chapter(a, start, level, seed, stop):
    """한 단계를 논다. 처음은 새 게임, 다음부터는 앞 단계의 끝에서 한 저장. (다음 단계, 까닭, 레벨)"""
    if start is None:
        save, keys = ROOT / "private/ELCID/LBR3", " ".join(k for k in field.BOOT.split() if int(k.split(":")[0]) < 26000) + " 41000:down 41500:space"
    else:
        save, keys = OUT / f"{start:03}.lbr3", field.BOOT
    tag = ("new" if start is None else f"{start:03}") + f"_{seed}"
    lines = []
    log, out = open(OUT / f"{tag}.err", "w"), OUT / f"{tag}.out"
    g = Game(save, keys, log, extra=["--save-out", out, "--record", OUT / f"{tag}.keys"])
    me = Player(g, seed, say=lines.append)
    me.level, me.verbose = level, a.battles
    began, step, spot, why, spots = time.time(), None, None, None, {}
    try:
        while True:
            if g.kind in (WALK, WORLD):
                if step is None:
                    step, first = (g.progress, g.op(0)[4]) if start is not None else (0, 0)
                    if level:
                        me.level = level = level + g.op(0)[4] + 1
                    for _ in range(seed):  # 시도마다 다른 시각에 움직여 난수가 달라지게
                        g.press(None, 137)
                    me.say(f"[{step}] 맵 {g.map} 돈 {g.money} {me.summary()}" + (f" 목표 L{level}" if level else ""))
                if g.progress != step or (level and g.op(0)[4] >= first + 2 and me.health()[0] > .6 and g.map != 1):
                    me.save()  # 이야기가 나아갔거나 레벨이 둘 올랐으면 저장한다
                    break
                if a.verbose and g.map != spot:
                    spot = g.map
                    me.say(f"  맵 {spot} {me.here()} {me.summary()} {me.path_goal}")
                spots[me.here()] = spots.get(me.here(), 0) + 1
                if g.map != 1 and me.path_goal and not level and spots[me.here()] > 60 and me.stuck == 0:
                    raise Stop("맴돔")
                if a.trace is not None and g.progress >= a.trace:
                    me.say(f"    {me.here()} {me.path_goal} {me.path[:3] if me.path else None}")
            me.turn()
            if stop.exists():
                raise Stop("다른 시도가 먼저 끝남")
            if time.time() - began > a.time:
                raise Stop("제한 시간")
    except Stop as e:
        why = str(e)
        if "게임이 끝남" in why:  # 보스에게 지면 원본처럼 끝에서 멈추고, 결말까지 보면 정상으로 끝난다
            alive = any(g.stat(i, 0)[1] for i in g.party())
            why = "결말" if alive and g.map == 176 and "코드 0)" in why else "전멸"
        me.say(f"멈춤: {e}\n  {g.us / 6e7:.1f}분, 전투 {me.battle}, 맵 {g.map} 칸 {g.cell} 단계 {g.progress} 기다림 {g.wait} 돈 {g.money} {me.summary()} {me.path_goal}")
    except (OSError, struct.error) as e:
        why = f"게임이 멈춤 {e}"
    at = g.progress
    g.quit()
    if why == "결말":
        stop.touch()
    if why is None:
        me.say(f"    → [{at}] {g.us / 6e7:.0f}분 전투 {me.battle} ({time.time() - began:.0f}초)")
        stop.touch()
    return at, why, tag, lines


def play(a):
    """work/play/NNN.lbr3는 NNN째 구간을 시작하는 저장, NNN.keys는 그 구간에서 누른 키"""
    OUT.mkdir(parents=True, exist_ok=True)
    chain = json.loads(CHAIN.read_text()) if CHAIN.exists() else []
    at = len(chain) if a.start is None else a.start
    del chain[at:]
    end, fails = time.time() + a.total, 0
    while time.time() < end and (a.to is None or not chain or chain[-1]["progress"] < a.to):
        stop = OUT / "stop"
        stop.unlink(missing_ok=True)
        with ProcessPoolExecutor(a.jobs) as ex:  # 난수가 다른 시도를 동시에 하고 먼저 끝난 것을 쓴다. 모두 지면 레벨부터 올린다
            runs = [ex.submit(chapter, a, at or None, (0, 2 + k % 3)[fails % 2], a.seed + fails * a.jobs + k, stop) for k in range(a.jobs if at else 1)]
        runs = [r.result() for r in runs]
        won = next((r for r in runs if r[1] in (None, "결말")), None)
        for r in runs:
            (OUT / f"{r[2]}.log").write_text("\n".join(r[3]), encoding="utf-8")
        if won:
            to, _, tag, lines = won
            print("\n".join([f"# {at:03}", *lines]), flush=True)
            shutil.copy(OUT / f"{tag}.keys", OUT / f"{at:03}.keys")
            if won[1]:
                chain.append(dict(progress=to, end=True))
                CHAIN.write_text(json.dumps(chain))
                print(f"결말까지 {len(chain)}구간")
                return 0
            at += 1
            shutil.copy(OUT / f"{tag}.out", OUT / f"{at:03}.lbr3")
            chain.append(dict(progress=to))
            CHAIN.write_text(json.dumps(chain))
            fails = 0
            for f in OUT.glob("*_*.*"):
                f.unlink()
        else:
            for r in runs:
                print(f"# {at:03} {r[2]}: {r[3][-1]}" if a.why or r is runs[0] else f"  {r[1]}", flush=True)
            fails += 1 if any(r[1] == "전멸" for r in runs) else 2
            if fails > a.tries:
                return 1



# ── 원본과 비교 ──
def replay(k, mode, last):
    """k째 구간의 키를 다시 누른다. (화면들, 끝의 메모리, 저장, 걸린 시간, 오류)"""
    name = OUT / f"check_{k:03}_{mode}"
    save = OUT / f"{k:03}.lbr3" if k else ROOT / "private/ELCID/LBR3"
    # 저장을 확인한 키 뒤로도 조금 더 돌린다. 결말의 마지막 키는 이식판만 받으므로(원본은 영원히 멈춘다) 그 앞까지 견준다
    limit = int((OUT / f"{k:03}.keys").read_text().split()[-2]) // 1000 + (-10 if last else 2500)
    cmd = [EXE, "--mode", mode, "--lbr3", save, "--replay", OUT / f"{k:03}.keys", "--limit", limit, "--frames", f"{name}.frames", "--no-pixels", "--dump", f"{name}.dump", "--save-out", f"{name}.lbr3"]
    if mode == "original":
        cmd += ["--native", "sai"]  # 혼란에 걸린 채 일곱 이상 살아 있으면 원본은 스택을 넘겨 쓰고 멈춘다
    t = time.time()
    p = subprocess.run([str(c) for c in cmd], cwd=ROOT, capture_output=True, encoding="utf-8", errors="replace")
    out = []
    for ext in ("frames", "dump", "lbr3"):
        f = Path(f"{name}.{ext}")
        out.append(f.read_bytes() if f.exists() else b"")
        f.unlink(missing_ok=True)
    return out, time.time() - t, p.returncode, (p.stdout + p.stderr)[-300:]


def mask(d):  # 스택과, 팔레트 BIOS를 부를 때 쓰는 _col은 원본 코드만 쓴다
    return d[:0x4CE4E] + d[0x4CE56:0xD0000] + d[0xE0000:]


def compare(k, last):
    (a, ta, ca, ea), (b, tb, cb, eb) = replay(k, "run", last), replay(k, "original", last)
    fa, fb = ([struct.unpack_from("<4I", x, i) for i in range(0, len(x) - 15, 16)] for x in (a[0], b[0]))
    if last:  # 멈춰 있는 마지막 화면의 길이와 끝난 시각(덤프의 마지막 8바이트)은 뜻이 없다
        fa, fb = (x[:-1] + [(x[-1][0], 0, x[-1][2])] for x in (fa, fb))
        a[1], b[1] = a[1][:-8], b[1][:-8]
    fa, fb = ([f[:3] for f in x if f[0] >= 41000] for x in (fa, fb))  # 그 전은 시작할 때의 속도 재기가 달라 시각이 어긋난다
    n = next((i for i, (x, y) in enumerate(zip(fa, fb)) if x != y), min(len(fa), len(fb)))
    same = {"화면": fa == fb and len(fa) > 5, "메모리": mask(a[1]) == mask(b[1]) and len(a[1]) > 0, "저장": a[2] == b[2]}
    if not last:
        same["기록"] = a[2] == (OUT / f"{k + 1:03}.lbr3").read_bytes()  # 봇이 놀 때와 다시 돌릴 때
    note = "" if all(same.values()) else f" 처음 다른 화면 {n}/{len(fa)}/{len(fb)} {fa[n:n + 1]} {fb[n:n + 1]} {ca} {ea if ca else ''} {cb} {eb if cb else ''}"
    return k, all(same.values()), f"구간 {k:03}: " + ("같음" if all(same.values()) else "다름 " + str([x for x, v in same.items() if not v])) + f" 화면 {len(fa)}장 (이식판 {ta:.0f}초, 원본 {tb:.0f}초)" + note


def check(a):
    chain = json.loads(CHAIN.read_text())
    ks = [k for k in range(len(chain)) if (a.start or 0) <= k and (a.to is None or k < a.to)]
    # 긴 것부터 시작해야 빨리 끝난다
    ks.sort(key=lambda k: -int((OUT / f"{k:03}.keys").read_text().split()[-2]))
    began, bad = time.time(), 0
    with ThreadPoolExecutor(a.jobs) as ex:
        for r in as_completed([ex.submit(compare, k, k == len(chain) - 1) for k in ks]):
            _, ok, line = r.result()
            bad += not ok
            if not ok or a.verbose:
                print(line, flush=True)
    end = "결말까지" if chain[-1].get("end") and len(chain) - 1 in ks else "결말 전"
    print(f"{len(ks)}구간({end}) 가운데 {len(ks) - bad}구간 같음, {time.time() - began:.0f}초")
    return bad != 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--from", dest="start", type=int)
    ap.add_argument("--to", type=int)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--time", type=float, default=100)
    ap.add_argument("--total", type=float, default=600)
    ap.add_argument("--trace", type=int)
    ap.add_argument("--battles", action="store_true")
    ap.add_argument("--why", action="store_true", help="실패한 시도를 모두 보인다")
    ap.add_argument("--tries", type=int, default=6)
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("-v", dest="verbose", action="store_true")
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    return check(a) if a.check else play(a)


if __name__ == "__main__":
    sys.exit(main())
