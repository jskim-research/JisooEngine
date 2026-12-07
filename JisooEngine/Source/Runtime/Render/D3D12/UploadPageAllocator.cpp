#include "Runtime/Render/D3D12/UploadPageAllocator.h"

#include <utility>

FUploadPageAllocator::~FUploadPageAllocator()
{
    Shutdown();
}

bool FUploadPageAllocator::Initialize(
    std::size_t InDefaultPageSize,
    FCreatePageFunction CreatePage,
    FReleasePageFunction ReleasePage)
{
    if (InDefaultPageSize == 0 || !CreatePage || !ReleasePage)
    {
        return false;
    }

    Shutdown();
    DefaultPageSize = InDefaultPageSize;
    CreatePageFunction = std::move(CreatePage);
    ReleasePageFunction = std::move(ReleasePage);
    return true;
}

void FUploadPageAllocator::Shutdown()
{
    for (std::uint32_t PageIndex = 0; PageIndex < Pages.size(); ++PageIndex)
    {
        if (Pages[PageIndex].State != EPageState::Released && ReleasePageFunction)
        {
            ReleasePageFunction(PageIndex);
        }
    }

    Pages.clear();
    CreatePageFunction = nullptr;
    ReleasePageFunction = nullptr;
    DefaultPageSize = 0;
    CurrentPageIndex = FUploadPageAllocation::InvalidPageIndex;
    CurrentOffset = 0;
    FailedAllocationCount = 0;
    LastFailure = EUploadAllocationFailure::None;
}

void FUploadPageAllocator::BeginFrame(std::uint64_t CompletedFenceValue)
{
    for (std::uint32_t PageIndex = 0; PageIndex < Pages.size(); ++PageIndex)
    {
        const FPage& Page = Pages[PageIndex];
        // InFrame page가 남아 있으면 직전 프레임은 Retire(Signal)까지 가지 못했으므로 GPU가 참조하지 않는다.
        const bool bCompleted =
            Page.State == EPageState::Retired && Page.RetireFenceValue <= CompletedFenceValue;
        if (bCompleted || Page.State == EPageState::InFrame)
        {
            ReclaimPage(PageIndex);
        }
    }

    CurrentPageIndex = FUploadPageAllocation::InvalidPageIndex;
    CurrentOffset = 0;
}

FUploadPageAllocation FUploadPageAllocator::Allocate(
    std::size_t SizeInBytes,
    std::size_t Alignment)
{
    if (DefaultPageSize == 0 || SizeInBytes == 0 || Alignment == 0 ||
        (Alignment & (Alignment - 1)) != 0 || Alignment > PageBaseAlignment)
    {
        return Fail(EUploadAllocationFailure::InvalidRequest);
    }

    if (SizeInBytes > DefaultPageSize)
    {
        // 전용 page를 현재 page로 삼지 않아 기본 page의 남은 공간을 다음 작은 요청이 계속 쓴다.
        const std::uint32_t DedicatedPageIndex = AcquirePage(SizeInBytes, true);
        if (DedicatedPageIndex == FUploadPageAllocation::InvalidPageIndex)
        {
            return Fail(EUploadAllocationFailure::PageCreationFailed);
        }
        return {DedicatedPageIndex, 0, SizeInBytes};
    }

    if (CurrentPageIndex != FUploadPageAllocation::InvalidPageIndex)
    {
        const std::size_t AlignedOffset = (CurrentOffset + Alignment - 1) & ~(Alignment - 1);
        if (AlignedOffset <= DefaultPageSize && SizeInBytes <= DefaultPageSize - AlignedOffset)
        {
            CurrentOffset = AlignedOffset + SizeInBytes;
            return {CurrentPageIndex, AlignedOffset, SizeInBytes};
        }
    }

    const std::uint32_t NewPageIndex = AcquirePage(DefaultPageSize, false);
    if (NewPageIndex == FUploadPageAllocation::InvalidPageIndex)
    {
        return Fail(EUploadAllocationFailure::PageCreationFailed);
    }

    CurrentPageIndex = NewPageIndex;
    CurrentOffset = SizeInBytes;
    return {NewPageIndex, 0, SizeInBytes};
}

void FUploadPageAllocator::Retire(std::uint64_t FenceValue)
{
    for (FPage& Page : Pages)
    {
        if (Page.State == EPageState::InFrame)
        {
            Page.State = EPageState::Retired;
            Page.RetireFenceValue = FenceValue;
        }
    }

    CurrentPageIndex = FUploadPageAllocation::InvalidPageIndex;
    CurrentOffset = 0;
}

std::size_t FUploadPageAllocator::GetPageCount() const noexcept
{
    std::size_t Count = 0;
    for (const FPage& Page : Pages)
    {
        Count += Page.State != EPageState::Released ? 1 : 0;
    }
    return Count;
}

std::size_t FUploadPageAllocator::GetDedicatedPageCount() const noexcept
{
    std::size_t Count = 0;
    for (const FPage& Page : Pages)
    {
        Count += Page.State != EPageState::Released && Page.bDedicated ? 1 : 0;
    }
    return Count;
}

std::size_t FUploadPageAllocator::GetFailedAllocationCount() const noexcept
{
    return FailedAllocationCount;
}

EUploadAllocationFailure FUploadPageAllocator::GetLastFailure() const noexcept
{
    return LastFailure;
}

std::size_t FUploadPageAllocator::GetDefaultPageSize() const noexcept
{
    return DefaultPageSize;
}

std::uint32_t FUploadPageAllocator::AcquirePage(std::size_t SizeInBytes, bool bDedicated)
{
    if (!bDedicated)
    {
        for (std::uint32_t PageIndex = 0; PageIndex < Pages.size(); ++PageIndex)
        {
            FPage& Page = Pages[PageIndex];
            if (Page.State == EPageState::Available && !Page.bDedicated)
            {
                Page.State = EPageState::InFrame;
                return PageIndex;
            }
        }
    }

    std::uint32_t PageIndex = 0;
    while (PageIndex < Pages.size() && Pages[PageIndex].State != EPageState::Released)
    {
        ++PageIndex;
    }
    if (PageIndex == FUploadPageAllocation::InvalidPageIndex ||
        !CreatePageFunction(PageIndex, SizeInBytes))
    {
        return FUploadPageAllocation::InvalidPageIndex;
    }

    if (PageIndex == Pages.size())
    {
        Pages.emplace_back();
    }

    FPage& Page = Pages[PageIndex];
    Page.SizeInBytes = SizeInBytes;
    Page.RetireFenceValue = 0;
    Page.State = EPageState::InFrame;
    Page.bDedicated = bDedicated;
    return PageIndex;
}

void FUploadPageAllocator::ReclaimPage(std::uint32_t PageIndex)
{
    FPage& Page = Pages[PageIndex];
    if (!Page.bDedicated)
    {
        Page.State = EPageState::Available;
        return;
    }

    // 전용 page는 요청마다 크기가 달라 재사용하기 어렵고 크기가 클 수 있으므로 보관하지 않는다.
    ReleasePageFunction(PageIndex);
    Page = {};
}

FUploadPageAllocation FUploadPageAllocator::Fail(EUploadAllocationFailure Failure)
{
    ++FailedAllocationCount;
    LastFailure = Failure;
    return {};
}
