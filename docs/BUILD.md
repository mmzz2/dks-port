# 빌드와 검사

명령은 저장소 루트에서 실행한다. 지금은 Windows PC판만 있다.

## 빌드

필요한 것: Visual Studio 2022(C++ 데스크톱 개발), Python 3.10 이상, 인터넷(처음 한 번 SDL3와 ymfm을 받는다).

```
python tools/build.py
```

결과는 `work/build/`에 생긴다.

| 파일 | 내용 |
|---|---|
| `dks.exe`, `SDL3.dll` | 게임 |
| `dks_dev.exe` | 창 없는 개발용. 가상 시간으로 대본을 돌리고, 원본 코드를 해석해 비교한다 |

## 실행

```
work/build/dks.exe --data private/ELCID
```

- 원본 게임 폴더가 필요하다. `--data`를 빼면 실행 파일 옆의 `ELCID/`, 현재 폴더의 `ELCID/`, `private/ELCID/`를 차례로 찾는다.
- 세이브는 원본 폴더가 아니라 `%APPDATA%/dks-port/`에 쓴다. `--save`로 바꿀 수 있다. 처음에는 원본 폴더의 `LBR3`에 든 세이브가 보인다.
- 키: 방향키, Space(확인), Esc(취소), F11(전체 화면). 마우스는 왼쪽이 확인, 오른쪽이 취소다.
- 오프닝까지 옮겨졌다. 그 뒤 필드로 넘어가거나 세이브를 이어 하면 안내를 띄우고 끝난다.

## 검사

원본 자료가 필요해 로컬에서만 돌린다. 모두 실패하면 0이 아닌 종료 코드를 낸다.

| 명령 | 확인하는 것 | 시간 |
|---|---|---|
| `python tools/verify.py` | 옮긴 함수를 원본 기계어와 같은 상태에서 실행해 메모리, 화면, 팔레트, 지연, 소리 호출, 반환값을 비교 | 25초 |
| `python tools/ref/compare.py opening --until 314` | 멈춘 화면이 DOSBox-X 녹화와 모든 픽셀이 같은지 | 20초 |
| `python tools/re/music.py` | 25곡에서 OPL2에 쓰는 값과 시점이 원본 드라이버와 같은지 | 5초 |
| `python tools/assets/check.py` | 데이터 파일이 [FORMATS.md](FORMATS.md)와 맞는지 | 몇 초 |
| `python tools/re/manifest.py` | 원본 폴더가 바뀌지 않았는지 | 몇 초 |

`compare.py`는 먼저 `python tools/ref/dosbox.py --scenario opening`으로 녹화해야 한다(약 9분, 250MB).

새 함수를 옮길 때:

1. [game.h](../src/game/game.h)에 원본 이름으로 선언하고 `python tools/re/hooks.py`로 비교용 연결 코드를 다시 만든다.
2. 아직 옮기지 않은 함수는 `unported("이름", 세그먼트, 오프셋, {인자})`로 부른다. 개발용 실행 파일에서는 원본 코드가 대신 돌고, `dks.exe`에서는 안내를 띄우고 끝난다.
3. `verify.py`를 돌린다. "불리지 않음"에 나온 함수는 비교되지 않은 것이므로 그 함수를 지나는 입력 대본을 추가한다.

`verify.py`는 양쪽이 같은 호환 계층을 쓰므로 호환 계층의 오류는 찾지 못한다. 그 부분은 `compare.py`와 `music.py`가 맡는다.

## 외부 라이브러리

버전과 해시는 [deps.cmake](../cmake/deps.cmake)에 고정돼 있다. 배포본에는 두 라이브러리의 라이선스 전문을 함께 넣는다.

| 이름 | 용도 | 라이선스 |
|---|---|---|
| SDL 3.4.22 | 창, 입력, 소리 출력 | zlib |
| ymfm (7c14828) | OPL2 음원 | BSD-3-Clause |
