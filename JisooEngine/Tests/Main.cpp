#include "Framework/TestRunner.h"

#include <iostream>
#include <string_view>

void RegisterMathTests(FTestRunner& Runner);
void RegisterColorTests(FTestRunner& Runner);
void RegisterCoreUObjectTests(FTestRunner& Runner);
void RegisterEngineLifecycleTests(FTestRunner& Runner);
void RegisterSceneComponentTests(FTestRunner& Runner);
void RegisterRenderSceneTests(FTestRunner& Runner);
void RegisterViewportTests(FTestRunner& Runner);
void RegisterInputTests(FTestRunner& Runner);
void RegisterRendererTests(FTestRunner& Runner);
void RegisterFrameTimerTests(FTestRunner& Runner);
void RegisterFrameStatsTests(FTestRunner& Runner);
void RegisterWorldOutlinerActionsTests(FTestRunner& Runner);
void RegisterUploadPageAllocatorTests(FTestRunner& Runner);
void RegisterEditorSelectionTests(FTestRunner& Runner);
void RegisterEditorViewportGridTests(FTestRunner& Runner);
void RegisterEditorViewportFocusTests(FTestRunner& Runner);
void RegisterDetailsTransformEditorTests(FTestRunner& Runner);

int main(int ArgumentCount, char* Arguments[])
{
    std::string_view Suite;
    if (ArgumentCount == 3 && std::string_view(Arguments[1]) == "--suite")
    {
        Suite = Arguments[2];
    }
    else if (ArgumentCount != 1)
    {
        std::cerr << "사용법: JisooEngineTests [--suite <이름>]\n";
        return 1;
    }

    FTestRunner Runner;
    RegisterMathTests(Runner);
    RegisterColorTests(Runner);
    RegisterCoreUObjectTests(Runner);
    RegisterEngineLifecycleTests(Runner);
    RegisterSceneComponentTests(Runner);
    RegisterRenderSceneTests(Runner);
    RegisterViewportTests(Runner);
    RegisterInputTests(Runner);
    RegisterRendererTests(Runner);
    RegisterFrameTimerTests(Runner);
    RegisterFrameStatsTests(Runner);
    RegisterWorldOutlinerActionsTests(Runner);
    RegisterUploadPageAllocatorTests(Runner);
    RegisterEditorSelectionTests(Runner);
    RegisterEditorViewportGridTests(Runner);
    RegisterEditorViewportFocusTests(Runner);
    RegisterDetailsTransformEditorTests(Runner);
    return Runner.Run(Suite);
}
