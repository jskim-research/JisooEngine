# 빌드 구조: CMake, 정적 라이브러리, DLL

작성 2026-09-18~21 · 요약 2026-12-07 · 결정: [빌드 타깃 분리 결정](../../ai/decisions/Engine·Editor·Game%20빌드%20타깃%20분리%20결정.md)

## CMake는 빌드 그래프를 선언한다
CMake는 컴파일러가 아니라 **무엇을 만들고 서로 어떻게 의존하는지 선언해 빌드 시스템 입력을 만드는 도구**다. `CMakeLists.txt`가 원본이고 `.sln`·`.vcxproj`는 다시 만들 수 있는 생성물이다.

```text
CMakeLists.txt → (configure·generate) → .sln/.vcxproj → (build) → MSBuild → cl.exe / lib.exe / link.exe
```
- 구조는 타깃 그래프: `add_library`·`add_executable` + `target_link_libraries`. 설정 전파는 `PRIVATE`(자신만), `PUBLIC`(자신+사용자), `INTERFACE`(사용자만).
- 생성(`GenerateProjectFiles.bat`)과 빌드(`cmake --build` → MSBuild)는 다른 작업이다.
- 변경 감지: C++ 변경은 MSBuild, `CMakeLists.txt` 변경은 `ZERO_CHECK`가 재생성. `Source` 파일 추가·삭제는 `file(GLOB_RECURSE … CONFIGURE_DEPENDS)`가 감지. 최초 build tree는 `ZERO_CHECK`가 못 만든다.
- 소스 자동 탐색은 편하지만 `Source` 아래 실험용 cpp도 자동 포함된다.

## 도구별 책임
| 도구 | 책임 |
|---|---|
| CMake | 타깃, 의존성, 옵션, 출력 경로 |
| MSBuild·MSVC | 증분 빌드, 컴파일, 링크 |
| Batch | 진입점, 환경 확인, CMake 호출 |
| Python | 리플렉션 코드 같은 프로젝트 고유 생성 |

빌드에 필수인 생성 작업은 배치에만 두지 말고 `add_custom_command`로 CMake 그래프에 등록한다(입력이 바뀔 때만 실행되고 사용하는 C++보다 먼저 끝난다). `.vcxproj`를 직접 후처리하면 재생성 때 사라진다.

## 생성물
`Intermediate/`(ProjectFiles, Libraries, Symbols)와 `Binaries/Win64/<구성>/`(exe, PDB). 평소엔 같은 build tree에서 증분 빌드하고, Generator·도구 체인을 바꾸거나 캐시가 깨졌을 때만 `Intermediate/ProjectFiles`를 지운다. Release에도 `/Zi`·`/DEBUG:FULL`로 덤프 분석용 PDB를 남긴다.

## 정적 라이브러리 vs DLL
핵심 차이는 **구현을 실행물 안에 넣는가, 별도 파일로 두는가**다.

| 필요 | 정적 | DLL |
|---|---|---|
| 하나의 빌드·배포 단위 | 적합 | 파일 관리 필요 |
| 구현 변경 | 실행물 재링크 | 계약이 호환되면 DLL만 교체 |
| 실행 중 선택 로딩(플러그인·백엔드) | 불가 | 가능 |
| 경계 관리 | 소스·링크 설정 | 공개 심볼·ABI·버전·메모리 소유 |

- Engine을 정적으로 만드는 것과 모든 의존성을 정적으로 링크하는 것은 다른 결정이다(OS·SDK DLL은 여전히 필요할 수 있다).
- DLL은 핫 리로드를 자동 제공하지 않는다. `FreeLibrary`도 사용 중 객체 안전을 보장하지 않는다.
- 메모리 공유는 프로세스 경계로 판단한다. 같은 DLL이어도 Editor와 Game 프로세스의 전역 상태는 별개다.
- DLL 경계에서는 ABI(호출 규약, 클래스 레이아웃)와 할당·해제 주체를 맞춰야 한다. DLL 오류는 같은 프로세스를 죽일 수 있다. `.lib`가 모두 정적인 것도 아니다(import library).

현재 프로젝트는 정적 링크이고 동적 모듈은 보류 상태다([개발 계획](../development-plan.md)).
