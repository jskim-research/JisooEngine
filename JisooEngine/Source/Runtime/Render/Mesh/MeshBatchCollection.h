#pragma once

class FMeshBatchCollector;
class FScene;
struct FFrustum;

/**
 * Scene에 등록된 Visible Proxy만 순회해 현재 프레임의 MeshBatch를 수집한다.
 * 이 오버로드는 Proxy의 Visibility flag만 판정한다.
 */
void GatherVisibleMeshBatches(
    const FScene& Scene,
    FMeshBatchCollector& Collector);

/**
 * Visibility flag에 더해 Proxy World Bounds가 Frustum과 겹치는 Proxy만 수집한다.
 * 화면 밖 Proxy는 이번 수집에서만 제외되며 Scene에서 제거되지 않는다.
 */
void GatherVisibleMeshBatches(
    const FScene& Scene,
    const FFrustum& Frustum,
    FMeshBatchCollector& Collector);
