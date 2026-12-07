# 에디터 구현 Task 목록

에디터 창의 기능을 AI에게 하나씩 맡기기 위한 목록이다. 엔진 쪽 Task는 [엔진 Task 목록](task-list.md)에 있고 ID가 `T`다. 이 문서의 ID는 `E`다. 지금은 에디터에서 물체를 배치·조정하기 어려워 다른 기능(가림, 컬링, 이후 충돌·이동)을 확인하기 힘들기 때문에, 이 목록을 먼저 진행한다.

> 작성: 2026-12-07 · 언리얼 에디터는 기능 이름과 동작 개념만 참고했다.

## 사용법

1. 현황판에서 선행 Task가 모두 끝난 Task를 고른다.
2. AI에게 "`docs/ai/editor-task-list.md`의 E-xx를 구현해 줘"라고 맡긴다.
3. **승인** 표시는 근거와 영향 범위를 설명받고 승인한 뒤 구현한다. **결정** 표시는 아래 "결정 필요" 안에서 고른 뒤 결정 문서(`docs/ai/decisions/`)를 쓰고 구현한다.
4. 끝나면 현황판과 상세 블록의 상태를 함께 바꾸고 STATUS.md를 갱신한다.

## 요약

- Task 21개: 완료 4(E00·E01·E08·E12), 진행중 1(E10: F 포커스 남음), 미진행 16.
- 영역: A 편집 기반 2, B 배치·변환 6(E00 포함), C 화면 6, D Outliner·Component 5, E Play·장면 2.
- **물체를 움직여 보는 가장 짧은 길:** E01 Selection → E03 Details Transform. 그다음 E04 클릭 선택 → E05 이동 기즈모.
- 결정 필요: E02, E04, E05, E16. 승인 필요: E02, E05, E14. (E01·E08은 2026-12-07 승인)
- 다음 병렬 후보: E03, E15, E10(F 포커스).

### 모든 Task의 공통 완료 조건

- `BuildAll.bat Debug`와 `BuildAll.bat Release`가 경고 증가 없이 성공하고 `RunTests.bat`가 전부 통과한다.
- 계산·상태 변경은 ImGui와 분리한 함수로 만들어 테스트하고, `docs/ai/testing.md`에 검증 대상과 이유를 적는다.
- 의존 방향을 지킨다. ImGui와 에디터 코드는 `JisooEngine/Source/Editor`에만 두며 Game은 링크하지 않는다.
- 공개 선언부 한글 문서 주석 규칙을 지킨다.
- 화면으로만 알 수 있는 것은 "수동 확인"으로 따로 적고, 하지 못했으면 대기로 남긴다.

### 크기 기준

S = 파일 1~3개 / M = 한 모듈 안 여러 파일, 테스트 포함 / L = 여러 모듈에 걸침.

## 진행 현황판

상태 값: **미진행** / **진행중** / **완료**. 구분: 승인 = 구현 전 사용자 승인, 결정 = 방안 선택과 결정 문서 먼저, 사용자 = 사용자가 결정. 이 표의 개수는 에디터 목록만 센다.

| 상태 | 개수 |
|---|---|
| 미진행 | 16 |
| 진행중 | 1 |
| 완료 | 4 |

| ID | 영역 | Task | 선행 | 크기 | 구분 | 상태 |
|---|---|---|---|---|---|---|
| E00 | B 배치·변환 | Actor 생성·삭제 UI (구 T27) | - | M | - | 완료 (수동 확인 대기) |
| E01 | A 편집 기반 | 에디터 Context와 공용 Selection | - | S~M | 승인 완료 | 완료 (수동 확인 대기) |
| E02 | A 편집 기반 | Undo·Redo | E01 | L | 결정·승인 | 미진행 |
| E03 | B 배치·변환 | Details 패널 Transform 편집 | E01, T01 | M | - | 미진행 |
| E04 | B 배치·변환 | Viewport 클릭 선택(피킹) | E01, T01 | M | 결정 | 미진행 |
| E05 | B 배치·변환 | 이동 기즈모, 로컬·월드 전환 (구 T28 일부) | E01, T01 | M~L | 결정·승인 | 미진행 |
| E06 | B 배치·변환 | 회전·스케일 기즈모 (구 T28 일부) | E05 | M | - | 미진행 |
| E07 | B 배치·변환 | 이동·회전·스케일 스냅 | E06 | S | - | 미진행 |
| E08 | C 화면 | Grid와 축 표시 (Line Pass) | - | M | 승인 완료 | 완료 (수동 확인 대기) |
| E09 | C 화면 | 선택 하이라이트 | E01, E08 | S | - | 미진행 |
| E10 | C 화면 | 카메라 보강(속도 조절·최소 툴바, F 포커스) | F 포커스만 E01 | S~M | - | 진행중 |
| E11 | C 화면 | Viewport 2·4분할 | - | M~L | - | 미진행 |
| E12 | C 화면 | Frame 표시 (구 T26) | T02 | S~M | - | 완료 (수동 확인 대기) |
| E13 | D Outliner·Component | 삭제·복제 단축키, 가시성 토글 | E01 | S~M | - | 구현 완료 (수동 확인 대기) |
| E14 | D Outliner·Component | 이름 변경, 계층 표시 | E01 | M | 승인 | 미진행 |
| E15 | D Outliner·Component | Component 목록·추가·삭제 | E01 | M | - | 미진행 |
| E16 | D Outliner·Component | Component 속성 편집 (구 T17 속성 패널) | E03, E15 | M | 결정 | 미진행 |
| E17 | D Outliner·Component | 다중 선택 | E01, E05 | M | - | 미진행 |
| E18 | E Play·장면 | Play/Stop 버튼과 상태 표시 (구 T17 UI) | E01, T17 | S~M | - | 미진행 |
| E19 | E Play·장면 | 장면 저장·열기 메뉴 (구 T16 UI) | T16 | S~M | - | 미진행 |
| E20 | C 화면 | Viewport 툴바 나머지 항목 | E10 | S~M | - | 미진행 |

## 의존 순서 한눈에 보기

```text
E00 생성·삭제(완료)
E01 Selection ─┬─ E02 Undo·Redo
               ├─ E03 Details Transform ─┐
               ├─ E15 Component 관리 ────┴─ E16 Component 속성
               ├─ E04 클릭 선택
               ├─ E05 이동 기즈모 ─ E06 회전·스케일 ─ E07 스냅
               │       └─ E17 다중 선택
               ├─ E13 단축키·가시성 / E14 이름·계층
               └─ E09 하이라이트 (E08 필요)
E08 Grid / E10 카메라 / E11 분할 / E12 Frame      (Selection 없이 가능)
E10 ─ E20 툴바 나머지 (각 항목은 해당 기능 Task 뒤)
T17 ─ E18 Play/Stop (E01도 필요)          T16 ─ E19 저장·열기
```

E02(Undo)를 일찍 하면 이후 편집 기능이 처음부터 명령으로 기록된다. 늦추면 E03·E05·E13·E15의 편집 경로를 나중에 다시 감싸야 한다.

## 다음 병렬 후보

| 후보 | 시작 전 필요한 것 | 모델·추론 수준 | 겹칠 수 있는 곳 |
|---|---|---|---|
| E03 Details Transform | 없음 | Sonnet 5.5 medium | `EditorUI.*` (E15와) |
| E15 Component 관리 | 없음 | Sonnet 5.5 medium | `EditorUI.*`, Details Panel (E03과) |
| E10 F 포커스 | 없음 | Sonnet 5.5 medium | `EditorViewportClient.*` |

E03과 E15는 같은 Details Panel을 쓰므로 E03을 먼저 하는 편이 낫다. E04와 E05는 둘 다 Viewport 클릭 입력을 쓰므로 동시에 맡기지 않는다.

---

## A. 편집 기반

### E01 에디터 Context와 공용 Selection — **승인 완료**
- 상태: 완료 (수동 확인 대기)
- 목표: 에디터 전체가 공유하는 상태를 담는 `FEditorContext`를 만들고, 첫 항목으로 지금 World Outliner 안에만 있는 선택을 옮겨 Outliner·Details·Viewport가 함께 쓰게 한다.
- 선행: 없음
- 설계 방향(2026-12-07 사용자 제안): `FEditorEngine`이 `FEditorContext`를 소유하고 `FEditorUI`와 Panel·Viewport에는 참조를 넘긴다. 처음에는 Selection(작은 `FEditorSelection` 타입)만 담고, Undo(E02)·기즈모 설정(E05·E07)·Play 상태(E18)는 해당 Task에서 추가한다.
- 넣는 기준: 에디터 전체가 공유하는 상태만 넣는다(특정 Panel 전용 상태는 넣지 않는다).
- 변경 범위: `Editor/Engine`(Context 소유), `Editor/UI`(`FEditorUI`, `FWorldOutlinerPanel`), 테스트. 파일 위치는 구현 전에 함께 알린다. Runtime·Game은 바꾸지 않는다.
- 완료 조건: 선택·해제, 파괴된 Actor의 선택이 자동으로 비는 것(`TWeakObjectPtr`)을 테스트. 수동 확인: Outliner 선택이 유지됨.
- 크기: S~M
- 승인: 2026-12-07 사용자가 병렬 진행을 지시(`FEditorContext`·`FEditorSelection` 추가 포함). 버린 안: `FEditorUI` 멤버(UI가 아닌 코드가 UI에 의존), Outliner에 두고 조회만 열기(다른 Panel이 Outliner에 의존).

### E02 Undo·Redo — **결정·승인 필요**
- 상태: 미진행
- 목표: 생성·삭제·Transform 편집을 Ctrl+Z / Ctrl+Y로 되돌린다.
- 선행: E01
- 상태 위치: Undo·Redo 기록은 E01의 `FEditorContext`에 둔다.
- 변경 범위: `Editor`(기록 구조, 단축키), 편집 기능의 호출 경로, 테스트
- 완료 조건: 적용 → Undo → Redo 왕복이 같은 값이 됨(테스트). 드래그 한 번은 기록 하나. 삭제한 Actor의 Undo 범위(타입·Transform·색 복원)를 문서화.
- 크기: L
- 결정 필요:

| 방안 | 장점 | 단점 |
|---|---|---|
| A. 편집 작업마다 Command | 지금 바로 가능, 테스트 쉬움 | 편집 기능마다 되돌리기 코드를 작성 |
| B. 장면 전체 스냅숏 | 기능별 코드 불필요 | 직렬화(T15)가 필요해 당장 불가 |
| C. Property 변경 기록(언리얼 방식) | 속성이 늘어도 자동 | Property 등록(T14)이 필요 |

권장 A: 선행 없이 시작할 수 있고, T14 이후 속성 편집만 C로 옮길 수 있다.

## B. 배치·변환

### E00 Actor 생성·삭제 UI (구 T27)
- 상태: 완료 (수동 확인 대기: 색이 다른 삼각형 생성·삭제와 T06 가림 재검증, 절차는 [testing.md](testing.md) "수동 확인: T06 가림 재검증")
- 목표: World Outliner에서 위치·색을 지정해 삼각형 Actor를 생성·삭제한다. T10 이후 Static Mesh를 추가한다.
- 선행: 없음
- 변경 범위: `Editor/UI/WorldOutlinerPanel.*`, `WorldOutlinerActions.*`, `UTriangleComponent` 색
- 완료 조건: 충족(생성·삭제 로직 테스트, Debug·Release 통과)
- 크기: M

### E03 Details 패널 Transform 편집
- 상태: 미진행
- 목표: 오른쪽 Details 패널에서 선택 Actor의 Location·Rotation·Scale을 바꾼다.
- 선행: E01, T01
- 변경 범위: `Editor/UI`(새 Details Panel, DockSpace 배치), 테스트
- 범위: Root Component의 상대 Transform을 편집한다(부모가 없으면 월드 값과 같다). 자식 Component의 월드 값 표시·편집은 E16에서 다룬다.
- 회전 규칙: 회전은 Quaternion으로 저장·합성하고 Rotator(Euler)는 입력·표시 경계에서만 쓴다. Pitch ±90도 부근에서 되돌린 Rotator를 저장했다가 다시 읽어 쓰는 구조는 만들지 않는다([T01 결정](decisions/Euler%20회전%20합성%20순서와%20SIMD%20사용%20결정.md)).
- 완료 조건: 값 편집이 Component와 Render Proxy에 반영(테스트). Pitch를 80 → 90 → 100도로 이어 입력해도 표시한 Yaw·Roll이 튀지 않고 저장 값은 Quaternion(테스트). 선택이 바뀌거나 외부에서 회전이 바뀐 때만 표시 값을 다시 읽음(테스트). 수동 확인: 값을 끌면 화면의 물체가 따라 움직임.
- 크기: M

### E04 Viewport 클릭 선택(피킹) — **결정 필요**
- 상태: 미진행
- 목표: Viewport에서 물체를 클릭해 선택한다. 빈 곳 클릭은 해제.
- 선행: E01, T01
- 변경 범위: `Editor/Viewport`, `Editor/Engine`(입력), 화면 좌표 → Ray 계산, 테스트
- 완료 조건: 화면 좌표 → Ray, Ray 교차, 겹칠 때 가까운 것 선택을 테스트. 우클릭 카메라 회전과 충돌하지 않음. 수동 확인: 클릭한 물체가 선택됨.
- 크기: M
- 결정 필요:

| 방안 | 장점 | 단점 |
|---|---|---|
| A. CPU Ray vs World Bounds | 단순, 테스트 쉬움 | 기울어진 물체는 빈 곳을 눌러도 잡힘 |
| B. CPU Ray vs 삼각형 | 정확 | 에디터가 형상 데이터를 읽는 경로 필요 |
| C. ID를 그린 Render Target 읽기 | 픽셀 단위 정확 | 새 Pass와 readback(승인 필요) |

권장 A: 지금 형상에는 충분하고, Static Mesh(T10) 뒤에 B로 좁힌다.

### E05 이동 기즈모, 로컬·월드 전환 (구 T28 일부) — **결정·승인 필요**
- 상태: 미진행
- 목표: 선택한 Actor에 축 기즈모를 그리고 끌어서 옮긴다. 로컬·월드 좌표를 전환한다.
- 선행: E01, T01
- 상태 위치: 기즈모 모드와 로컬·월드 설정은 E01의 `FEditorContext`에 둔다.
- 변경 범위: `Editor/Viewport`, `Editor/UI`(그리기·입력), 방안에 따라 `JisooEngine/ThirdParty`
- 완료 조건: 이동량이 Actor Transform에 반영되고 로컬·월드 축이 올바름(테스트). 직접 구현이면 축 투영·드래그 계산을, 라이브러리면 행렬 변환 경계(행벡터·왼손 좌표계)를 테스트. 기즈모를 끄는 동안 카메라·클릭 선택이 반응하지 않음. 수동 확인: 축 방향으로 끌면 그 방향으로 이동.
- 크기: M~L
- 결정 필요:

| 방안 | 장점 | 단점 |
|---|---|---|
| A. ImGuizmo(MIT) 추가 | 이동·회전·스케일·스냅이 빨리 됨 | 외부 의존성(승인). 좌표 규칙 확인 필요. 결과가 행렬이라 Quaternion 변환 함수를 추가해야 함 |
| B. 직접 구현, ImGui 오버레이로 그림 | 의존성 없음, 계산을 이해·테스트, 포트폴리오 | 작업량이 큼(특히 회전) |
| C. 직접 구현, 3D 렌더로 그림 | 모양이 자연스러움 | 새 렌더 Pass(승인), 가장 큼 |

권장 A: 지금 목표가 "빨리 배치해서 테스트"이기 때문. 직접 만드는 경험이 중요하면 B.

### E06 회전·스케일 기즈모 (구 T28 일부)
- 상태: 미진행
- 목표: E05의 방식으로 회전·스케일을 추가하고 W/E/R로 전환한다(카메라 이동 중에는 제외).
- 선행: E05
- 변경 범위: E05와 같음
- 회전 규칙: E03과 같다. 드래그 회전은 Quaternion으로 누적한다.
- 완료 조건: Pitch ±90도를 지나는 회전 드래그를 반복해도 회전이 튀지 않음(테스트). 0·음수 스케일 처리 규칙을 정해 테스트. 수동 확인: 세 모드 전환과 조작.
- 크기: M

### E07 이동·회전·스케일 스냅
- 상태: 미진행
- 목표: 간격(예: 10cm, 15도, 0.1배)에 맞춰 움직이고 켜고 끌 수 있다.
- 선행: E06
- 상태 위치: 스냅 설정은 E01의 `FEditorContext`에 둔다.
- 변경 범위: `Editor/Viewport`, `Editor/UI`
- 완료 조건: 반올림 계산(음수·경계 포함) 테스트. 수동 확인: 스냅 단위로 움직임.
- 크기: S

## C. 화면

### E08 Grid와 축 표시 — **승인 완료**
- 상태: 완료 (수동 확인 대기)
- 목표: 바닥(Z=0) Grid와 X·Y·Z 축을 Viewport에 그리고 끌 수 있다. 물체에 올바르게 가려진다.
- 선행: 없음
- 방식(2026-12-07 사용자 선택): Line Pass를 추가하고 Opaque 다음에 Depth Test로 그린다. Grid는 Actor로 만들지 않고 `FEditorViewportClient`가 `FSceneViewFamily`에 선 목록으로 싣는다. Opaque Pass는 LineList를 받지 않는다. [T22](task-list.md) Debug Draw가 같은 경로를 쓴다.
- 버린 안: ImGui 오버레이(가려지지 않음), 바닥 평면 셰이더(Alpha Blend 필요).
- 변경 범위: `Runtime/Render`, `Runtime/Engine/Viewport`, `Editor/Viewport`, `Editor/UI`(켜고 끄기), 결정 문서, 테스트
- 완료 조건: 선분 생성과 Pass 분류(선은 Line Pass만, 삼각형은 Opaque만) 테스트. 수동 확인: 카메라를 움직여도 Grid가 월드에 고정되고 물체 뒤의 선이 가려짐.
- 크기: M

### E09 선택 하이라이트
- 상태: 미진행
- 목표: 선택한 물체의 Bounds 상자를 표시한다. 외곽선 후처리는 범위 밖.
- 선행: E01, E08(그리기 방식을 공유)
- 변경 범위: E08과 같음
- 완료 조건: Bounds 8개 꼭짓점·12개 선분 계산 테스트. 수동 확인: 선택한 물체를 따라감.
- 크기: S

### E10 카메라 보강
- 상태: 진행중
- 목표: 우클릭 비행 중 마우스 휠로 속도를 현재 값의 10%씩 바꾸고(UE 5.8과 같은 방식), Viewport 위쪽 최소 툴바 줄에 속도를 표시·조절한다. F로 선택한 물체를 화면 가운데에 둔다.
- 선행: 휠 속도는 없음, F 포커스는 E01
- 진행: 휠 속도 조절과 최소 툴바 줄은 완료(수동 확인 대기), F 포커스는 E01이 끝나 시작할 수 있다.
- 변경 범위: `Editor/Viewport/EditorViewportClient.*`, 테스트
- 완료 조건: 속도 상·하한, 포커스 카메라 위치(Bounds 크기 기준) 계산 테스트. 수동 확인: 조작감.
- 크기: S~M

### E11 Viewport 2·4분할
- 상태: 미진행
- 목표: `FEditorViewportLayout`의 분할 모드를 실제로 동작시킨다. 지금은 Slot 0 하나만 만든다.
- 선행: 없음
- 변경 범위: `Editor/Viewport/EditorViewportLayout.*`, `Editor/UI/ViewportPanel.*`(Slot별 Render Target), 테스트
- 완료 조건: 모드 전환 시 Slot·Target 생성·해제, 활성 Viewport와 입력 대상 테스트. 수동 확인: 각 화면의 카메라가 따로 움직임.
- 크기: M~L

### E12 Frame 표시(FPS·프레임 시간) (구 T26)
- 상태: 완료 (수동 확인 대기)
- 목표: Editor는 Viewport 모서리에 FPS·평균·최대 frame ms를, Game은 창 제목에 FPS를 표시한다.
- 선행: T02
- 변경 범위: `Editor/UI`, 프레임 시간을 읽는 최소 인터페이스(`Runtime/Engine` 또는 `Runtime/Launch`), `FWindowsWindow` 제목 갱신(`SetWindowText`), Game 실행 경로, 테스트
- 결정: Game 표시는 사용자가 창 제목(B안)으로 확정. 버린 안은 Editor에서만 표시, Game용 텍스트 렌더링(별도 승인 필요). 제목은 풀스크린에서 보이지 않는다.
- 완료 조건: 평균·FPS 계산(0 프레임 시간 방어, 약 0.25초 갱신 경계)과 제목 문자열 포맷 테스트. Game은 ImGui를 링크하지 않음. 수동 확인: 오버레이와 창 제목 갱신.
- 크기: S~M

### E20 Viewport 툴바 나머지 항목
- 상태: 미진행
- 목표: E10이 만든 툴바 줄에 뷰 모드, Grid 켜기(E08), 기즈모 모드·로컬/월드(E05·E06), 스냅(E07)을 모은다.
- 선행: E10. 항목마다 해당 기능 Task가 끝난 뒤에 추가한다.
- 변경 범위: `Editor/UI`
- 범위: `EViewMode`의 Wireframe·Depth·Normal은 렌더 Pass가 없어 표시하지 않는다(필요하면 별도 Task).
- 완료 조건: 툴바 조작이 해당 상태에 반영(테스트). 수동 확인: 배치와 조작.
- 크기: S~M

## D. Outliner·Component

### E13 삭제·복제 단축키, 가시성 토글
- 상태: 구현 완료 (수동 확인 대기)
- 목표: Delete로 삭제, Ctrl+D로 복제, Outliner에서 보이기·숨기기.
- 선행: E01
- 변경 범위: `Editor/UI`(`WorldOutlinerActions` 확장), 테스트
- 범위: 복제는 현재 있는 타입의 Transform·색만 복사한다. 모든 속성 복제는 T14 이후.
- 완료 조건: 복제 값 일치, 숨김이 Proxy Visibility에 반영, 글자 입력 중에는 단축키 무시(테스트).
- 크기: S~M

### E14 이름 변경, 계층 표시 — **승인 필요**
- 상태: 미진행
- 목표: Outliner에서 이름을 바꾸고 Actor 아래 Component 부착 계층을 펼쳐 본다. Actor끼리의 부모 지정은 범위 밖.
- 선행: E01
- 변경 범위: `Editor/UI`, `Runtime/CoreUObject`(이름 변경), 테스트
- 완료 조건: 빈 이름 거부, 계층이 `AttachChildren`과 일치(테스트).
- 크기: M
- 승인 필요: `UObject`에 이름 변경 API가 없다. A) `CoreUObject`에 추가(권장: 저장할 때 이름이 유지됨). B) 에디터 전용 표시 이름만 보관(코어 변경 없음, 저장 시 사라짐).

### E15 Component 목록·추가·삭제
- 상태: 미진행
- 목표: Details 패널에서 Actor의 Component를 보고 추가·삭제한다.
- 선행: E01
- 변경 범위: `Editor/UI`, 테스트
- 범위: 추가할 수 있는 타입은 Scene·Triangle Component를 에디터 코드에 나열한다(이름 기반 Class Registry는 만들지 않는다).
- 완료 조건: 추가 시 Root에 부착되고 Proxy 생성, 삭제 시 제거. Root 삭제 규칙을 정해 테스트.
- 크기: M

### E16 Component 속성 편집 (구 T17 속성 패널) — **결정 필요**
- 상태: 미진행
- 목표: 선택한 Component의 상대 Transform, Visibility, 삼각형 색을 편집한다.
- 선행: E03, E15
- 변경 범위: `Editor/UI`, 테스트
- 회전 규칙: E03과 같다.
- 완료 조건: 편집 값이 Component에 반영(테스트), 회전은 E03의 Pitch ±90도 테스트를 같은 로직으로 통과.
- 크기: M
- 결정 필요: A) 타입별 위젯을 직접 작성(권장: 지금 가능, 타입이 적음). B) [T14](task-list.md) Property 등록을 먼저 하고 자동으로 나열(타입이 늘어도 편함, 선행이 큼).

### E17 다중 선택
- 상태: 미진행
- 목표: Ctrl·Shift 클릭으로 여러 Actor를 선택해 함께 이동·삭제한다.
- 선행: E01, E05
- 변경 범위: 선택 상태, Outliner, 기즈모, 테스트
- 완료 조건: 추가·해제·범위 선택, 공통 중심 기준 이동에서 서로의 상대 위치 유지(테스트).
- 크기: M

## E. Play·장면

### E18 Play/Stop 버튼과 상태 표시 (구 T17의 UI 부분)
- 상태: 미진행
- 목표: 툴바에서 Play·Stop을 누르고 지금 상태를 알 수 있다. World 분리와 복원은 [T17](task-list.md)이 한다.
- 선행: E01, T17
- 상태 위치: 편집·Play 상태는 E01의 `FEditorContext`에 둔다.
- 변경 범위: `Editor/UI`, `Editor/Engine`
- 완료 조건: Play 중 편집 기능의 허용 범위를 정하고, Stop 뒤 Selection이 유효한 객체만 가리킴(테스트). Viewport 카메라·Layout 복원 범위를 정한다.
- 크기: S~M

### E19 장면 저장·열기 메뉴 (구 T16의 UI 부분)
- 상태: 미진행
- 목표: 메뉴에서 장면을 새로 만들고 저장하고 연다. 직렬화와 로드는 [T16](task-list.md)이 한다.
- 선행: T16
- 변경 범위: `Editor/UI`(메뉴, 경로 입력), 테스트
- 완료 조건: 저장 안 한 변경 확인, 열기 실패 시 현재 장면 유지(테스트). 수동 확인: 저장 → 재시작 → 열기.
- 크기: S~M

## 보류 항목 (Task로 만들지 않음)

| 항목 | 이유·올리는 조건 |
|---|---|
| Content Browser | 보여 줄 Asset이 없다. Static Mesh(T10)와 Asset 경로(T15) 이후 |
| Material 편집기 | Material(T11)이 먼저 |
| Actor 간 부모 지정(드래그) | 부착은 Component 단위만 있다. 필요해지면 |
| 외곽선 후처리 | E09 상자 표시로 부족할 때 |
| 레이아웃·카메라 설정 저장 | 설정 파일 규칙이 정해진 뒤 |
