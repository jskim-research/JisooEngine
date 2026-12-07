#pragma once

#include "Runtime/Platform/WindowEvent.h"

#include <Windows.h>

#include <cstdint>

class IInputEventSink;

/**
 * Win32 Window Class와 Window Handle을 소유하고 현재 Thread의 Message를 처리한다.
 * 생성한 Window가 파괴되면 Native Handle을 무효화하며 입력 Sink는 소유하지 않는다.
 */
class FWindowsWindow
{
public:
    FWindowsWindow() = default;
    ~FWindowsWindow();

    FWindowsWindow(const FWindowsWindow&) = delete;
    FWindowsWindow& operator=(const FWindowsWindow&) = delete;

    /**
     * 요청한 Client Area 크기로 Win32 Window를 생성하고 화면에 표시한다.
     *
     * @param Title Window Title로 사용할 null-terminated 문자열
     * @param ClientWidth Client Area의 pixel 너비
     * @param ClientHeight Client Area의 pixel 높이
     * @return Window 생성에 성공하면 true, 실패하면 false
     */
    bool Initialize(const wchar_t* Title, std::uint32_t ClientWidth, std::uint32_t ClientHeight);

    /**
     * 현재 Thread의 대기 중인 Window Message를 모두 처리한다.
     *
     * @return 실행을 계속할 수 있으면 true, WM_QUIT을 받았거나 Window가 파괴되었으면 false
     */
    bool ProcessMessages();
    void Shutdown();

    /** null-terminated 문자열로 Window 제목을 바꾼다. Window가 없으면 아무것도 하지 않는다. */
    void SetTitle(const wchar_t* Title) noexcept;

    /** Sink는 Window보다 오래 살아야 하며, 해제 전 nullptr로 연결을 끊어야 한다. */
    void SetInputEventSink(IInputEventSink* InInputEventSink) noexcept;

    /** 대기 중인 최신 Client Area 크기 변경을 반환하고 소비한다. */
    bool ConsumeResizeEvent(FWindowResizeEvent& OutEvent) noexcept;

    HWND GetNativeHandle() const noexcept;

private:
    static LRESULT CALLBACK WindowProcedure(HWND WindowHandle, UINT Message, WPARAM WParam, LPARAM LParam);

    HINSTANCE InstanceHandle = nullptr;
    HWND WindowHandle = nullptr;
    ATOM WindowClassAtom = 0;
    IInputEventSink* InputEventSink = nullptr;
    std::int32_t LastPointerX = 0;
    std::int32_t LastPointerY = 0;
    bool bHasPointerPosition = false;
    FWindowResizeEvent PendingResizeEvent;
    bool bHasPendingResizeEvent = false;
};
