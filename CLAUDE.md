# JisooEngine

DirectX 12와 C++20으로 개발하는 Windows용 3D 게임 엔진이다. 엔진(`JisooEngine/`)과 게임(`JisooGame/`)은 분리되어 있고, Engine Runtime·Editor·Game의 의존성 분리 원칙을 유지한다.

## 구현·수정 시 먼저 확인할 문서

- `docs/human/development-plan.md`: 개발 범위, 진행 순서, 참고 코드에 관한 지침을 따른다.
- `docs/ai/architecture.md`, `docs/ai/coordinate-system.md`: 정의된 아키텍처와 좌표계·변환 규칙을 따른다.
- `docs/ai/decisions/Epic Games 방식 한글 코드 주석 결정.md`: C++ 주석 규칙을 따른다.

## 코드 규칙

- 공개 선언부에는 필요한 호출자 계약을 한글 문서 주석으로 작성한다.
- 구현부에는 코드만으로 드러나지 않는 의도·순서·제약만 주석으로 남긴다.
- 자명한 동작, 단순 Getter·Setter, 호출한 API의 의미를 반복해서 설명하지 않는다.

## 승인이 필요한 변경

새로운 아키텍처 계층·추상화·모듈·빌드 타깃을 추가하거나, 기존 구성 요소의 책임·의존 방향·폴더 구조를 변경하기 전에는 근거와 영향 범위를 사용자에게 설명하고 명시적인 승인을 받은 뒤 적용한다.

## 구현 위임 시 판단 범위

구현을 맡기면 중요한 설계 사항만 사용자에게 판단을 맡기고, 나머지는 묻지 않고 알아서 진행한다.

- 사용자 판단: 새 추상화·계층·모듈, 파일 포맷·공개 API·직렬화 변경, 의존성 추가, 되돌리기 어려운 결정. 위 "승인이 필요한 변경"과 같이 근거를 설명하고 승인을 받은 뒤 적용한다.
- 알아서 진행: 사소한 구현 선택, 네이밍, 책임·의존 방향·폴더 구조를 바꾸지 않는 내부 리팩터링, 기존 아키텍처 안의 세부 구현. 필요한 문서 갱신과 임시 구현의 재검토 항목 기록은 기존 규칙대로 한다.
- 판단이 필요한 사항에 방안이 여럿(A, B 등)이면 사용자가 판단할 요소만 요약해 전달한다. 방안마다 장점·단점을 구분해 몇 줄로 적고, 권장안과 이유를 한 줄로 밝힌다. 구현 세부와 결과에 영향이 없는 차이는 적지 않는다. 대안은 "답변 방식"의 규칙대로 최대 3개다.
- 판단을 기다리는 동안 그 결정에 의존하지 않는 부분은 계속 진행한다.

## 병렬 Task의 branch 운영

- 병렬로 진행하는 Task는 각각 main에서 딴 별도 로컬 branch에서 작업한다. 이름은 `task/T06-depth-target`처럼 `task/<Task ID>-<주제>`로 짓는다. 동시에 작업하면 저장소 밖 폴더(`C:\JisooEngine-wt\T<번호>`)에 `git worktree`를 만들어 쓴다. 병렬이 아닌 단일 Task는 worktree 없이 branch만 쓴다.
- 수정 사항을 사용자가 직접 빌드해 확인해야 하면, 작업 완료 후 해당 branch를 체크아웃해 두고 변경은 모두 커밋해 작업 트리를 깨끗하게 둔다. 사용자가 바로 빌드·테스트할 수 있어야 한다.
- worktree를 썼다면 사용자가 메인 작업 폴더(`C:\JisooEngine`)에서 확인할 수 있도록, 확인 전에 해당 worktree를 `git worktree remove`로 정리해 branch를 해제한 뒤 메인 폴더에서 그 branch로 전환해 둔다.
- 작업 branch는 로컬에만 두고 push하지 않는다. push는 main에 merge된 것만 한다.
- merge는 사용자가 각 작업을 모두 확인 완료한 뒤에만 진행한다. AI가 임의로 merge하지 않는다.
- merge가 끝나면 해당 worktree와 branch를 정리한다(`git worktree remove`, `git branch -d`). 정리 전에 커밋되지 않은 변경이 없는지 확인한다.

## 테스트와 문서

- 테스트를 추가·변경할 때는 검증 대상과 이유를 `docs/ai/testing.md`에 함께 반영한다.
- 설계·구현 논의에서 포트폴리오에 남길 만한 범위 조정, 기술적 판단, 의사결정, 검증 결과가 생기면 `.portfolio/ai-worklog/`의 관련 주제 기록을 갱신한다.
- 임시 구현이나 나중에 재검토할 항목은 `docs/ai/implementation-revisit-list.md`에서 추적한다.
- 사람용 요약(`STATUS.md`, `docs/human/learning/`의 주제 요약)은 상세 문서의 요약이며 사실의 원본은 상세 문서다. 둘이 다르면 상세 문서를 따른다.
- 설계 결정, 구현 상태, 미해결 항목이 바뀌면 같은 작업 안에서 관련 요약(`docs/human/learning/<주제>.md`)과 `STATUS.md`도 함께 고친다. 새 결정 문서를 만들면 `STATUS.md`의 핵심 결정에 한 줄을 추가한다.
- 요약은 `docs/human/learning/_template.md` 형식을 따르고, 주제 요약은 30줄, 학습 노트는 80줄 안팎을 넘기지 않는다. 넘는 내용은 상세 문서로 옮기고 링크만 남긴다.
- 작업을 시작할 때 `STATUS.md`를 먼저 읽는다. 요약이 상세 문서와 어긋난 것을 발견하면 고치고 사용자에게 알린다.

## 빌드·실행·테스트

요구 사항: Windows 10/11, Visual Studio 2022(v143, Desktop development with C++), Windows SDK, CMake 3.24+, Python 3.10+. `[구성]`은 `Debug`(기본) 또는 `Release`다.

| 명령 | 동작 |
|---|---|
| `GenerateProjectFiles.bat` | 통합 CMake 그래프로 VS2022 솔루션 생성·갱신 |
| `OpenVisualStudio.bat` | 솔루션이 없으면 생성하고 Visual Studio에서 열기 |
| `BuildAll.bat [구성]` | Engine·Game의 모든 모듈과 실행 파일 빌드 |
| `RunTests.bat` | 테스트 빌드·실행 |
| `JisooEngine\BuildEngine.bat [구성]` | Engine Runtime과 Editor만 빌드 |
| `JisooGame\BuildGame.bat [구성]` | Game 실행 파일 빌드 |
| `JisooGame\RunEditor.bat [구성]` | `JisooGameEditor` 빌드 후 실행 |
| `JisooGame\RunGame.bat [구성]` | `JisooGame` 빌드 후 실행 |

리플렉션 코드는 `Scripts/GenerateHeaders.py`가 `JisooEngine/Intermediate/Generated`에 생성한다. `Intermediate`, `Binaries`, `Build`는 생성물이므로 직접 수정하지 않는다.

## 답변 방식

- 설명·설계·질문 답변에는 점진적 공개 원칙을 적용한다. 첫 답변은 추상화 1단계로 제한하고, 결론과 전체 구조 및 핵심 관계만 짧게 설명한다.
- 복잡한 대상은 파일이나 함수 목록보다 역할·책임·데이터 흐름과 그 관계를 중심으로 분해한다.
- 세부 구현, 예외, 문법, 예시와 파일별 분석은 결론을 이해하는 데 필수적이지 않으면 먼저 펼치지 않는다. 사용자가 특정 부분을 지목하거나 더 자세한 설명을 요청하면 그 부분만 다음 단계로 분해한다.
- 첫 답변 끝에는 더 깊게 살펴볼 수 있는 지점을 필요한 경우에만 짧게 제시한다.
- 여러 접근 방식이 실질적으로 가능하고 선택이 결과에 영향을 줄 때만 대안을 비교한다. 대안은 최대 3개로 제한하고, 각각의 장점·한계·적합한 조건과 현재 조건에서 권장하는 방식을 밝힌다. 단순한 사실 질문이나 선택지가 하나뿐인 경우에는 대안을 만들지 않는다.

## 모델·추론 강도 선택

위임 작업(서브에이전트 등)에는 작업 성격에 맞춰 모델과 추론 강도를 고른다.

| 작업 | 모델 | 추론 강도 |
|---|---|---|
| 단순하고 명확한 작업 | Haiku 5.5 | medium~high |
| 일반 개발, 기술 문서 (기본값) | Sonnet 5.5 | medium |
| 여러 시스템에 걸친 문제, 설계 검증, 어려운 문제, 독립 재검토 | Opus 5.5 | high~max |

- Fable은 추가 크레딧이 필요하므로 사용하지 않는다.
- 작업을 위임하거나 모델을 정할 때마다 선택한 모델과 추론 강도를 사용자에게 알린다.
