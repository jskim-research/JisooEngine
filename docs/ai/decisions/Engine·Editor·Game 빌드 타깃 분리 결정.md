# Engine·Game 제품 분리와 통합 CMake 결정

작성일: 2026-09-18 · 갱신일: 2026-09-21

## 현재 결정

**상태: 확정**

`JisooEngine`과 `JisooGame`은 제품 소유권 단위로 분리하되, 저장소 루트의 CMake가 두 제품의 전체 의존 그래프를 구성한다. Visual Studio 솔루션은 하나이며 Engine·Game의 Runtime·Editor 모듈과 최종 실행 파일을 함께 포함한다.

```text
Repository/
├─ CMakeLists.txt
├─ Build/VS2022-x64/JisooEngine.sln
├─ JisooEngine/
│  ├─ CMakeLists.txt
│  ├─ Source/Runtime
│  ├─ Source/Editor
│  ├─ Content
│  ├─ Config
│  └─ Shaders
└─ JisooGame/
   ├─ CMakeLists.txt
   ├─ Source/Runtime
   ├─ Source/Editor
   ├─ Content
   └─ Config
```

루트 CMake는 다음 두 하위 구성을 하나의 configure와 build graph에 포함한다.

```cmake
add_subdirectory(JisooEngine)
add_subdirectory(JisooGame)
```

제품 디렉터리 분리는 코드·콘텐츠·설정의 소유권을 나타내며, 통합 CMake는 제품 사이의 빌드 계약과 조합을 관리한다. 같은 빌드 그래프에 포함된다는 사실이 제품 책임을 합치는 것으로 간주되지는 않는다.

## 목표 타깃 구조

CMake 타깃 하나를 Visual Studio 프로젝트 하나에 대응시킨다. 모듈 내부의 `Core`, `Rendering`, `Board` 같은 디렉터리는 해당 프로젝트의 Visual Studio 필터로 표현한다.

```text
JisooEngine.sln
├─ JisooEngine
│  ├─ JisooEngineRuntime
│  └─ JisooEngineEditor
├─ JisooGame
│  ├─ JisooGameRuntime
│  └─ JisooGameEditor
├─ Programs
│  ├─ JisooEditor
│  └─ JisooGame
└─ CMake
   ├─ ALL_BUILD
   └─ ZERO_CHECK
```

목표 의존 방향은 다음과 같다.

```text
JisooEngineEditor ──> JisooEngineRuntime
JisooGameRuntime  ──> JisooEngineRuntime
JisooGameEditor   ──> JisooGameRuntime + JisooEngineEditor

JisooEditor.exe
├─ JisooEngineRuntime
├─ JisooEngineEditor
├─ JisooGameRuntime
└─ JisooGameEditor

JisooGame.exe
├─ JisooEngineRuntime
└─ JisooGameRuntime
```

Game 전용 편집 기능은 `JisooGameEditor`가 소유하고 기존 Editor 실행 파일에 정적으로 조합한다. `JisooGameEditor`는 별도의 Editor 프로그램이 아니다. Shipping Game 실행 파일에는 Engine·Game의 Editor 모듈을 포함하지 않는다.

현재 구현은 위의 네 정적 라이브러리와 두 실행 타깃으로 구성되어 있다.

## 통합 CMake가 담당하는 자동화

타깃 의존성과 `PUBLIC`·`PRIVATE` 사용 조건을 통해 다음을 자동화한다.

- 모듈별 빌드 순서
- 변경된 모듈만 다시 컴파일하는 증분 빌드
- 의존 모듈 변경 시 필요한 최종 실행 파일 재링크
- 공개 헤더 경로와 컴파일 정의 전파
- Debug·Release 구성 적용
- 필요한 정적 라이브러리 연결
- Visual Studio 프로젝트와 소스 필터 생성
- Engine Runtime이 Game이나 Editor 타깃을 링크하지 못하도록 하는 의존 방향
- Game 실행 파일에서 Editor 모듈 제외
- Editor 실행 파일에 Game Runtime과 Game Editor 정적 조합

예를 들어 `JisooGame` 빌드를 요청하면 CMake와 MSBuild는 Engine Runtime의 변경 여부부터 확인하고 필요한 타깃만 순서대로 빌드한다.

```text
JisooGame 빌드 요청
→ JisooEngineRuntime 변경 여부 검사 및 필요 시 빌드
→ JisooGameRuntime 변경 여부 검사 및 필요 시 빌드
→ JisooGame.exe 링크
```

## 선택을 가른 기준

| 기준 | 판단 |
|---|---|
| 제품 소유권 | Engine과 Game의 디렉터리와 코드·콘텐츠·설정 책임을 분리한다. |
| 현재 개발 형태 | 한 저장소에서 같은 개발자가 Engine과 하나의 Game을 함께 수정한다. |
| 빌드 계약 | 별도 Package 없이 CMake 타깃이 의존성과 사용 조건을 직접 전달한다. |
| 개발 환경 | 하나의 Visual Studio 솔루션에서 Engine과 Game을 함께 탐색·수정·디버깅한다. |
| 일정 | DX12 기반, Editor, 충돌과 주행 검증에 집중하고 SDK 배포 시스템 구현은 미룬다. |
| Editor 조합 | Engine Editor와 Game Editor를 정적으로 조합하는 실행 파일을 같은 그래프에서 구성한다. |

제품별 독립 CMake는 Engine을 별도 SDK로 배포할 때 유효하다. 현재 도입하면 CMake Package export, `find_package`, 구성·플랫폼 호환성 검사와 두 빌드의 순서 관리로 통합 그래프가 제공하던 자동화를 다시 구축해야 한다.

## 검토한 대안

| 방식 | 판단 |
|---|---|
| Engine 제품 내부에 고정 Game 포함 | 빌드는 단순하지만 Game이 Engine의 내장 구현이 되어 제품 소유권이 약해지므로 제외한다. |
| 제품별 독립 CMake | 독립 버전·배포에는 적합하지만 현재는 별도 SDK를 소비하는 Game이 없고 추가 계약 시스템의 효용이 작아 보류한다. |
| **제품 분리 + 통합 CMake** | 제품 책임을 유지하면서 CMake의 의존 그래프, 증분 빌드와 단일 개발 환경을 활용할 수 있어 채택한다. |
| 동적 Game 모듈 | 빌드 없이 프로젝트를 교체할 수 있지만 DLL 수명·ABI·호환성 관리가 필요해 현재 범위에서 제외한다. |

## 적용 범위와 남은 작업

현재 적용된 항목은 다음과 같다.

- `JisooEngine`과 `JisooGame` 제품 디렉터리
- 루트 CMake의 `add_subdirectory`를 통한 통합 그래프
- `JisooEngineRuntime`, `JisooEngineEditor`, `JisooGameRuntime`, `JisooGameEditor` 정적 라이브러리
- `JisooEditor`, `JisooGame` 실행 타깃과 의존 모듈의 정적 조합
- `Engine → Game` 역방향 링크가 없는 의존 구조
- Engine·Game별 `Source`, `Content`, `Config` 소유 위치
- 루트 `Build`의 통합 솔루션과 제품별 `Intermediate`, `Binaries` 출력 경로

다음 항목은 아직 구현되지 않았다.

- `/Engine`, `/Game` 논리 에셋 마운트와 참조 직렬화
- Engine 기본 설정과 Game 설정의 병합 순서

## 보류 범위와 재검토 조건

다음 기능은 현재 구현하지 않는다.

- 제품별 독립 CMake configure와 별도 솔루션
- Engine CMake Package export와 Game의 `find_package`
- 여러 Game 프로젝트 검색과 선택
- Game Runtime·Game Editor DLL의 동적 로딩과 언로드
- ABI 및 Engine·Game 바이너리 버전 호환성 관리
- 핫 리로드

Engine을 별도 저장소나 SDK로 배포하거나, 서로 다른 버전의 여러 Game이 Engine 바이너리를 소비해야 할 때 독립 CMake와 Package 계약을 다시 검토한다. 같은 Editor 바이너리에서 Game을 빌드 없이 교체해야 할 때는 동적 모듈 시스템을 별도로 검토한다.

## 관련 자료

- [개발 계획](../../human/development-plan.md)
- [엔진 아키텍처](../architecture.md)
- [루트 CMakeLists.txt](../../../CMakeLists.txt)
- [JisooEngine/CMakeLists.txt](../../../JisooEngine/CMakeLists.txt)
- [JisooGame/CMakeLists.txt](../../../JisooGame/CMakeLists.txt)

2026-09-21에 네 모듈 타깃, 두 실행 타깃, 제품별 출력 경로와 전체 Debug 빌드를 검증했다.
