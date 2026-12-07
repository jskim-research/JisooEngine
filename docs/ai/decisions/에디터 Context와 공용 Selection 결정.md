# 에디터 Context와 공용 Selection 결정

작성일: 2026-12-07

## 결정

**상태: 구현 완료 (E01). 사용자 확인 대기**

`FEditorEngine`이 `FEditorContext`를 소유하고 `FEditorUI`와 Panel에는 참조를 넘긴다. Context에는 에디터 전체가 공유하는 상태만 두며, 지금은 단일 선택인 `FEditorSelection`뿐이다. 선택은 `TWeakObjectPtr<AActor>`라 파괴된 Actor는 빈 선택으로 읽힌다. 선택은 Panel 수명과 분리되므로 World Outliner를 닫았다 열어도 유지된다.

## 대안

| 안 | 장점 | 한계 |
|---|---|---|
| A. `FEditorContext`(채택) | UI가 아닌 코드(Viewport 등)도 UI에 의존하지 않고 선택을 씀 | 공용 상태가 아닌 것까지 쌓일 수 있어 넣는 기준을 지켜야 함 |
| B. `FEditorUI` 멤버 | 타입 추가가 적음 | UI가 아닌 코드가 UI에 의존 |
| C. Outliner에 두고 조회만 공개 | 변경이 가장 작음 | 다른 Panel이 Outliner에 의존 |

## 영향

- Undo(E02), 기즈모 설정(E05·E07), Play 상태(E18)는 해당 Task에서 Context에 추가한다.
- 다중 선택(E17)에서 `FEditorSelection`의 API를 다시 정한다.
- 선택 변경 알림은 두지 않는다. 사용자는 매 프레임 조회한다.
