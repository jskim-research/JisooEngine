#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <vector>

/** Upload 할당이 실패한 원인이다. 진단 로그와 테스트가 실패 종류를 구분하는 데 쓴다. */
enum class EUploadAllocationFailure : std::uint8_t
{
    None,
    /** 초기화 전 호출, 크기 0, 2의 거듭제곱이 아니거나 page 시작 정렬보다 큰 Alignment */
    InvalidRequest,
    /** 새 page의 backing 메모리를 만들지 못함 */
    PageCreationFailed,
};

/** page 번호와 page 시작 기준 Offset으로 표현한 sub-allocation이다. */
struct FUploadPageAllocation
{
    static constexpr std::uint32_t InvalidPageIndex = (std::numeric_limits<std::uint32_t>::max)();

    std::uint32_t PageIndex = InvalidPageIndex;
    std::size_t Offset = 0;
    std::size_t SizeInBytes = 0;

    [[nodiscard]] bool IsValid() const noexcept
    {
        return PageIndex != InvalidPageIndex && SizeInBytes > 0;
    }
};

/**
 * 프레임 동안 쓰는 Upload page의 수명과 page 안의 선형 sub-allocation을 GPU 자원 없이 계산한다.
 *
 * 한 프레임의 요청은 현재 기본 page에서 정렬을 맞춰 앞에서부터 잘라 쓰고, 남은 공간이 부족하면
 * 다른 기본 page로 넘어간다. 기본 page 크기보다 큰 단일 요청은 그 요청만 담는 전용 page를 받는다.
 * 프레임에 쓴 page는 Retire로 받은 Fence 값이 BeginFrame에 주입된 완료 값 이하가 되기 전까지
 * 다시 할당하지 않는다. 기본 page는 재사용을 위해 보관하고 전용 page는 완료 뒤 해제한다.
 *
 * page의 실제 메모리는 Initialize에 넘긴 함수로 만들고 해제하므로, 같은 규칙을 Device 없이 검증할 수 있다.
 * Single Thread 전용이다.
 */
class FUploadPageAllocator
{
public:
    /**
     * PageIndex 위치에 SizeInBytes 크기의 page 메모리를 만든다. 실패하면 false를 반환한다.
     * 해제된 PageIndex는 다시 전달될 수 있다.
     */
    using FCreatePageFunction = std::function<bool(std::uint32_t PageIndex, std::size_t SizeInBytes)>;

    /** PageIndex 위치의 page 메모리를 해제한다. GPU 사용이 끝났거나 제출되지 않은 page에만 호출된다. */
    using FReleasePageFunction = std::function<void(std::uint32_t PageIndex)>;

    /** page 시작 주소가 보장해야 하는 정렬이다. D3D12 Buffer 자원의 기본 배치 정렬(64KB)과 같다. */
    static constexpr std::size_t PageBaseAlignment = 64 * 1024;

    FUploadPageAllocator() = default;
    ~FUploadPageAllocator();

    FUploadPageAllocator(const FUploadPageAllocator&) = delete;
    FUploadPageAllocator& operator=(const FUploadPageAllocator&) = delete;

    /**
     * 기본 page 크기와 page 메모리 생성·해제 함수를 설정한다. page는 첫 Allocate에서 만든다.
     *
     * @return DefaultPageSize가 0이거나 함수가 비어 있으면 false
     */
    bool Initialize(
        std::size_t DefaultPageSize,
        FCreatePageFunction CreatePage,
        FReleasePageFunction ReleasePage);

    /**
     * 남은 page 메모리를 모두 해제한다. 호출자는 그 전에 page를 참조하는 GPU 작업을 모두 끝내야 한다.
     */
    void Shutdown();

    /**
     * 새 프레임을 시작한다. Retire된 page 중 Fence 값이 CompletedFenceValue 이하인 page만 회수한다.
     *
     * 직전 프레임이 Retire 없이 끝났다면 그 기록은 GPU에 제출되지 않은 것으로 보고 page를 바로 회수한다.
     * 제출한 프레임은 반드시 다음 BeginFrame 전에 Retire해야 한다.
     *
     * @param CompletedFenceValue Queue Fence가 실제로 완료한 값. 대기 없이 호출해도 미완료 page는 재사용되지 않는다.
     */
    void BeginFrame(std::uint64_t CompletedFenceValue);

    /**
     * Alignment에 맞춘 연속 영역을 할당한다. 결과 Offset은 page 시작 기준이다.
     *
     * @param Alignment 2의 거듭제곱이며 PageBaseAlignment 이하여야 한다.
     * @return 실패하면 빈 Allocation을 반환하고 GetLastFailure와 실패 횟수에 원인을 남긴다.
     */
    [[nodiscard]] FUploadPageAllocation Allocate(std::size_t SizeInBytes, std::size_t Alignment);

    /**
     * 이번 프레임에 쓴 page를 Queue에 Signal한 FenceValue로 보호한다.
     * 이후 같은 프레임의 Allocate는 새 page에서 시작하며, Retire된 page는 BeginFrame에서 완료가 확인될 때까지 할당하지 않는다.
     */
    void Retire(std::uint64_t FenceValue);

    /** 메모리를 가진 page 수(기본·전용 포함)이다. */
    [[nodiscard]] std::size_t GetPageCount() const noexcept;
    [[nodiscard]] std::size_t GetDedicatedPageCount() const noexcept;
    [[nodiscard]] std::size_t GetFailedAllocationCount() const noexcept;
    [[nodiscard]] EUploadAllocationFailure GetLastFailure() const noexcept;
    [[nodiscard]] std::size_t GetDefaultPageSize() const noexcept;

private:
    enum class EPageState : std::uint8_t
    {
        Released,
        Available,
        InFrame,
        Retired,
    };

    struct FPage
    {
        std::size_t SizeInBytes = 0;
        std::uint64_t RetireFenceValue = 0;
        EPageState State = EPageState::Released;
        bool bDedicated = false;
    };

    [[nodiscard]] std::uint32_t AcquirePage(std::size_t SizeInBytes, bool bDedicated);
    void ReclaimPage(std::uint32_t PageIndex);
    FUploadPageAllocation Fail(EUploadAllocationFailure Failure);

    FCreatePageFunction CreatePageFunction;
    FReleasePageFunction ReleasePageFunction;
    std::vector<FPage> Pages;
    std::size_t DefaultPageSize = 0;
    std::uint32_t CurrentPageIndex = FUploadPageAllocation::InvalidPageIndex;
    std::size_t CurrentOffset = 0;
    std::size_t FailedAllocationCount = 0;
    EUploadAllocationFailure LastFailure = EUploadAllocationFailure::None;
};
