#include "pch.h"

extern void StartWindow(); // window.cpp
extern void OnSteamApiLoaded(HMODULE hLib); // steam.cpp
extern void OnEosSdkLoaded(HMODULE hLib); // eos.cpp

HMODULE g_CheatHandle;
static bool g_UseConsole;
static bool g_TargetProcess;
static HMODULE (*g_OrigLoadLibraryExW)(LPCWSTR libFileName, HANDLE hFile, DWORD flags);

static HMODULE Hooked_LoadLibraryExW(LPCWSTR libFileName, HANDLE hFile, DWORD flags)
{
    LPCWSTR fileName = libFileName ? PathFindFileNameW(libFileName) : nullptr;
    HMODULE hLib = g_OrigLoadLibraryExW(libFileName, hFile, flags);
    if (hLib != 0 && fileName != nullptr)
    {
        if (wcsncmp(fileName, L"steam_api64", 11) == 0)
            OnSteamApiLoaded(hLib);
        if (wcsncmp(fileName, L"EOSSDK-Win64-Shipping", 21) == 0)
            OnEosSdkLoaded(hLib);
    }
    return hLib;
}

static void ReadConfig(HMODULE hModule) 
{
    char iniPath[MAX_PATH]{ 0 };
    GetModuleFileNameA(hModule, iniPath, MAX_PATH);
    PathRemoveFileSpecA(iniPath);
    PathAppendA(iniPath, "config.ini");

    char targetName[MAX_PATH] = { 0 };
    GetPrivateProfileStringA("Settings", "Process", "none", targetName, MAX_PATH, iniPath);

    char fullPath[MAX_PATH]{0};
    GetModuleFileNameA(nullptr, fullPath, MAX_PATH);
    char* processName = PathFindFileNameA(fullPath); 

    g_TargetProcess = (lstrcmpiA(targetName, "none") == 0 || lstrcmpiA(targetName, processName) == 0);
    g_UseConsole =  GetPrivateProfileIntA("Settings", "Console", 0, iniPath) == 1;
}

static uint32_t Start(void* hDll)
{
    g_CheatHandle = (HMODULE)hDll;
    ReadConfig(g_CheatHandle);
    if (!g_TargetProcess)
        return 0;

    if (g_UseConsole)
    {
        ::AllocConsole();
        ::SetConsoleOutputCP(CP_UTF8);
        ::SetConsoleCP(CP_UTF8);

        FILE* fpDummy = nullptr;
        freopen_s(&fpDummy, "CONOUT$", "w", stdout);
        freopen_s(&fpDummy, "CONIN$", "r", stdin);
        freopen_s(&fpDummy, "CONOUT$", "w", stderr);
    }

    MH_Initialize();

    void* target = ::GetProcAddress(::GetModuleHandleA("Kernelbase.dll"), "LoadLibraryExW");
    MH_CreateHook(target, Hooked_LoadLibraryExW, (void**)&g_OrigLoadLibraryExW);
    MH_EnableHook(target);

    if (HMODULE hLib = GetModuleHandle(L"steam_api64"); hLib != 0)
        OnSteamApiLoaded(hLib);
    if (HMODULE hLib = GetModuleHandle(L"EOSSDK-Win64-Shipping"); hLib != 0)
        OnEosSdkLoaded(hLib);

    StartWindow();
    return 0;
}

BOOL APIENTRY DllMain(HMODULE handle, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        ::DisableThreadLibraryCalls(handle);

        HANDLE hThread = (HANDLE)_beginthreadex(nullptr, 0, Start, (void*)handle, 0, nullptr);
        if (hThread == nullptr)
            return FALSE;

        ::CloseHandle(hThread);
    }

    return TRUE;
}

