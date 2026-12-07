# 테스트 검증 목록

## Math

Quaternion·행렬·Rotator의 알려진 값과 항등식을 검증한다. Euler 합성 순서는 Roll → Pitch → Yaw로 확정되었으며 Rotator 테스트의 알려진 값은 이 순서 기준이다. 순서를 바꾸면 함께 갱신한다.

| 검증 항목 | 이유 |
|---|---|
| `Math.QuaternionAxisAngleRotates90Degrees` | 축각 생성과 `RotateVector`가 DirectXMath 부호와 행렬 경로(`Vector * Matrix`)를 따르는지 확인하기 위해 |
| `Math.QuaternionNormalizeAndAxisAngleRoundTrip` | 정규화, 길이 0 입력의 Identity 대체, 축각 왕복과 최단 회전 보고를 보장하기 위해 |
| `Math.QuaternionCompositionAppliesLeftFirst` | `A * B`가 A 먼저 적용되고 행렬 곱과 일치하며 `Q * Q⁻¹ = I`인지 확인하기 위해 |
| `Math.MatrixInverseMultipliesToIdentity` | 회전·스케일·이동 행렬과 피벗 교환이 필요한 행렬에서 `A * A⁻¹ = I`가 성립하는지 확인하기 위해 |
| `Math.MatrixInverseRejectsSingular` | 특이 행렬이 실패로 보고되고 출력이 오염되지 않는지 보장하기 위해 |
| `Math.RotatorQuaternionRoundTripAndKnownValues` | Rotator↔Quaternion 알려진 값, 기존 카메라 Forward식과의 일치, 왕복과 짐벌락 처리를 확인하기 위해 |
| `Math.RotatorCompositionOrderIsIsolated` | Euler 합성 순서가 `EulerConvention` 한 곳에서만 정의되어 순서 변경 범위가 제한됨을 확인하기 위해 |

## Color

`FLinearColor`의 sRGB/Linear 변환 계약을 CPU 단위 값으로 검증한다. 셰이더 출력 변환과 실제 화면 밝기는 자동 테스트 대상이 아니다.

| 검증 항목 | 이유 |
|---|---|
| `Color.SRGBToLinearMatchesKnownValues` | 0, 1, 선형 구간 경계, 회색 0.5(Linear 약 0.2140) 같은 알려진 값으로 변환식 오타·구간 오류를 잡기 위해 |
| `Color.SRGBLinearRoundTripPreservesValue` | sRGB와 Linear 변환이 서로 역함수여서 입력·출력 경계에서 값이 어긋나지 않도록 보장하기 위해 |
| `Color.FromSRGBConvertsRGBButNotAlpha` | `FromSRGB`만 변환하고 일반 생성자는 Linear로 간주하며 Alpha는 건드리지 않는 API 경계를 고정하기 위해 |

## CoreUObject

런타임 타입, 객체 식별, Handle 안전성과 지연 파괴 계약을 검증한다.

| 검증 항목 | 이유 |
|---|---|
| `CoreUObject.ObjectCarriesRuntimeIdentity` | 생성된 객체가 Class, Outer, 이름 경로를 일관되게 보존하는지 확인하기 위해 |
| `CoreUObject.CastFollowsClassHierarchy` | `IsA`와 `Cast`가 런타임 상속 관계 밖의 객체를 허용하지 않는지 확인하기 위해 |
| `CoreUObject.PendingDestroyStopsPublicResolve` | 파괴 요청된 객체가 공개 API에서 살아 있는 객체로 다시 해석되지 않도록 보장하기 위해 |
| `CoreUObject.DestroyHooksRunExactlyOnce` | 중복 파괴 요청이 생명주기 Hook과 소멸자를 중복 실행하지 않도록 보장하기 위해 |
| `CoreUObject.StaleHandleCannotResolveReusedSlot` | 재사용된 슬롯을 이전 Handle이 다른 객체로 오인하지 않도록 보장하기 위해 |
| `CoreUObject.WeakPtrResolvesAliveObject` | `TWeakObjectPtr`가 살아 있는 객체를 타입 안전하게 해석하고 기반 타입 변환·빈 참조를 올바르게 다루는지 확인하기 위해 |
| `CoreUObject.WeakPtrReturnsNullAfterDestroy` | 파괴 요청과 메모리 해제 이후 약한 참조가 `nullptr`로 해석되어 해제된 객체에 접근하지 않도록 보장하기 위해 |
| `CoreUObject.WeakPtrReturnsNullAfterSlotReuse` | 슬롯이 재사용돼도 이전 약한 참조가 새 객체를 가리키지 않도록 Serial 검증을 보장하기 위해 |
| `CoreUObject.WeakPtrReturnsNullOnTypeMismatch` | Handle의 실제 객체 타입이 `T`와 다르면 잘못된 타입의 포인터가 반환되지 않도록 보장하기 위해 |

## EngineLifecycle

World에서 Actor와 Component로 이어지는 실행·등록·파괴 생명주기를 검증한다.

| 검증 항목 | 이유 |
|---|---|
| `EngineLifecycle.ActiveWorldPropagatesBeginPlay` | 실행 중인 World에 추가된 Actor와 Component가 즉시 시작 상태를 맞추는지 확인하기 위해 |
| `EngineLifecycle.EngineTickPropagatesToActorAndComponent` | 프레임 Tick이 World 계층을 따라 한 번씩 전달되는지 확인하기 위해 |
| `EngineLifecycle.SpawnDuringTickStartsNextTick` | 순회 중 생성된 Actor가 같은 프레임에 중복 실행되지 않도록 보장하기 위해 |
| `EngineLifecycle.DestroyDuringTickLeavesTraversalAndFlushesHierarchy` | 순회 중 파괴된 Actor가 즉시 제외되고 프레임 말에 자식까지 해제되는지 확인하기 위해 |
| `EngineLifecycle.DestroyComponentInvalidatesBeforeFlushAndFreesAfterFlush` | 논리적 제거와 실제 메모리 해제 시점이 구분되는지 확인하기 위해 |
| `EngineLifecycle.UnregisterKeepsWorldWhileOwnerIsPendingDestroy` | Owner 파괴 중에도 `OnUnregister`가 등록했던 World를 사용할 수 있도록 보장하기 위해 |
| `EngineLifecycle.UnregisterKeepsWorldWhileWorldIsPendingDestroy` | World 연쇄 파괴 중에도 Component 정리가 등록 World 문맥에서 실행되는지 확인하기 위해 |
| `EngineLifecycle.CascadeDestroyWaitsForChildren` | 부모 UObject가 자식 계층보다 먼저 해제되지 않도록 보장하기 위해 |
| `EngineLifecycle.BeginDestroyedIsSetBeforeBeginDestroyCall` | `BeginDestroy` 실행 중 객체 상태가 `BeginDestroyed`라는 순서를 고정하기 위해 |
| `EngineLifecycle.ActorGetWorldIsNullWhenWorldIsPendingDestroy` | World가 파괴 대기에 들어가면 `AActor::GetWorld()`가 `nullptr`이 되는 규칙을 고정하기 위해 |
| `EngineLifecycle.PendingDestroyWorldRejectsSpawnAndBeginPlay` | 파괴 중 World에서 `SpawnActor`와 `BeginPlay`가 거부되는지 확인하기 위해 |
| `EngineLifecycle.SpawnAfterWorldDestroyRequestIsRejected` | 파괴 요청 뒤 Flush 전의 World에 Actor가 생기지 않고 World가 정상 해제되는지 확인하기 위해 |

## SceneComponent

SceneComponent의 Root 선택, 부착 제약과 Transform·Bounds 전파를 검증한다.

| 검증 항목 | 이유 |
|---|---|
| `SceneComponent.FirstSceneComponentBecomesRoot` | Actor가 최초 공간 Component를 안정적으로 Root로 선택하는지 확인하기 위해 |
| `SceneComponent.RejectsCrossOwnerAttachment` | 서로 다른 Actor의 Component 계층이 섞이지 않도록 보장하기 위해 |
| `SceneComponent.RejectsAttachmentCycle` | 부모·자식 순환으로 Transform 갱신이 재귀하는 상황을 방지하기 위해 |
| `SceneComponent.PropagatesParentTransform` | `Local * ParentWorld` 변환 규칙이 자식 World Transform에 적용되는지 확인하기 위해 |
| `SceneComponent.UpdatesWorldBounds` | Local Bounds가 Component World Transform을 따라 갱신되는지 확인하기 위해 |
| `SceneComponent.DestroyDetachesChildren` | 부모 파괴 뒤 자식에 유효하지 않은 부착 Handle이 남지 않도록 보장하기 위해 |

## RenderScene

PrimitiveComponent와 FScene 사이의 Proxy 동기화 및 Scene Handle 수명을 검증한다.

| 검증 항목 | 이유 |
|---|---|
| `RenderScene.RegistersPrimitiveProxy` | 등록된 Primitive가 FScene 소유 Proxy와 Handle을 생성하는지 확인하기 위해 |
| `RenderScene.ExposesReadOnlyProxyAccess` | Renderer 소비 경로에서 Proxy 변경 권한이 노출되지 않도록 보장하기 위해 |
| `RenderScene.PropagatesFlags` | Visibility와 Cast Shadow 변경이 Proxy에 동기 반영되는지 확인하기 위해 |
| `RenderScene.PropagatesTransformAndBounds` | Component의 World Transform과 Bounds 변경이 Proxy에 동기 반영되는지 확인하기 위해 |
| `RenderScene.RemoveInvalidatesHandle` | Proxy 제거 직후 기존 Scene Handle이 무효가 되는지 확인하기 위해 |
| `RenderScene.ReusedSlotChangesGeneration` | 재사용된 Scene 슬롯을 이전 Handle이 새 Proxy로 해석하지 않도록 보장하기 위해 |
| `RenderScene.InvalidHandleCannotUpdateOrRemove` | 만료된 Handle을 통한 갱신과 중복 제거가 Scene 상태를 변경하지 않도록 보장하기 위해 |
| `RenderScene.ActorDestroyRemovesProxy` | Actor 직접 파괴 경로에서도 Component Proxy가 Scene에 남지 않도록 보장하기 위해 |
| `RenderScene.WorldDestroyRemovesProxy` | World 연쇄 파괴가 Scene 소멸 전에 등록된 Proxy를 해제하는지 확인하기 위해 |
| `RenderScene.MeshPassPipelineRegistersOpaquePass` | MeshPassPipeline이 현재 Opaque Pass를 실행 목록에 보유하는지 확인하기 위해 |
| `RenderScene.TriangleProxySubmitsOpaqueMeshBatch` | Triangle Proxy가 Opaque Pass에서 처리 가능한 Geometry와 Material 정보를 MeshBatch로 제출하는지 확인하기 위해 |
| `RenderScene.VisibilitySkipsBatchWithoutRemovingProxy` | 보이지 않는 Primitive가 Scene에서 제거되지 않은 채 해당 프레임의 MeshBatch 수집에서만 제외되는지 확인하기 위해 |
| `RenderScene.FrustumClassifiesBoxes` | Frustum의 여섯 평면(Left·Right·Bottom·Top·Near·Far)이 각각 바깥 상자를 걸러내고, 경계를 걸친 상자·평면을 가로지르는 상자·절두체를 감싼 상자는 통과시키는지 확인하기 위해 |
| `RenderScene.FrustumBoundaryIsInclusive` | 경계 위의 점·상자는 안쪽, 경계 바로 밖은 바깥으로 판정해 화면 가장자리 Primitive가 깜빡이며 사라지지 않도록 보장하기 위해 |
| `RenderScene.FrustumRespectsAspectRatio` | Projection의 Aspect가 수평 한계에만 반영되고 수직 한계는 바뀌지 않는지 확인하기 위해 |
| `RenderScene.FrustumSkipsOffscreenBatchWithoutRemovingProxy` | 화면 밖·Invisible Proxy만 MeshBatch 수집에서 제외되고 Scene에는 남으며, 다른 View에서는 같은 Proxy가 다시 수집되는지 확인하기 위해 |

## HeaderGenerator

UObject 메타데이터 생성기가 지원하는 선언을 생성하고 지원하지 않는 선언을 거부하는지 검증한다.

| 검증 항목 | 이유 |
|---|---|
| `JisooHeaderGenerator` | Class 메타데이터와 생성자 전달 코드를 생성하고 templated `UCLASS`를 명시적으로 거부하는지 확인하기 위해 |

## Viewport

Viewport 출력 표면, Client 호출 경계와 Editor Layout의 초기 확장 계약을 검증한다.

| 검증 항목 | 이유 |
|---|---|
| `Viewport.DrawForwardsToAssociatedClient` | FViewport가 렌더 정책을 소유하지 않고 연결된 Client의 Draw 진입점을 정확히 호출하는지 확인하기 위해 |
| `Viewport.SceneViewFamilyOwnsFrameViews` | Renderer 요청이 Scene, RenderTarget Handle과 프레임별 SceneView 목록을 값으로 함께 보관하는지 확인하기 위해 |
| `Viewport.RejectsMissingRenderTarget` | 유효한 Target Handle이 없는 Viewport가 암묵적인 기본 BackBuffer로 렌더되지 않도록 보장하기 위해 |
| `Viewport.EditorLayoutStartsWithSingleVisibleSlot` | 초기에는 Slot 0만 생성하면서 최대 네 Slot의 Layout 구조, Single 표시 계약과 초기 Active Viewport를 함께 유지하는지 확인하기 위해 |
| `Viewport.EditorCameraMovesWithHeldKeys` | Editor 카메라 이동이 지속 키 상태, cm/s 속도와 DeltaSeconds를 함께 반영하는지 확인하기 위해 |
| `Viewport.EditorCameraRotatesWhileRightMouseHeld` | 우클릭 중 Pointer Delta만 Editor 카메라의 Yaw·Pitch로 해석하는지 확인하기 위해 |
| `Viewport.EditorCameraWheelStepsSpeedWhileRightMouseHeld` | 우클릭 중 휠 한 칸이 현재 속도의 10%를 올리거나 내리고(여러 칸은 반복 적용), 바뀐 속도가 이동에 쓰이는지 확인하기 위해 |
| `Viewport.EditorCameraSpeedIsClamped` | 휠과 직접 지정(툴바 경로) 모두 속도가 상·하한 안에 머물고 NaN이 속도를 오염시키지 않도록 보장하기 위해 |
| `Viewport.EditorCameraIgnoresWheelWithoutRightMouse` | 우클릭 없는 휠이 속도를 바꾸거나 카메라를 앞뒤로 옮기지(dolly) 않도록 보장하기 위해 |
| `Viewport.RoutedWheelReachesEditorCamera` | Routing과 `FInputRouter`를 거친 휠이 Capture 중인 Editor Client에 한 번 전달되고, Image 밖(툴바)에서 누른 우클릭은 카메라 조작이 되지 않는지 확인하기 위해 |
| `Viewport.CameraRotationAffectsViewMatrix` | +X Forward, +Y Right, +Z Up 규칙에 맞게 카메라 회전이 ViewMatrix 축을 변경하는지 확인하기 위해 |
| `Viewport.InputRoutingMaintainsActiveHoverAndCapturePolicy` | 두 Viewport 사이에서 Click이 Active와 Capture를 정하고 Drag·Release 동안 Capture를 유지하며 ImGui Keyboard 점유를 존중하는지 확인하기 위해 |
| `Viewport.InputRoutingDropsCaptureWhenViewportDisappears` | Capture된 Viewport가 닫히거나 Region에서 사라졌을 때 만료된 Client 대신 현재 Hover 대상을 선택하는지 확인하기 위해 |

### 수동 확인: E10 카메라 속도와 툴바 (자동화하지 않음)

ImGui 배치와 조작감은 화면에서만 알 수 있다. `JisooGame\RunEditor.bat`로 실행한다.

1. Viewport 위쪽에 `Camera Speed` 줄이 있고 화면 이미지가 그 아래에서 잘리거나 스크롤되지 않는지 확인한다.
2. 우클릭을 누른 채 휠을 올리고 내려 표시값과 WASD 속도가 함께 바뀌는지, 우클릭 없이 휠을 돌리면 아무 변화가 없는지 확인한다.
3. 슬라이더를 드래그하거나 Ctrl+클릭해 값을 입력해도 카메라가 회전·이동하지 않는지 확인한다.
4. 창 크기를 바꾼 뒤에도 이미지 비율이 유지되는지 확인한다.

## Renderer

Renderer의 GPU Target 수명과 프레임 마지막 Overlay 계약을 실제 D3D12 Device와 숨겨진 Window로 검증한다.

| 검증 항목 | 이유 |
|---|---|
| `Renderer.RenderTargetHandleRejectsReleasedGeneration` | Texture Target 해제 뒤 Slot을 재사용해도 Generation이 다른 이전 Handle로 새 자원과 SRV를 해석하지 못하도록 보장하기 위해 |
| `Renderer.EndFrameRecordsFinalOverlayBeforePresent` | Scene 렌더 뒤의 선택적 UI Overlay가 임의 중간 Pass가 아니라 EndFrame 내부의 마지막 기록 단계로 실행되는지 확인하기 위해 |
| `Renderer.TargetSlotOwnsDepthUntilRelease` | Main·off-screen Target이 Color와 같은 크기의 D32 Depth를 소유하고, 사용 직후 해제해도 Renderer가 Depth 참조를 반환하며, 이전 Generation이 재사용 Slot의 새 Depth를 해석하지 못하도록 보장하기 위해 |
| `Renderer.TargetResizeRecreatesDepthWithHandle` | Texture Target Resize가 Handle을 유지한 채 Depth를 새 크기로 교체하고(같은 크기는 유지, 0 크기는 거부), SwapChain Resize가 Main Depth도 함께 교체해 Color·Depth 크기가 어긋나지 않는지 확인하기 위해 |
| `Renderer.DepthTestOccludesRegardlessOfDrawOrder` | 서로 다른 깊이의 두 삼각형을 반대 순서로 그린 두 Target을 Readback해 가까운 쪽이 항상 보이고, 다음 Frame에 Depth가 다시 Clear되는지 확인하기 위해. Depth Test가 꺼지면 실패함을 확인했다 |
| `Renderer.OpaquePassCullsBackFaces` | Opaque PSO가 화면 기준 시계 방향 삼각형은 그리고 반시계 방향(뒷면)은 Back Cull로 그리지 않는지 Readback으로 확인하기 위해 |

| `Renderer.DynamicUploadSpansPagesAndDedicatedPage` | 정점 합계가 기본 Upload page(64KB)를 넘는 장면과 단일 Batch가 기본 page보다 큰 장면을 Frame Slot 수보다 많이 렌더한 뒤 Readback해, 다음 page로 넘어간 Batch와 전용 page 끝에 둔 삼각형이 모두 그려지는지 확인하기 위해. page 초과를 할당 실패로 바꾸면 이 테스트가 실패함을 확인했다 |

Depth 관련 세 테스트와 Upload page 테스트는 Debug Layer가 켜진 구성(Debug)에서 `ID3D12InfoQueue`의 오류·경고가 하나라도 있으면 실패한다. Release처럼 Debug Layer가 없으면 이 검사만 건너뛴다. Fence 대기 없이 자원을 해제하는 회귀는 GPU가 아직 실행 중일 때만 Debug Layer가 잡으므로, 작은 테스트 작업에서는 항상 재현되지 않는다.

## UploadPageAllocator

Dynamic Upload page 규칙을 Device 없이 검증한다. page 메모리 대신 생성·해제 기록만 남기는 가짜 backing을 주입하고, Fence 완료 값을 직접 넣어 Slot Fence 대기가 빠진 상황을 재현한다. 실제 Upload Heap 주소 변환과 렌더 결과는 `Renderer.DynamicUploadSpansPagesAndDedicatedPage`가 맡는다.

| 검증 항목 | 이유 |
|---|---|
| `UploadPageAllocator.SubAllocatesLinearlyWithAlignment` | 같은 page 안에서 요청이 Alignment로 올림한 위치에 이어서 할당되고 page를 첫 요청에서만 만드는지 확인하기 위해 |
| `UploadPageAllocator.OverflowMovesToNewPage` | 남은 공간이 부족하면 실패하지 않고 새 page의 시작에서 할당한 뒤 그 page에 이어 쓰는지 확인하기 위해 |
| `UploadPageAllocator.LargeRequestUsesDedicatedPage` | 기본 page보다 큰 요청이 요청 크기의 전용 page를 받고, 기본 page의 남은 공간은 계속 쓰이며, 전용 page는 Fence 완료 뒤에만 해제되는지 확인하기 위해 |
| `UploadPageAllocator.PageIsNotReusedBeforeFenceCompletes` | 완료 값이 Retire 값보다 작은 채로 다음 프레임이 시작돼도(Fence 대기 누락) GPU가 아직 읽을 수 있는 page를 재사용하지 않고 새 page를 쓰는지 확인하기 위해. 완료 값 비교를 빼면 실패함을 확인했다 |
| `UploadPageAllocator.RetireStartsNewPageWithinFrame` | Retire 뒤 같은 프레임의 할당이 제출된 page의 남은 공간에 이어 쓰지 않는지 확인하기 위해 |
| `UploadPageAllocator.UnsubmittedFramePagesAreReclaimed` | 제출 실패로 Retire 없이 다음 프레임이 시작될 때 page가 영구히 묶이지 않고 회수되는지 확인하기 위해 |
| `UploadPageAllocator.FailureIsReportedNotHidden` | 잘못된 요청과 page 생성 실패가 원인과 누적 횟수로 보고되어 진단 로그에 드러나고, 생성이 다시 가능해지면 할당이 재개되는지 확인하기 위해 |
| `UploadPageAllocator.ShutdownReleasesEveryPage` | 종료 시 Retire 상태를 포함한 모든 page 메모리가 해제되는지 확인하기 위해 |

## FrameTimer

시계를 주입하는 순수 시간 계산(Delta 산출·clamp·남은 대기 시간)을 검증한다. 실제 Waitable Timer 대기는 자동 테스트하지 않는다.

| 검증 항목 | 이유 |
|---|---|
| `FrameTimer.FirstAdvanceReturnsZeroThenElapsedTime` | 기준 시각이 없는 첫 프레임에 임의의 큰 Delta가 생기지 않고 이후에는 경과 시간을 반환하는지 확인하기 위해 |
| `FrameTimer.LargeHitchIsClampedToMaximum` | 큰 hitch가 상한으로 잘리고 다음 프레임에 보상되지 않아 Gameplay로 그대로 전달되지 않도록 보장하기 위해 |
| `FrameTimer.ResetAfterMinimizeAvoidsJump` | 최소화·Resize 뒤 복귀 시 정지 시간이 Delta로 새어 Gameplay가 점프하지 않도록 보장하기 위해 |
| `FrameTimer.NonMonotonicTimeNeverProducesNegativeDelta` | 시각이 거꾸로 입력돼도 Delta가 음수가 되어 시뮬레이션이 역행하지 않도록 보장하기 위해 |
| `FrameTimer.RemainingTimeUntilNextFrame` | deadline까지 남은 시간만 대기하고 간격을 넘겼거나 제한이 없으면 대기하지 않는지 확인하기 위해 |

## FrameStats

화면에 표시할 프레임 통계 계산(`Runtime/Core/Time/FrameStats.h`)을 시각 주입으로 검증한다. 오버레이 배치와 실제 창 제목 갱신은 자동 테스트하지 않는다.

| 검증 항목 | 이유 |
|---|---|
| `FrameStats.ComputesFpsAverageAndMax` | FPS·평균·최대 ms가 구간의 프레임 수와 실제 간격에서 계산되는지 확인하기 위해 |
| `FrameStats.WindowBoundaryPublishesAndRestarts` | 약 0.25초 경계에서만 값을 갱신하고 다음 구간에 이전 값이 섞이지 않는지 확인하기 위해 |
| `FrameStats.IgnoresZeroAndNegativeIntervals` | 0·음수 간격이 0 나눗셈이나 잘못된 프레임 수를 만들지 않도록 보장하기 위해 |
| `FrameStats.PreservesIntervalsLongerThanGameplayClamp` | Gameplay Delta 상한(0.1초)이 통계에 적용되어 hitch가 숨지 않도록 보장하기 위해 |
| `FrameStats.ResetExcludesStallAndKeepsSnapshot` | Resize·최소화 정지 시간이 통계에 새지 않고 표시 중인 값은 유지되는지 확인하기 위해 |
| `FrameStats.FormatsWindowTitle` | Game 창 제목 문자열 형식을 고정하기 위해 |
| `FrameStats.OnlyEditorConsumesStats` | Game은 창 제목 표시로 넘기고 Editor는 직접 표시해 제목을 바꾸지 않는 분기를 고정하기 위해 |

## WorldOutlinerActions

World Outliner가 호출하는 Actor 생성·삭제 함수(`Editor/UI/WorldOutlinerActions`)를 ImGui 없이 검증한다. 버튼·입력 위젯 자체는 자동 테스트하지 않는다.

| 검증 항목 | 이유 |
|---|---|
| `WorldOutlinerActions.SpawnCreatesActorProxyLocationAndColor` | 생성한 Actor가 World와 Render Scene Proxy에 나타나고 지정한 위치·색이 MeshBatch까지 전달되는지 확인하기 위해 |
| `WorldOutlinerActions.TwoTrianglesKeepIndependentColorAndDepth` | 색·깊이가 다른 삼각형 둘이 서로의 색·위치를 덮어쓰지 않는지 확인해 T06 가림 수동 확인의 전제를 보장하기 위해 |
| `WorldOutlinerActions.DestroyRemovesActorAndProxy` | 삭제가 해당 Actor와 Proxy만 제거하고 중복·null 삭제는 실패하는지 확인하기 위해 |
| `WorldOutlinerActions.SetColorAfterRegistrationReplacesProxy` | 등록된 Component의 색 변경이 Proxy 재생성으로 반영되고 Proxy가 중복되지 않으며 위치가 유지되는지 확인하기 위해 |
| `WorldOutlinerActions.InvalidWorldFails` | World가 없는 호출이 크래시 없이 실패하는지 확인하기 위해 |

### 수동 확인: T06 가림 재검증 (자동화하지 않음)

Depth 결과는 실제 화면 픽셀로만 확인할 수 있어 사람이 본다. `JisooGame\RunEditor.bat`로 실행한다.

1. World Outliner의 Location을 `(200, 0, 0)`, Color를 빨강으로 두고 `Spawn Triangle`을 누른다(가까운 쪽).
2. Location을 `(400, 0, 0)`, Color를 파랑으로 바꿔 `Spawn Triangle`을 누른다(먼 쪽). 기본 주황 삼각형은 `(300, 0, 0)`에 있다.
3. 카메라를 +X 방향(삼각형 평면 정면)에서 보이게 하고, 세 삼각형이 겹쳐 보일 때 X가 작은 쪽(카메라에 가까운 쪽)이 항상 앞에 보이는지 확인한다. 생성 순서(빨강→파랑)와 무관하게 빨강이 파랑을 가려야 한다.
4. 생성 순서를 바꿔 반복한다. 두 Actor를 `Destroy Selected`로 지우고 먼 쪽(파랑, X=400)을 먼저, 가까운 쪽(빨강, X=200)을 나중에 만든다. 결과가 같아야 한다.
5. 삭제 확인: 목록에서 Actor를 선택하고 `Destroy Selected`를 누르면 목록과 화면에서 사라진다.

## EditorSelection

Editor 공용 선택(`Editor/Engine/EditorSelection`)을 ImGui 없이 검증한다. 여러 Panel이 같은 선택을 읽으므로 상태 계약을 고정한다.

| 검증 항목 | 이유 |
|---|---|
| `EditorSelection.SelectReplacesAndClears` | 선택·교체·해제(nullptr 선택 포함)가 항상 Actor 하나 또는 빈 상태가 되고 빈 선택이 nullptr을 선택으로 보지 않는지 확인하기 위해 |
| `EditorSelection.DestroyedActorReadsAsEmpty` | 파괴 대기와 메모리 해제 뒤 선택이 자동으로 비고 이후 생성한 Actor가 선택을 이어받지 않도록 보장하기 위해 |

### 수동 확인: E01 Outliner 선택 (자동화하지 않음)

`JisooGame\RunEditor.bat`로 실행한다.

1. World Outliner에서 Actor를 클릭하면 강조되고, 다른 Actor를 클릭하면 강조가 옮겨간다.
2. `Spawn Triangle`로 만든 Actor가 바로 선택된다.
3. `Destroy Selected`로 지우면 선택이 비고 버튼이 비활성화된다.
4. World Outliner를 닫고 Window 메뉴로 다시 열면 선택은 유지되고 검색어는 비워진다.

## Input

플랫폼 이벤트의 프레임 상태화와 Keyboard·Pointer 입력 대상 분리 계약을 검증한다.

| 검증 항목 | 이유 |
|---|---|
| `Input.EngineBuildsRouteContextBeforeRoutingCurrentFrame` | Engine Tick이 확정된 현재 입력으로 Route Context를 만든 뒤 같은 단계에서 즉시 라우팅해 준비·라우팅 호출 순서가 분리되지 않도록 보장하기 위해 |
| `Input.FramePreservesHeldStateAndResetsTransitions` | Down 상태는 유지하면서 Pressed·Released와 Pointer·Wheel Delta가 한 프레임에만 남는지 확인하기 위해 |
| `Input.FocusLossReleasesHeldKeys` | Window Focus를 잃었을 때 고착된 Keyboard·Pointer 입력이 남지 않도록 보장하기 위해 |
| `Input.FrameCollectsTextInputForOneTick` | WM_CHAR에서 변환한 UTF-16 입력이 순서를 유지하면서 해당 Tick에만 ImGui 같은 UI 소비자에게 제공되는지 확인하기 위해 |
| `Input.RouterSeparatesKeyboardAndPointerTargets` | UI와 다중 Viewport 확장 시 서로 다른 Keyboard·Pointer 대상에 허용된 채널만 전달되는지 확인하기 위해 |
| `Input.RouterCallsSharedTargetOnce` | 하나의 ViewportClient가 두 채널을 모두 소유할 때 같은 프레임 입력을 중복 처리하지 않도록 보장하기 위해 |
| `Input.RouterTransformsPointerIntoTargetPixels` | Window 좌표와 Delta가 선택된 Viewport Region의 원점·배율을 따라 RenderTarget pixel 좌표로 변환되는지 확인하기 위해 |
