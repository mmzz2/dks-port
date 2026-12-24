# 분석 환경

원본 게임을 디컴파일하고, 이식판과 비교할 기준 녹화를 만드는 방법이다. 명령은 저장소 루트에서 실행한다.

## 준비

| 필요한 것 | 비고 |
|---|---|
| 원본 게임 | `private/ELCID/`에 둔다 |
| Python 3.10 이상, `capstone`, `unicorn`, `numpy`, `Pillow` | `pip install capstone unicorn numpy pillow` (`capstone`은 디스어셈블, `unicorn`은 원본 라이브러리 실행, 나머지는 리소스 추출에 필요) |
| Ghidra 12.2, JDK 21 이상 | 확인한 조합은 Ghidra 12.2 + JDK 25 |
| DOSBox-X 2026.12.01 | [릴리스](https://github.com/joncampbell123/dosbox-x/releases/tag/dosbox-x-v2026.12.01)의 `vsbuild-win64-portable.zip`을 `work/third_party/dosbox-x/app/`에 푼다. 다른 곳에 있으면 `DOSBOX_X`에 실행 파일 경로를 지정 |
| ffmpeg | 녹화를 이식판과 비교할 때 필요 |

## 원본 확인

```
python tools/re/manifest.py
```

원본 38개 파일을 `tools/re/original.sha256`과 비교한다. `LBR3`은 세이브 파일이라 저장한 적이 있으면 다르게 나오는 것이 정상이다.

## 디컴파일

```
python tools/re/decompile.py --ghidra <Ghidra 폴더> --jdk <JDK 폴더>
python tools/re/disasm.py main putbbm
```

- 첫 명령이 심볼 추출, Ghidra 분석, 디컴파일을 한 번에 한다(약 40초). 결과는 `work/re/decomp/<함수>.c`이고 270개가 나와야 한다.
- 경로는 환경 변수 `GHIDRA_HOME`, `GHIDRA_JDK`로도 줄 수 있다.
- Ghidra 주소는 원본 세그먼트에 `0x1000`을 더한 값이다. `disasm.py`는 원본 세그먼트를 그대로 표시한다.
- `emuTop@` 심볼 하나는 메모리 이미지 밖이라 건너뛴다. 게임 코드와 무관하다.

## 리소스 검사와 추출

```
python tools/assets/check.py
python tools/assets/extract.py
```

- `check.py`는 모든 데이터 파일이 [FORMATS.md](FORMATS.md)의 설명과 맞는지 검사하고, 하나라도 어긋나면 종료 코드 1을 낸다.
- `extract.py`는 `work/extracted/`에 그림(PNG), 맵 전체 그림과 `maps.json`, 메시지와 컷신 스크립트(유니코드), 음악(CMF), 음성(WAV), 수치 표(TSV)를 만든다. 약 10초 걸리고 파일은 901개다. 원작 저작물이므로 커밋하지 않는다.
- 스프라이트 그림의 자홍색은 투명한 부분이다.

## 원본 실행과 기준 녹화

```
python tools/ref/dosbox.py                    # 직접 플레이
python tools/ref/dosbox.py --scenario slot1   # 정해진 입력으로 녹화
```

| 시나리오 | 내용 |
|---|---|
| `intro` | 타이틀 → 새 게임 → 인트로 |
| `opening` | 새 게임 → 오프닝 전체 → 첫 필드 (약 9분) |
| `slot1` | 1번 세이브 → 던전 이동 → 전투 진입 |
| `slot2` | 2번 세이브 → 필드 이동과 맵 전환 |

- 결과는 `work/dosbox/<이름>/capture/`에 640×350 무손실 영상(ZMBV)과 WAV로 저장된다.
- 게임이 세이브 파일을 고쳐 쓰므로 `private/`이 아니라 복사본에서 실행한다. `--scenario`와 `--reset`은 복사본을 원본으로 되돌린다.
- 난수 시드가 현재 시각에서 나오기 때문에 시나리오는 DOS 시계를 고정한다. `slot1`을 두 번 실행해 같은 전투가 나오는 것을 확인했다. 다만 키 입력은 실제 시간에 맞춰 들어가므로 프레임 단위까지 같지는 않다.
- `slot1`, `slot2`는 `LBR3`에 원래 들어 있던 세이브를 쓴다.
- 시간 제한으로 끝날 때 DOSBox-X가 가끔 0이 아닌 종료 코드(`3221225477`, `3221226505`)를 낸다. 지금까지는 그 경우에도 녹화 파일이 정상이었다.

## 조작

| 입력 | 동작 |
|---|---|
| 방향키 | 이동, 메뉴 커서 |
| Space / 마우스 왼쪽 | 확인, 필드에서 메뉴 열기 |
| Esc / 마우스 오른쪽 | 취소 |

메뉴 커서는 목록 바로 위에서 시작한다. 첫 항목을 고르려면 `↓`를 한 번 누른 뒤 `Space`를 누른다.
