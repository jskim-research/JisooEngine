# Unreal Engine 모듈 구조

기준: UE 5.8.2 (`C:\UE5.8.2-Source`) · 작성 2026-09-21 · 요약 2026-12-07

## 핵심
모듈 구조는 기능 목록이 아니라 **낮은 기반에서 높은 조립 계층으로 쌓은 의존성**이다. 위 계층만 아래를 알고, 아래 계층은 위를 모른다.

```text
Launch / Editor / Game
        ↓
      Engine            기능을 World·Actor·Component로 조합
        ↓
Renderer · Asset · Physics · UI · Network · Audio
        ↓
RenderCore · RHI · CoreUObject · ApplicationCore
        ↓
       Core             가장 낮은 공통 기반
```

실제 그래프에는 조건부 의존, 동적 로딩, 일부 순환이 있다. 위 그림은 나눈 의도를 설명하는 모델이다.

## 설계 원칙 6개
1. **낮은 계층은 높은 계층의 의미를 모른다.** Core는 World를, RHI는 Actor를 모른다.
2. **일반 기반과 관리 객체를 나눈다.** 수학·메모리·파일은 Core, 리플렉션·GC가 필요한 타입만 CoreUObject.
3. **계약과 구현을 나눈다.** RHI와 D3D12RHI, 물리 공통 표현과 Chaos처럼 호출부가 구현에 묶이지 않게 한다.
4. **계산과 Engine 연결을 나눈다.** 알고리즘은 위치·속도·신호를 다루고, 연결 계층이 World·Component에 반영한다.
5. **조립은 가장 높은 계층에서 한다.** Launch만 실행 모드별 모듈과 초기화 순서를 안다.
6. **Runtime은 Editor를 모른다.** `Editor → Runtime`만 허용해 게임 빌드에서 제작 도구를 뺀다.

## 영역별 역할
| 영역 | 모듈 | 책임 |
|---|---|---|
| 기반 | Core | 타입, 컨테이너, 수학(`Core/Public/Math`), 메모리, 로그, 파일, 스레드, HAL. 상위 개념 금지 |
| 객체 | CoreUObject | UObject·UClass, 리플렉션, GC, 오브젝트 수명·직렬화 |
| 플랫폼·입력 | ApplicationCore, InputCore | OS 윈도우·메시지 수집 / 플랫폼 독립 입력 표현. 게임 의미는 Engine이 부여 |
| 프로젝트 | Projects, Json | 전체 Engine 없이 프로젝트·플러그인 정보를 읽는다 |
| 렌더링 | RHI → D3D12RHI, RenderCore, Renderer | GPU 계약 / 그 D3D12 구현 / 엔진 렌더 자원·셰이더 / 장면을 프레임으로 만드는 알고리즘 |
| 에셋 | AssetRegistry, PakFile, DDC | 로드하지 않고 검색, 패키지 접근, 변환 결과 캐시 |
| UI | SlateCore → Slate → UMG·Editor UI | 같은 기반을 게임과 에디터가 공유 |
| 물리 | Chaos, PhysicsCore, ChaosSolverEngine | 계산 / 공통 표현 / Engine 연결 |
| 네트워크 | Sockets → NetCore → Engine | 전송과 게임 객체 복제를 분리 |
| 오디오 | SignalProcessing → AudioMixer → Engine | DSP·믹싱 기반과 플랫폼 출력 분리 |
| 조립 | Engine, Launch, Editor | 런타임 객체 모델 / 프로세스 진입점·`FEngineLoop`·초기화 순서 / 제작 환경 |

## 렌더링 계층 한눈에
```text
Renderer      장면을 어떻게 그릴지 (Culling, Base Pass, Lighting, Shadow)
RenderCore    엔진 자원·셰이더를 GPU 수명에 연결
RHI           Buffer·Texture·PSO·CommandList 같은 GPU 공통 계약
D3D12RHI      Device, Queue, Descriptor, Barrier, Fence로 구현
```
UE의 Renderer는 Engine의 Scene·Material·View를 소비하므로 Engine에도 의존한다. Renderer가 항상 Engine보다 아래인 것은 아니다.

## 자주 하는 오해
| 오해 | 실제 |
|---|---|
| Core가 가장 높은 모듈이다 | 가장 낮은 공통 기반이다 |
| 수학은 MathCore에 있다 | 수학 타입은 주로 `Core/Public/Math` |
| 바깥 `Engine/` 폴더가 Engine 모듈이다 | 모듈은 `Runtime/Engine/` |
| 폴더·상속 위치가 빌드 의존성이다 | 셋은 별개. 어느 타깃에서 빌드되고 누가 알아도 되는가를 먼저 본다 |

## 소스를 읽는 순서
`[Module].Build.cs`의 직접 의존성 → `Public`/`Private` 경계 → 호출하는 쪽과 받는 쪽의 모듈 → 정적·include-only·동적 의존 구분 → Editor·플랫폼 조건 분리. UE의 예외를 복사하지 말고 원래 나누려던 책임을 해석한다.
