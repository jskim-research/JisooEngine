# Windows OS와 Win32 Window

작성 2026-09-22 · 요약 2026-12-07 · 코드: [`FWindowsWindow`](../../../JisooEngine/Source/Runtime/Platform/Windows/WindowsWindow.h), [`FEngineLoop`](../../../JisooEngine/Source/Runtime/Launch/EngineLoop.cpp)

## 핵심
Window는 프로세스 메모리의 C++ 객체가 아니다. **Windows가 관리하는 Window 객체를 `HWND` 핸들로 쓰는 것**이다. `FWindowsWindow`는 그 핸들을 든 엔진 쪽 래퍼일 뿐이다.

```text
FWindowsWindow ──보관──> HWND ──식별──> Windows가 관리하는 Window
Windows의 스레드 메시지 상태 ──PeekMessage──> MSG ──DispatchMessage──> WindowProcedure
```

## 알아둘 것
- **메시지 큐는 프로세스가 아니라 GUI 스레드에 붙는다.** USER/GDI 기능을 쓰는 스레드에 Windows가 큐를 만든다. Window를 파괴해도 스레드가 살아 있으면 큐는 남고, `PostQuitMessage`는 큐를 지우지 않고 `WM_QUIT` 신호를 줄 뿐이다.
- **Window Class는 C++ 클래스가 아니라 등록 메타데이터**(이름, Window Procedure, 스타일, 커서)다. `RegisterClassExW` → `CreateWindowExW` → `HWND` → `ShowWindow`. 생성 중 `WM_NCCREATE`·`WM_CREATE`가 메시지 루프 전에 동기로 올 수 있다.
- **C++ 객체 찾기:** `CreateWindowExW`의 마지막 인자로 `this`를 넘기고 `WM_NCCREATE`에서 `GWLP_USERDATA`에 저장하면 정적 `WindowProcedure`에서 `FWindowsWindow*`를 얻는다. Windows는 포인터 값만 보관하고 객체 수명은 엔진이 책임진다.
- **메시지는 공용 메모리를 읽는 게 아니다.** `PeekMessageW`가 내 스택의 `MSG`로 복사해 준다.
- **Posted vs Sent:** `PostMessage`는 큐에 넣어 루프가 꺼내고, `SendMessage`는 Window Procedure를 동기 호출한다. `WM_PAINT`·`WM_TIMER`는 필요할 때 만들어지므로 단순 `std::queue<MSG>`로 보면 안 된다.

## 입력이 도달하는 길
```text
하드웨어 → 드라이버 → Windows 입력 시스템 → 포커스·캡처·커서로 대상 Window 결정
→ 그 Window를 가진 GUI 스레드에 전달 → PeekMessageW → TranslateMessage → DispatchMessageW → WindowProcedure
```
키보드는 포커스 Window, 마우스는 커서 위치·캡처·활성 상태의 영향을 받는다.

## 루프의 호출 역할
| 호출 | 역할 |
|---|---|
| `PeekMessageW` | 처리할 메시지를 `MSG`로 가져오고 `PM_REMOVE`면 제거 |
| `TranslateMessage` | 키 입력을 문자 입력(`WM_CHAR`)으로 변환 |
| `DispatchMessageW` | `MSG.hwnd`의 Window Procedure 호출 |
| `DefWindowProcW` | 처리하지 않은 메시지의 기본 동작 |

## Window와 GPU의 경계
HWND는 **어디에 표시할지**이고, 그리는 표면은 DXGI Swap Chain의 Back Buffer다.
```text
Win32: Window·입력·메시지 → DXGI: CreateSwapChainForHwnd로 Window와 표시 버퍼 연결
→ D3D12: Back Buffer에 렌더링 → Present → DWM 합성 → 모니터
```

## 현재 흐름
```text
wWinMain → FEngineLoop::Run → FWindowsWindow::Initialize(RegisterClassExW, CreateWindowExW, ShowWindow, UpdateWindow)
→ Engine.Initialize → 반복(Window.ProcessMessages, Engine.Tick) → WM_QUIT → Engine.Shutdown → Window.Shutdown
```
종료는 `WM_DESTROY`에서 `PostQuitMessage(0)`.
