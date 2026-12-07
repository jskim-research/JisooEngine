#include "Framework/TestRunner.h"

#include "Runtime/Render/D3D12/UploadPageAllocator.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace
{
constexpr std::size_t TestPageSize = 256;

/** page 메모리 대신 생성·해제 기록만 남기는 가짜 backing이다. */
struct FFakePageBacking
{
    std::vector<std::size_t> LivePageSizes;
    std::vector<std::uint32_t> ReleasedPages;
    std::size_t CreateCount = 0;
    bool bFailCreation = false;

    bool Create(std::uint32_t PageIndex, std::size_t SizeInBytes)
    {
        if (bFailCreation)
        {
            return false;
        }
        if (PageIndex >= LivePageSizes.size())
        {
            LivePageSizes.resize(PageIndex + 1, 0);
        }
        LivePageSizes[PageIndex] = SizeInBytes;
        ++CreateCount;
        return true;
    }

    void Release(std::uint32_t PageIndex)
    {
        LivePageSizes[PageIndex] = 0;
        ReleasedPages.push_back(PageIndex);
    }

    [[nodiscard]] std::size_t CountLivePages() const
    {
        std::size_t Count = 0;
        for (std::size_t Size : LivePageSizes)
        {
            Count += Size != 0 ? 1 : 0;
        }
        return Count;
    }
};

bool InitializeWithFake(FUploadPageAllocator& Allocator, FFakePageBacking& Backing)
{
    return Allocator.Initialize(
        TestPageSize,
        [&Backing](std::uint32_t PageIndex, std::size_t SizeInBytes)
        {
            return Backing.Create(PageIndex, SizeInBytes);
        },
        [&Backing](std::uint32_t PageIndex)
        {
            Backing.Release(PageIndex);
        });
}
}

void RegisterUploadPageAllocatorTests(FTestRunner& Runner)
{
    Runner.Add(
        "UploadPageAllocator.SubAllocatesLinearlyWithAlignment",
        [](FTestContext& Test)
        {
            FFakePageBacking Backing;
            FUploadPageAllocator Allocator;
            Test.Expect(InitializeWithFake(Allocator, Backing), "가짜 backing으로 초기화해야 한다.");
            Test.Expect(Backing.CreateCount == 0, "page는 첫 Allocate 전까지 만들지 않아야 한다.");

            Allocator.BeginFrame(0);
            const FUploadPageAllocation First = Allocator.Allocate(10, 4);
            const FUploadPageAllocation Second = Allocator.Allocate(8, 16);
            Test.Expect(First.IsValid() && First.Offset == 0, "첫 요청은 page 시작에서 할당해야 한다.");
            Test.Expect(
                Second.IsValid() && Second.PageIndex == First.PageIndex && Second.Offset == 16,
                "다음 요청은 같은 page에서 Alignment로 올림한 위치에 이어서 할당해야 한다.");
            Test.Expect(Backing.CreateCount == 1, "page 하나로 충분한 요청은 page를 하나만 만들어야 한다.");
        });

    Runner.Add(
        "UploadPageAllocator.OverflowMovesToNewPage",
        [](FTestContext& Test)
        {
            FFakePageBacking Backing;
            FUploadPageAllocator Allocator;
            (void)InitializeWithFake(Allocator, Backing);

            Allocator.BeginFrame(0);
            const FUploadPageAllocation First = Allocator.Allocate(200, 4);
            const FUploadPageAllocation Second = Allocator.Allocate(100, 4);
            const FUploadPageAllocation Third = Allocator.Allocate(56, 4);
            Test.Expect(First.IsValid() && Second.IsValid() && Third.IsValid(), "모든 요청이 성공해야 한다.");
            Test.Expect(Second.PageIndex != First.PageIndex && Second.Offset == 0, "남은 공간이 부족하면 새 page의 시작에서 할당해야 한다.");
            Test.Expect(
                Third.PageIndex == Second.PageIndex && Third.Offset == 100,
                "새 page로 넘어간 뒤 요청은 그 page에 이어서 할당해야 한다.");
            Test.Expect(Allocator.GetPageCount() == 2 && Allocator.GetDedicatedPageCount() == 0, "기본 page 두 개만 써야 한다.");
        });

    Runner.Add(
        "UploadPageAllocator.LargeRequestUsesDedicatedPage",
        [](FTestContext& Test)
        {
            FFakePageBacking Backing;
            FUploadPageAllocator Allocator;
            (void)InitializeWithFake(Allocator, Backing);

            Allocator.BeginFrame(0);
            const FUploadPageAllocation Small = Allocator.Allocate(16, 4);
            const FUploadPageAllocation Large = Allocator.Allocate(TestPageSize * 3 + 1, 4);
            const FUploadPageAllocation AfterLarge = Allocator.Allocate(16, 4);
            Test.Expect(Large.IsValid() && Large.Offset == 0, "기본 page보다 큰 요청도 실패하지 않고 전용 page 시작에서 할당해야 한다.");
            Test.Expect(
                Large.PageIndex < Backing.LivePageSizes.size() &&
                    Backing.LivePageSizes[Large.PageIndex] == TestPageSize * 3 + 1,
                "전용 page는 요청 크기로 만들어야 한다.");
            Test.Expect(
                AfterLarge.PageIndex == Small.PageIndex && AfterLarge.Offset == 16,
                "전용 page 뒤의 작은 요청은 기존 기본 page의 남은 공간을 계속 써야 한다.");
            Test.Expect(Allocator.GetDedicatedPageCount() == 1, "전용 page 수를 보고해야 한다.");

            Allocator.Retire(1);
            Allocator.BeginFrame(0);
            Test.Expect(Backing.ReleasedPages.empty(), "Fence가 완료되기 전에는 전용 page를 해제하지 않아야 한다.");
            Allocator.BeginFrame(1);
            Test.Expect(
                Backing.ReleasedPages.size() == 1 && Backing.ReleasedPages[0] == Large.PageIndex,
                "Fence 완료 뒤 전용 page는 보관하지 않고 해제해야 한다.");
            Test.Expect(Allocator.GetPageCount() == 1 && Allocator.GetDedicatedPageCount() == 0, "기본 page는 재사용을 위해 남아야 한다.");
        });

    Runner.Add(
        "UploadPageAllocator.PageIsNotReusedBeforeFenceCompletes",
        [](FTestContext& Test)
        {
            FFakePageBacking Backing;
            FUploadPageAllocator Allocator;
            (void)InitializeWithFake(Allocator, Backing);

            Allocator.BeginFrame(0);
            const FUploadPageAllocation Frame1 = Allocator.Allocate(64, 4);
            Allocator.Retire(5);

            // Slot Fence 대기가 빠져 완료 값이 Retire 값보다 작은 상태로 다음 프레임이 시작된 경우이다.
            Allocator.BeginFrame(4);
            const FUploadPageAllocation Frame2 = Allocator.Allocate(64, 4);
            Test.Expect(Frame2.IsValid() && Frame2.PageIndex != Frame1.PageIndex, "완료되지 않은 Fence의 page를 재사용하지 않고 새 page를 써야 한다.");
            Test.Expect(Backing.CreateCount == 2, "미완료 page 대신 새 page를 만들어야 한다.");
            Allocator.Retire(6);

            Allocator.BeginFrame(5);
            const FUploadPageAllocation Frame3 = Allocator.Allocate(64, 4);
            Test.Expect(Frame3.PageIndex == Frame1.PageIndex && Frame3.Offset == 0, "Fence 5가 완료되면 첫 page를 처음부터 재사용해야 한다.");
            const FUploadPageAllocation Frame3Overflow = Allocator.Allocate(TestPageSize, 4);
            Test.Expect(
                Frame3Overflow.PageIndex != Frame2.PageIndex && Frame3Overflow.PageIndex != Frame1.PageIndex,
                "Fence 6이 완료되지 않았으면 두 번째 page도 재사용하지 않아야 한다.");
            Test.Expect(Backing.CreateCount == 3 && Backing.ReleasedPages.empty(), "기본 page는 해제하지 않고 필요한 만큼만 늘려야 한다.");
        });

    Runner.Add(
        "UploadPageAllocator.RetireStartsNewPageWithinFrame",
        [](FTestContext& Test)
        {
            FFakePageBacking Backing;
            FUploadPageAllocator Allocator;
            (void)InitializeWithFake(Allocator, Backing);

            Allocator.BeginFrame(0);
            const FUploadPageAllocation BeforeRetire = Allocator.Allocate(16, 4);
            Allocator.Retire(1);
            const FUploadPageAllocation AfterRetire = Allocator.Allocate(16, 4);
            Test.Expect(
                AfterRetire.IsValid() && AfterRetire.PageIndex != BeforeRetire.PageIndex,
                "Retire 뒤에는 제출된 page의 남은 공간에 이어 쓰지 않아야 한다.");
        });

    Runner.Add(
        "UploadPageAllocator.UnsubmittedFramePagesAreReclaimed",
        [](FTestContext& Test)
        {
            FFakePageBacking Backing;
            FUploadPageAllocator Allocator;
            (void)InitializeWithFake(Allocator, Backing);

            Allocator.BeginFrame(0);
            const FUploadPageAllocation Unsubmitted = Allocator.Allocate(16, 4);
            const FUploadPageAllocation UnsubmittedLarge = Allocator.Allocate(TestPageSize * 2, 4);

            // 제출 실패로 Retire 없이 다음 프레임이 시작되면 GPU가 참조하지 않으므로 바로 회수한다.
            Allocator.BeginFrame(0);
            const FUploadPageAllocation Next = Allocator.Allocate(16, 4);
            Test.Expect(Next.PageIndex == Unsubmitted.PageIndex && Next.Offset == 0, "제출되지 않은 기본 page는 바로 재사용해야 한다.");
            Test.Expect(
                Backing.ReleasedPages.size() == 1 && Backing.ReleasedPages[0] == UnsubmittedLarge.PageIndex,
                "제출되지 않은 전용 page는 바로 해제해야 한다.");
        });

    Runner.Add(
        "UploadPageAllocator.FailureIsReportedNotHidden",
        [](FTestContext& Test)
        {
            FFakePageBacking Backing;
            FUploadPageAllocator Allocator;
            Test.Expect(!Allocator.Allocate(16, 4).IsValid(), "초기화 전 할당은 실패해야 한다.");
            Test.Expect(Allocator.GetLastFailure() == EUploadAllocationFailure::InvalidRequest, "초기화 전 할당은 잘못된 요청으로 보고해야 한다.");

            (void)InitializeWithFake(Allocator, Backing);
            Allocator.BeginFrame(0);
            Test.Expect(!Allocator.Allocate(0, 4).IsValid(), "크기 0 요청은 실패해야 한다.");
            Test.Expect(!Allocator.Allocate(16, 3).IsValid(), "2의 거듭제곱이 아닌 Alignment는 실패해야 한다.");
            Test.Expect(
                !Allocator.Allocate(16, FUploadPageAllocator::PageBaseAlignment * 2).IsValid(),
                "page 시작 정렬보다 큰 Alignment는 보장할 수 없으므로 실패해야 한다.");
            Test.Expect(Allocator.GetLastFailure() == EUploadAllocationFailure::InvalidRequest, "잘못된 요청은 InvalidRequest로 보고해야 한다.");
            Test.Expect(Allocator.GetFailedAllocationCount() == 3, "실패한 요청 수를 누적해야 한다.");

            Backing.bFailCreation = true;
            Test.Expect(!Allocator.Allocate(16, 4).IsValid(), "page를 만들지 못하면 기본 크기 요청은 실패해야 한다.");
            Test.Expect(!Allocator.Allocate(TestPageSize * 2, 4).IsValid(), "page를 만들지 못하면 전용 page 요청은 실패해야 한다.");
            Test.Expect(Allocator.GetLastFailure() == EUploadAllocationFailure::PageCreationFailed, "page 생성 실패를 원인으로 보고해야 한다.");
            Test.Expect(Allocator.GetFailedAllocationCount() == 5, "page 생성 실패도 실패 수에 포함해야 한다.");
            Test.Expect(Allocator.GetPageCount() == 0, "생성에 실패한 page를 보유 page로 세지 않아야 한다.");

            Backing.bFailCreation = false;
            Test.Expect(Allocator.Allocate(16, 4).IsValid(), "생성이 다시 가능해지면 할당을 재개해야 한다.");
        });

    Runner.Add(
        "UploadPageAllocator.ShutdownReleasesEveryPage",
        [](FTestContext& Test)
        {
            FFakePageBacking Backing;
            {
                FUploadPageAllocator Allocator;
                (void)InitializeWithFake(Allocator, Backing);
                Allocator.BeginFrame(0);
                (void)Allocator.Allocate(TestPageSize, 4);
                (void)Allocator.Allocate(TestPageSize, 4);
                (void)Allocator.Allocate(TestPageSize * 2, 4);
                Allocator.Retire(1);
                Test.Expect(Backing.CountLivePages() == 3, "page 세 개가 만들어져야 한다.");
            }
            Test.Expect(Backing.CountLivePages() == 0, "Allocator 종료 시 Retire 상태를 포함한 모든 page를 해제해야 한다.");
        });
}
