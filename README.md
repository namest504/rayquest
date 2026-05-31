# RayQuest

C++ + Raylib로 만드는 레이캐스팅 1인칭 FPS. 설계는 [DESIGN.md](DESIGN.md) 참고.

## 빌드

이 프로젝트는 Ubuntu(헤드리스 서버)에서 개발하고, Windows에서 실행한다.

```bash
make        # Windows용 rayquest.exe 빌드 (기본)
make linux  # 리눅스용 빌드 (로컬 컴파일 확인용)
make clean  # 산출물 삭제
```

Raylib는 시스템에 설치하지 않아도 된다. 미리 빌드된 라이브러리가
`vendor/raylib-win64/`(Windows), `vendor/raylib-linux/`(Linux)에 동봉되어 있다.

## Windows에서 실행

`make`로 만든 **`rayquest.exe`**는 단일 파일(정적 링크)이다.
Windows로 복사해 더블클릭하면 실행된다. **별도 DLL이나 파일이 필요 없다.**

> 맵은 실행할 때마다 랜덤으로 생성되므로 외부 맵 파일이 없다.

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
| 마우스 / `←` `→` | 좌/우 회전(시야) |
| `R` | 새 랜덤 미로 생성 |
| `M` | 미니맵 토글 |
| `ESC` | 종료 |

## 진행 상황

- [x] Phase 1 — Hello Raylib (빈 창 + 텍스트)
- [x] Phase 2 — 랜덤 미로 생성 + 2D 맵 그리기 (top-down)
- [x] Phase 3 — 플레이어 이동/회전 (WASD + 화살표, 벽 충돌)
- [x] Phase 4 — 레이캐스팅 1인칭 3D 뷰 (+ 마우스룩, 미니맵)
- [ ] Phase 5 — 시각 개선
- [ ] Phase 6 — 게임 요소
