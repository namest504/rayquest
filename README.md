# RayQuest

C++ + Raylib로 만드는 레이캐스팅 1인칭 FPS. 설계는 [DESIGN.md](DESIGN.md) 참고.

## 빌드 & 실행

```bash
make        # 빌드 (./rayquest 생성)
make run    # 빌드 후 실행
make clean  # 산출물 삭제
```

Raylib는 시스템에 설치하지 않아도 됩니다. 미리 빌드된 라이브러리가
`vendor/raylib/` 안에 동봉되어 있고, Makefile이 이를 가리킵니다.

## Windows에서 실행

이 프로젝트는 Ubuntu에서 `make`로 **`rayquest.exe`**(단일 파일, 정적 링크)를 만든다.
Windows에서 실행하려면:

1. `rayquest.exe` 와 `assets` **폴더**를 같은 위치에 둔다. (맵 파일을 읽기 때문)
2. `rayquest.exe` 더블클릭.

> 실행 파일은 자기 위치 기준으로 `assets/maps/level1.txt`를 찾는다.
> 따라서 둘을 항상 함께 옮겨야 한다.

## (참고) Linux에서 실행

게임은 **그래픽 창**을 띄우므로 그래픽 세션(X11/Wayland 데스크톱)이 필요하다.
SSH/헤드리스 터미널에서는 창이 뜨지 않는다.

- 데스크톱에서 직접 실행하거나
- 원격이라면 X11 forwarding(`ssh -X`) 또는 가상 디스플레이(Xvfb)가 필요합니다.

확인:

```bash
echo $DISPLAY   # 값이 있어야 함 (예: :0). 비어 있으면 그래픽 세션이 없는 것.
```

## 조작법

| 키 | 동작 |
|---|---|
| `W` / `S` | 전진 / 후진 |
| `A` / `D` | 좌/우 평행이동 |
| `←` / `→` | 좌/우 회전 |
| `ESC` | 종료 |

## 진행 상황

- [x] Phase 1 — Hello Raylib (빈 창 + 텍스트)
- [x] Phase 2 — 2D 맵 그리기 (top-down)
- [ ] Phase 3 — 플레이어 이동/회전
- [ ] Phase 4 — 레이캐스팅 3D 뷰
- [ ] Phase 5 — 시각 개선
- [ ] Phase 6 — 게임 요소
