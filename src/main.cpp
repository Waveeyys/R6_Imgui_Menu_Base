#include "menu.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#include <d3d11.h>
#include <dwmapi.h>
#include <windows.h>
#include <cstdio>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dwmapi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static ID3D11Device*           g_pd3dDevice = nullptr;
static ID3D11DeviceContext*    g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*         g_pSwapChain = nullptr;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;

static HWND    g_overlayHwnd  = nullptr;
static HWND    g_targetHwnd   = nullptr;
static bool    g_attached     = false;
static bool    g_clickthrough = false;
static wchar_t g_targetTitle[256] = L"(none)";

static const COLORREF KEY_COLOR = RGB(1, 1, 1);

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
static HWND FindNotepadWindow();
static bool KeyPressedEdge(int vk);
static void SetClickThrough(HWND hwnd, bool enable);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_SIZE:
        if (g_pd3dDevice && wParam != SIZE_MINIMIZED) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}

static bool KeyPressedEdge(int vk) {
    static bool down[256] = {};
    bool now = (GetAsyncKeyState(vk) & 0x8000) != 0;
    bool pressed = now && !down[vk];
    down[vk] = now;
    return pressed;
}

static void SetClickThrough(HWND hwnd, bool enable) {
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (enable) ex |= WS_EX_TRANSPARENT;
    else        ex &= ~WS_EX_TRANSPARENT;
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
}

static HWND FindNotepadWindow() {
    HWND h = FindWindowW(L"Notepad", nullptr);
    if (h && IsWindowVisible(h)) return h;

    struct Data { HWND found = nullptr; } data;
    EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
        auto* d = reinterpret_cast<Data*>(lParam);
        if (!IsWindowVisible(hwnd)) return TRUE;
        wchar_t title[256]{};
        GetWindowTextW(hwnd, title, 256);
        wchar_t cls[128]{};
        GetClassNameW(hwnd, cls, 128);
        if (wcscmp(cls, L"Notepad") == 0 || wcsstr(title, L"Notepad")) {
            d->found = hwnd;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&data));
    return data.found;
}

int main() {
    SetProcessDPIAware();

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);

    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L,
        GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr,
        L"ImGuiOverlay", nullptr };
    ::RegisterClassExW(&wc);

    g_overlayHwnd = ::CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED,
        wc.lpszClassName, L"Overlay",
        WS_POPUP,
        0, 0, screenW, screenH,
        nullptr, nullptr, wc.hInstance, nullptr);

    SetLayeredWindowAttributes(g_overlayHwnd, KEY_COLOR, 0, LWA_COLORKEY);

    if (!CreateDeviceD3D(g_overlayHwnd)) {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ::ShowWindow(g_overlayHwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(g_overlayHwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = "imgui.ini";

    // ---- Custom Fonts (MUST be before ImGui_ImplDX11_Init) ----
    ImFont* font_regular = nullptr;
    ImFont* font_bold = nullptr;
    const char* reg_paths[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };
    const char* bold_paths[] = {
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/arialbd.ttf"
    };
    for (auto p : reg_paths) {
        if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) {
            font_regular = io.Fonts->AddFontFromFileTTF(p, 18.0f);
            break;
        }
    }
    for (auto p : bold_paths) {
        if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) {
            font_bold = io.Fonts->AddFontFromFileTTF(p, 18.0f);
            break;
        }
    }
    if (!font_regular) font_regular = io.Fonts->AddFontDefault();
    if (!font_bold) font_bold = font_regular;
    io.FontDefault = font_regular;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 12.0f;
    style.FrameRounding = 6.0f;
    style.ChildRounding = 8.0f;
    style.TabRounding = 6.0f;
    style.GrabRounding = 6.0f;
    style.WindowPadding = ImVec2(0.0f, 0.0f);
    style.FramePadding = ImVec2(8.0f, 5.0f);
    style.ItemSpacing = ImVec2(8.0f, 8.0f);

    ImGui_ImplWin32_Init(g_overlayHwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    bool show_menu = true;
    bool done = false;
    bool streamproof_applied = false;

    g_targetHwnd = FindNotepadWindow();
    if (g_targetHwnd) {
        g_attached = true;
        GetWindowTextW(g_targetHwnd, g_targetTitle, 256);
    }

    while (!done) {
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT) done = true;
        }
        if (done) break;

        if (KeyPressedEdge(VK_F4)) show_menu = !show_menu;

        bool streamproof_requested = IsStreamproofEnabled();
        if (streamproof_requested != streamproof_applied) {
            DWORD affinity = streamproof_requested ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE;
            if (SetWindowDisplayAffinity(g_overlayHwnd, affinity)) {
                streamproof_applied = streamproof_requested;
            } else {
                DWORD error = GetLastError();
                SetStreamproofEnabled(streamproof_applied);
                wchar_t message[128];
                swprintf_s(message, L"Could not update streamproof mode (error %lu).", error);
                MessageBoxW(g_overlayHwnd, message, L"Streamproof", MB_OK | MB_ICONWARNING);
            }
        }

        if (KeyPressedEdge(VK_F5)) {
            if (!g_attached) {
                g_targetHwnd = FindNotepadWindow();
                if (g_targetHwnd) {
                    g_attached = true;
                    GetWindowTextW(g_targetHwnd, g_targetTitle, 256);
                } else {
                    wcscpy_s(g_targetTitle, L"Notepad not found");
                }
            } else {
                g_attached = false;
                g_targetHwnd = nullptr;
                wcscpy_s(g_targetTitle, L"(none)");
                SetWindowPos(g_overlayHwnd, HWND_TOPMOST, 0, 0, screenW, screenH, SWP_NOACTIVATE);
            }
        }

        if (KeyPressedEdge(VK_F6)) {
            g_clickthrough = !g_clickthrough;
            SetClickThrough(g_overlayHwnd, g_clickthrough);
        }

        if (KeyPressedEdge(VK_END)) done = true;

        if (g_attached && g_targetHwnd && IsWindow(g_targetHwnd)) {
            RECT r{};
            HRESULT hr = DwmGetWindowAttribute(g_targetHwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof(r));
            if (FAILED(hr)) GetWindowRect(g_targetHwnd, &r);

            SetWindowPos(g_overlayHwnd, HWND_TOPMOST,
                r.left, r.top, r.right - r.left, r.bottom - r.top,
                SWP_NOACTIVATE | SWP_SHOWWINDOW);
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        if (show_menu) {
            RenderRainbowSixMenu(&show_menu);
        }
        RenderWatermark();

        ImGui::Render();

        const float key[4] = { 1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f, 1.0f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, key);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_pSwapChain->Present(1, 0);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    ::DestroyWindow(g_overlayHwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 0;
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT flags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

    if (D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        featureLevels, 2, D3D11_SDK_VERSION,
        &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext) != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    if (pBackBuffer) {
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}