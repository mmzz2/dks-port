# 빌드와 검사

명령은 저장소 루트에서 실행한다.

## PC판 (Windows)

필요한 것: Visual Studio 2022(C++ 데스크톱 개발), Python 3.10 이상, 인터넷(처음 한 번 SDL3와 ymfm을 받는다).

```
python tools/build.py
```

결과는 `work/build/`에 생긴다.

| 파일 | 내용 |
|---|---|
| `dks.exe`, `SDL3.dll` | 게임 |
| `dks_dev.exe` | 창 없는 개발용. 가상 시간으로 대본을 돌리고, 원본 코드를 해석해 비교한다 |

실행:

```
work/build/dks.exe --data private/ELCID
```

- 원본 게임 폴더가 필요하다. `--data`를 빼면 실행 파일 옆의 `ELCID/`, 현재 폴더의 `ELCID/`, `private/ELCID/`를 차례로 찾는다.
- 세이브는 원본 폴더가 아니라 `%APPDATA%/dks-port/`에 쓴다. `--save`로 바꿀 수 있다. 처음에는 원본 폴더의 `LBR3`에 든 세이브가 보인다.
- 키: 방향키, Space(확인), Esc(취소), F11(전체 화면). 마우스는 왼쪽이 확인, 오른쪽이 취소다.
- 필드에서는 T가 말 걸기, D가 살펴보기다. Space로 여는 메뉴에도 같은 항목이 있다.
- 전투의 명령은 방향키로 옮겨 Space로 고른다. Esc는 방어다. 대상을 고를 때 Enter로 적과 아군을 바꾸고, 자동 전투는 아무 키나 누르면 멈춘다.

게임패드(PC와 안드로이드, 연결하면 바로 쓴다):

| 단추 | 하는 일 |
|---|---|
| 방향 단추, 왼쪽 스틱 | 이동, 고르기. 누르고 있으면 되풀이 |
| 아래쪽 단추(Xbox A), Start | 확인, 메뉴 열기 |
| 오른쪽 단추(Xbox B), Back | 취소 |
| 왼쪽 단추(Xbox X) | 말 걸기 |
| 위쪽 단추(Xbox Y) | 살펴보기 |
| 어깨 단추(L1, R1) | 전투에서 대상을 고를 때 적과 아군 바꾸기 |

이름이 아니라 위치로 정해서, 닌텐도식 배치에서는 아래쪽에 있는 B가 확인이다.

## 안드로이드판

필요한 것: Android SDK 플랫폼 36, NDK 28.2.13676358, SDK용 CMake 3.31.6, JDK 17 이상. `ANDROID_HOME`에 SDK 경로를 지정한다. Gradle과 SDL은 처음 한 번 자동으로 받는다.

```
python tools/android.py                      개인판과 공개판
python tools/android.py personal --install   개인판을 만들어 연결된 기기에 설치
```

| 판 | 앱 ID | 원본 데이터 |
|---|---|---|
| 개인판 `personal` | `dev.dksport.elcid` | `private/ELCID/`를 APK에 넣는다. **배포하지 않는다** |
| 공개판 `pub` | `dev.dksport.elcid.pub` | 넣지 않는다. 처음 켤 때 원본 폴더를 고르면 앱 안으로 복사한다 |

- APK는 `work/android/app/outputs/apk/`에 생긴다. 아직 디버그 서명뿐이다. 안드로이드 7.0 이상, 64비트 기기에서 돈다.
- 화면을 누르면 마우스 왼쪽 단추(선택·확인), 뒤로 단추는 취소다. 키보드와 게임패드도 된다. 화면에 그리는 가상 방향패드는 6단계에서 넣으므로, 지금 걸어 다니려면 게임패드나 키보드가 필요하다.
- 세이브는 앱 안에만 있어서 앱을 지우면 함께 지워진다.
- 앱이 뒤로 가거나 화면이 꺼지면 게임과 소리가 멈추고, 돌아오면 그 자리에서 이어진다.

## 검사

원본 자료가 필요해 로컬에서만 돌린다. 모두 실패하면 0이 아닌 종료 코드를 낸다.

| 명령 | 확인하는 것 | 시간 |
|---|---|---|
| `python tools/verify.py` | 옮긴 함수를 원본 기계어와 같은 상태에서 실행해 메모리, 화면, 팔레트, 지연, 소리 호출, 반환값을 비교 (오프닝, 이어 하기) | 25초 |
| `python tools/verify_field.py` | 같은 비교를 필드, 메뉴, 상점, 물건, 배, 이야기에서. 저장하고 불러오기와, 원본에서 벽 속에 갇히던 네 곳도 확인. `--full`은 216가지 전부(2분 남짓), `--release`는 배포판 조건으로 끝까지 도는지(30초) | 1분 |
| `python tools/verify_battle.py` | 전투 한 판을 원본 코드와 이식판에서 따로 끝까지 돌려 모든 화면과 시각, 마지막 메모리를 비교. `--full`은 384가지 전부(5~7분), `--deep`은 함수마다 비교 | 1분 |
| `python tools/play.py --from 0` | 새 게임부터 결말까지 키 입력만으로 자동 플레이. 구간마다 세이브와 키 기록을 `work/play/`에 남긴다 | 3~4분 |
| `python tools/play.py --check -v` | 그 기록을 원본 코드와 이식판에서 다시 돌려 모든 화면과 시각, 마지막 메모리, 저장 파일을 비교 | 약 13분(`--jobs 9`) |
| `python tools/ref/compare.py opening`, `... slot2` | 멈춘 화면이 DOSBox-X 녹화와 모든 픽셀이 같은지 | 30초, 10초 |
| `python tools/re/music.py` | 25곡에서 OPL2에 쓰는 값과 시점이 원본 드라이버와 같은지 | 5초 |
| `python tools/android_check.py -s <기기>` | 안드로이드(arm64, x86_64)에서 오프닝 전체와 필드와 전투 상황 16가지의 화면, 음악이 PC와 바이트 단위로 같은지 | 45초 |
| `python tools/assets/check.py` | 데이터 파일이 [FORMATS.md](FORMATS.md)와 맞는지 | 몇 초 |
| `python tools/re/manifest.py` | 원본 폴더가 바뀌지 않았는지 | 몇 초 |

`compare.py`는 먼저 `python tools/ref/dosbox.py --scenario opening`(약 9분, 250MB)과 `--scenario slot2`(1분)로 녹화해야 한다.

새 함수를 옮길 때:

1. [game.h](../src/game/game.h)에 원본 이름으로 선언하고 `python tools/re/hooks.py`로 비교용 연결 코드를 다시 만든다. 이야기 함수라면 `python tools/re/stories.py`로 함수 표도 다시 만든다.
2. 아직 옮기지 않은 함수는 `unported("이름", 세그먼트, 오프셋, {인자})`로 부른다. 개발용 실행 파일에서는 원본 코드가 대신 돌고, `dks.exe`에서는 안내를 띄우고 끝난다.
3. `verify.py`, `verify_field.py`, `verify_battle.py`를 돌린다. "불리지 않음"에 나온 함수는 비교되지 않은 것이므로 그 함수를 지나는 입력 대본을 추가한다.

이 검사들은 양쪽이 같은 호환 계층을 쓰므로 호환 계층의 오류는 찾지 못한다. 그 부분은 `compare.py`와 `music.py`가 맡는다.

## 외부 라이브러리

버전과 해시는 [deps.cmake](../cmake/deps.cmake)에 고정돼 있다. 배포본에는 두 라이브러리의 라이선스 전문을 함께 넣는다.

| 이름 | 용도 | 라이선스 |
|---|---|---|
| SDL 3.4.22 | 창, 입력, 소리 출력 | zlib |
| ymfm (7c14828) | OPL2 음원 | BSD-3-Clause |
