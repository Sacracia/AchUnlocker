#include "../pch.h"

enum AccentState 
{
    ACCENT_DISABLED = 0,
    ACCENT_ENABLE_BLURBEHIND = 3,
    ACCENT_ENABLE_ACRYLICBLURBEHIND = 4
};

struct AccentPolicy 
{
    AccentState AccentState;
    DWORD AccentFlags;
    DWORD GradientColor;
    DWORD AnimationId;
};

struct WindowCompositionAttributeData 
{
    DWORD Attribute;
    PVOID DataBuffer;
    ULONG Size;
};

static bool g_Running = true;
static int H = 768, W = 1024, X = 100, Y = 100;

static ID3D11Device* g_Device;
static ID3D11DeviceContext* g_DeviceContext;
static IDXGISwapChain* g_SwapChain;
static bool g_SwapChainOccluded;
static UINT g_ResizeWidth, g_ResizeHeight;
static ID3D11RenderTargetView* g_RenderTargetView;
 
extern void Initialize(); // menu.cpp
extern void DrawMenu(HWND hWnd); // menu.cpp

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
static void EnableMenuGlassEffect(HWND hwnd);

static std::string PrepareCleanLib(const std::string& lib, const std::string& copy); // Create dxgi.dll, d3d11.dll copies to bypass steam/eos overlay hooks
static void RedirectD3d1yToDxgy(HMODULE hD3D11Copy, HMODULE hDxgyCopy); // Redirect dxgi.dll copy imports to d3d11.dll copy

static void CreateRenderTarget();
static bool CreateDeviceD3D(HWND hWnd, HMODULE hD3d11, HMODULE hDxgiCopy);
static void CleanupRenderTarget();
static void CleanupDeviceD3D();

void StartWindow()
{
    HMODULE hDxgiCopy = LoadLibraryA(PrepareCleanLib("dxgi.dll", "dxgy.dll").c_str());
    HMODULE hD3d11Copy = LoadLibraryA(PrepareCleanLib("d3d11.dll", "d3d1y.dll").c_str());
    RedirectD3d1yToDxgy(hD3d11Copy, hDxgiCopy);

    WNDCLASSEXW wc
    {
        .cbSize        = sizeof(WNDCLASSEXW),
        .style         = CS_HREDRAW | CS_VREDRAW,
        .lpfnWndProc   = WindowProc,
        .hInstance     = GetModuleHandle(nullptr),
        .hCursor       = LoadCursor(nullptr, IDC_ARROW),
        .hbrBackground = (HBRUSH)(GetStockObject(BLACK_BRUSH)),
        .lpszClassName = L"AchUnlockerOverlayClass"
    };
    HAX_PANIC(RegisterClassExW(&wc), nullptr, L"%d. RegisterClassExW", GetLastError());

    HWND hwnd = CreateWindowExW
    (
        WS_EX_LAYERED ,
        L"AchUnlockerOverlayClass",
        L"GameOverlay",
        WS_POPUP,
        X, Y, W, H,
        nullptr, nullptr, wc.hInstance, nullptr
    );
    HAX_PANIC(hwnd != 0, nullptr, L"%d. CreateWindowEx", GetLastError());

    HMONITOR handle = ::MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi;
    mi.cbSize = sizeof(mi);
    ::GetMonitorInfo(handle, &mi);
    float scale = (mi.rcMonitor.bottom - mi.rcMonitor.top) / 1080.f;
    SetWindowPos(hwnd, 0, 0, 0, (int)(W * scale), (int)(H * scale), SWP_NOMOVE | SWP_NOZORDER);
    SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
    EnableMenuGlassEffect(hwnd);

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    CreateDeviceD3D(hwnd, hD3d11Copy, hDxgiCopy);

    Hax::Gui::Initialize((Hax::Handle)hwnd, g_Device);
    Initialize();

    while (g_Running)
    {
        MSG msg;
        while (::PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                g_Running = false;
        }

        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            CleanupRenderTarget();
            g_SwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        Hax::Gui::LinearColor bg = 0x00000000;
        g_DeviceContext->OMSetRenderTargets(1, &g_RenderTargetView, nullptr);
        g_DeviceContext->ClearRenderTargetView(g_RenderTargetView, &bg.R);

        Hax::Gui::BeginFrame();
        DrawMenu(hwnd);
        Hax::Gui::EndFrame();

        g_SwapChain->Present(0, 0);

        ::Sleep(5);
    }

    Hax::Gui::Shutdown();
    CleanupDeviceD3D();

    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
}

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) 
{
    if (Hax::Gui::HandleWndMsg((void*)hwnd, uMsg, wParam, lParam))
        return 1;

    switch (uMsg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam);
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

static void EnableMenuGlassEffect(HWND hwnd) 
{
    HMODULE hUser32 = GetModuleHandleA("user32.dll");
    if (!hUser32) return;

    typedef BOOL(WINAPI* pSetWindowCompositionAttribute)(HWND, WindowCompositionAttributeData*);
    pSetWindowCompositionAttribute SetWindowCompositionAttribute =
        (pSetWindowCompositionAttribute)GetProcAddress(hUser32, "SetWindowCompositionAttribute");

    if (SetWindowCompositionAttribute) 
    {
        AccentPolicy policy{};
        policy.AccentState = ACCENT_ENABLE_ACRYLICBLURBEHIND;
        policy.AccentFlags = 2; 
        policy.GradientColor = 0xA6241C19; 

        WindowCompositionAttributeData data{};
        data.Attribute = 19;
        data.DataBuffer = &policy;
        data.Size = sizeof(policy);

        SetWindowCompositionAttribute(hwnd, &data);
    }
}

static std::string PrepareCleanLib(const std::string& lib, const std::string& copy) 
{
    char tempPath[MAX_PATH]{0};
    char copyPath[MAX_PATH]{0};

    if (!GetTempPathA(MAX_PATH, tempPath)) 
    {
        return "";
    }

    PathCombineA(copyPath, tempPath, copy.c_str());

    char originalPath[MAX_PATH] = { 0 };
    GetSystemDirectoryA(originalPath, MAX_PATH); 
    PathAppendA(originalPath, lib.c_str());

    bool needToCopy = true;

    WIN32_FILE_ATTRIBUTE_DATA attrOriginal, attrCopy;

    if (GetFileAttributesExA(originalPath, GetFileExInfoStandard, &attrOriginal)) 
    {
        if (GetFileAttributesExA(copyPath, GetFileExInfoStandard, &attrCopy)) 
        {
            if (attrOriginal.nFileSizeLow == attrCopy.nFileSizeLow && attrOriginal.nFileSizeHigh == attrCopy.nFileSizeHigh) 
            {
                LONG compareResult = CompareFileTime(&attrOriginal.ftLastWriteTime, &attrCopy.ftLastWriteTime);
                if (compareResult != 1)
                    needToCopy = false;
            }
        }
    }

    if (needToCopy) 
    {
        if (!CopyFileA(originalPath, copyPath, FALSE)) 
        {
            HAX_ASSERT(false);
            if (GetLastError() == ERROR_SHARING_VIOLATION) 
                return std::string(copyPath);
            return "";
        }

        HANDLE hSrc = CreateFileA(originalPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hSrc != INVALID_HANDLE_VALUE) 
        {
            FILETIME ftWrite;
            if (GetFileTime(hSrc, NULL, NULL, &ftWrite)) 
            {
                HANDLE hDst = CreateFileA(copyPath, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
                if (hDst != INVALID_HANDLE_VALUE) 
                {
                    SetFileTime(hDst, NULL, NULL, &ftWrite);
                    CloseHandle(hDst);
                }
            }
            CloseHandle(hSrc);
        }
    }

    return std::string(copyPath);
}

static void RedirectD3d1yToDxgy(HMODULE hD3D11Copy, HMODULE hDxgyCopy) 
{
    BYTE* base = (BYTE*)hD3D11Copy;

    auto dosHeader = (IMAGE_DOS_HEADER*)base;
    auto ntHeaders = (IMAGE_NT_HEADERS*)(base + dosHeader->e_lfanew);

    DWORD importRVA = ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!importRVA) return;

    auto importDesc = (IMAGE_IMPORT_DESCRIPTOR*)(base + importRVA);

    while (importDesc->Name) 
    {
        char* modName = (char*)(base + importDesc->Name);

        if (_stricmp(modName, "dxgi.dll") == 0) 
        {
            auto thunkIAT = (IMAGE_THUNK_DATA*)(base + importDesc->FirstThunk);
            auto thunkINT = (IMAGE_THUNK_DATA*)(base + importDesc->OriginalFirstThunk);

            if (!importDesc->OriginalFirstThunk)
                thunkINT = thunkIAT;

            while (thunkIAT->u1.Function) 
            {
                const char* funcName = nullptr;
                if (!IMAGE_SNAP_BY_ORDINAL(thunkINT->u1.Ordinal)) 
                {
                    auto importByName = (IMAGE_IMPORT_BY_NAME*)(base + thunkINT->u1.AddressOfData);
                    funcName = importByName->Name;
                }

                if (funcName) 
                {
                    FARPROC newFuncAddr = GetProcAddress(hDxgyCopy, funcName);

                    if (newFuncAddr) 
                    {
                        DWORD oldProtect;
                        VirtualProtect(&thunkIAT->u1.Function, sizeof(DWORD_PTR), PAGE_READWRITE, &oldProtect);

                        thunkIAT->u1.Function = (DWORD_PTR)newFuncAddr;
                        VirtualProtect(&thunkIAT->u1.Function, sizeof(DWORD_PTR), oldProtect, &oldProtect);
                    }
                }
                thunkIAT++;
                thunkINT++;
            }
            break; 
        }
        importDesc++;
    }
}

static void CreateRenderTarget()
{
    ID3D11Texture2D* backBuffer;
    g_SwapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    g_Device->CreateRenderTargetView(backBuffer, nullptr, &g_RenderTargetView);
    backBuffer->Release();
}

static bool CreateDeviceD3D(HWND hWnd, HMODULE hD3d11, HMODULE hDxgiCopy)
{
    DXGI_SWAP_CHAIN_DESC sd =
    {
        .BufferDesc = 
        { 
            .Width = (UINT)W,
            .Height = (UINT)H,
            .RefreshRate = {.Numerator = 30, .Denominator = 1},
            .Format = DXGI_FORMAT_R8G8B8A8_UNORM,
        },
        .SampleDesc = {.Count = 1, .Quality = 0},
        .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
        .BufferCount = 1,
        .OutputWindow = hWnd,
        .Windowed = TRUE,
        .SwapEffect = DXGI_SWAP_EFFECT_DISCARD,
        .Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH
    };

    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[1] = {D3D_FEATURE_LEVEL_11_0,};
    auto pCreateDeviceAndSwapChain = (decltype(&D3D11CreateDeviceAndSwapChain))GetProcAddress(hD3d11, "D3D11CreateDeviceAndSwapChain");
    HRESULT res = pCreateDeviceAndSwapChain(nullptr, 
        D3D_DRIVER_TYPE_HARDWARE, 
        nullptr, 
        0,
        featureLevelArray, 
        1, 
        D3D11_SDK_VERSION, 
        &sd,
        &g_SwapChain,
        &g_Device, 
        &featureLevel, 
        &g_DeviceContext);
    HAX_ASSERT(res == S_OK);

    CreateRenderTarget();
    return true;
}
    
static void CleanupRenderTarget()
{
    if (g_RenderTargetView)
    {
        g_RenderTargetView->Release();
        g_RenderTargetView = nullptr;
    }
}

static void CleanupDeviceD3D()
{
    CleanupRenderTarget();

    ID3D11RenderTargetView* nullViews [] = {nullptr}; 
    g_DeviceContext->OMSetRenderTargets(_countof(nullViews), nullViews, nullptr); 

    if (g_SwapChain) 
    { 
        g_SwapChain->Release(); 
        g_SwapChain = nullptr; 
    }

    if (g_DeviceContext)
    {
        g_DeviceContext->ClearState();
        g_DeviceContext->Flush();
        g_DeviceContext->Release(); 
        g_DeviceContext = nullptr; 
    }

    if (g_Device) 
    {
        #ifdef _DEBUG
        ID3D11Debug* d3dDebug = nullptr;
        if (SUCCEEDED(g_Device->QueryInterface(__uuidof(ID3D11Debug), (void**)&d3dDebug)))
        {
            g_Device->Release();
            g_Device = nullptr;

            d3dDebug->ReportLiveDeviceObjects(D3D11_RLDO_DETAIL);
            d3dDebug->Release();
        }
        #endif
    }
}