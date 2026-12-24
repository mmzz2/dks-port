"""기준 녹화용 키 입력. 값은 (실행 시간, AUTOTYPE 인자). 쉼표는 한 박자 쉼이다.

커서가 목록 바로 위에서 시작하므로 첫 항목은 "down space"로 고른다.
slot1, slot2는 원본 LBR3에 들어 있던 세이브(진행도 3, 26)를 쓴다.
"""
START = "-w 7 -p 0.5 space , , " + "down space , " * 3 + "space , , , , , "  # 타이틀, 암호 3회, 기사 화면
LOAD = START + "down down space , , , , , "
WALK = " ".join(["down " * 7 + "left " * 6 + "up " * 6 + "right " * 6] * 2)

SCENARIOS = {
    "intro": (60, START + "down space"),
    "opening": (520, START + "down space " + ", , , , , space " * 180),  # 오프닝 전체. 3초마다 스페이스
    "slot1": (58, LOAD + "space , , , , down space , , , , " + WALK),       # 던전 -> 전투
    "slot2": (58, LOAD + "down space , , , , down space , , , , " + "up " * 30),  # 필드 이동, 맵 전환
}
