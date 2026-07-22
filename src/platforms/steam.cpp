#include "../pch.h"

#include "../achievements.h"

#define HOOK_API(f)\
MH_STATUS f ## _s1 = MH_CreateHook(f, Hooked_ ## f, (void**)&Orig_ ## f);\
HAX_PANIC(f ## _s1 == MH_OK, nullptr, L"%d. MH_CreateHook failed at " #f, f ## _s1);\
MH_STATUS f ## _s2 =  MH_EnableHook(f);\
HAX_PANIC(f ## _s2 == MH_OK, nullptr, L"%d. MH_EnableHook failed at " #f, f ## _s2)

static std::vector<size_t> g_SortedAchievements;

static decltype(SteamAPI_Init) Orig_SteamAPI_Init;
static decltype(SteamInternal_SteamAPI_Init) Orig_SteamInternal_SteamAPI_Init;
static decltype(SteamAPI_ManualDispatch_GetNextCallback) Orig_SteamAPI_ManualDispatch_GetNextCallback;
static decltype(SteamAPI_RunCallbacks) Orig_SteamAPI_RunCallbacks;

static void Init();
static void BackgroundThread();

static bool Hooked_SteamAPI_Init();
static int Hooked_SteamInternal_SteamAPI_Init(const char* a1, void* a2);
static bool Hooked_SteamAPI_ManualDispatch_GetNextCallback(int hSteamPipe, Hax::Steam::EventMsg* msg);
static void Hooked_SteamAPI_RunCallbacks();

static void GetAchievementIconPixels(AchievementData& ach);
static void OnUserStatsReceived(Hax::Steam::UserStatsReceived* event);
static void OnUserAchievementIconFetched(Hax::Steam::UserAchievementIconFetched* event);
static void OnUserAchievementStored(Hax::Steam::UserAchievementStored* event);
static void OnGlobalAchievementPercentagesReady(Hax::Steam::GlobalAchievementPercentagesReady* event);

static std::wstring GetCurrentGameNameFromRegistry(uint32_t appID);
static void MultiByteToWChar(const char* in, std::wstring& out);

// Public funcs

void OnSteamApiLoaded(HMODULE hLib)
{
    static std::atomic_bool s_Hooked{false};
    if (!s_Hooked.exchange(true))
    {
        printf("OnSteamApiLoaded\n");

        void* SteamAPI_Init = GetProcAddress(hLib, "SteamAPI_Init");
        if (SteamAPI_Init != nullptr)
        {
            HOOK_API(SteamAPI_Init);
        }
        else
        {
            void* SteamInternal_SteamAPI_Init = GetProcAddress(hLib, "SteamInternal_SteamAPI_Init");
            HAX_PANIC(SteamInternal_SteamAPI_Init != nullptr, nullptr, L"Steam Init not found");
            HOOK_API(SteamInternal_SteamAPI_Init);
        }
    }
}

size_t SteamGetSortedIndex(size_t i)
{
    return g_SortedAchievements[i];
}

void SteamUnlockAch(size_t i)
{
    Hax::Steam::UserStats()->SetAchievement(g_Achievements[i].Id.c_str());
    Hax::Steam::UserStats()->StoreStats();
}

void SteamUnlockAllAchs()
{
    for (size_t i = 0; i < g_Achievements.size(); ++i)
    {
        auto& ach = g_Achievements[i];
        if (!ach.Unlocked)
            Hax::Steam::UserStats()->SetAchievement(ach.Id.c_str());
    }
    Hax::Steam::UserStats()->StoreStats();
}

// Main funcs

static void Init()
{
    g_Platform = 1;

    Hax::Steam::Initialize();

    Hax::Steam::AddEventAction<Hax::Steam::UserAchievementIconFetched>(OnUserAchievementIconFetched);
    Hax::Steam::AddEventAction<Hax::Steam::UserStatsReceived>(OnUserStatsReceived);
    Hax::Steam::AddEventAction<Hax::Steam::UserAchievementStored>(OnUserAchievementStored);
    Hax::Steam::AddEventAction<Hax::Steam::GlobalAchievementPercentagesReady>(OnGlobalAchievementPercentagesReady);

    HOOK_API(SteamAPI_RunCallbacks);

    if (SteamAPI_ManualDispatch_GetNextCallback != nullptr)
    {
        HOOK_API(SteamAPI_ManualDispatch_GetNextCallback);
    }

    std::thread(BackgroundThread).detach();
}

static void BackgroundThread()
{
    printf("Waiting steamclient64...\n");
    while (GetModuleHandle(L"steamclient64") == 0)
        Sleep(100);

    printf("Waiting SteamUtils...\n");
    while (Hax::Steam::Utils() == nullptr)
        Sleep(100);

    printf("Waiting SteamUserStats...\n");
    while (Hax::Steam::UserStats() == nullptr)
        Sleep(100);

    printf("Waiting SteamUser...\n");
    while (Hax::Steam::User() == nullptr)
        Sleep(100);

    g_GameName = GetCurrentGameNameFromRegistry(Hax::Steam::Utils()->GetAppID());
    Hax::Steam::UserStats()->RequestUserStats(Hax::Steam::User()->GetSteamID());
    printf("UserStats requested...\n");
}

// Hooks

static bool Hooked_SteamAPI_Init()
{
    if (Orig_SteamAPI_Init())
    {
        printf("SteamAPI_Init\n");
        Init();
        return true;
    }
    return false;
}

static int Hooked_SteamInternal_SteamAPI_Init(const char* a1, void* a2)
{
    int res = Orig_SteamInternal_SteamAPI_Init(a1, a2);
    if (res == 0)
    {
        printf("SteamInternal_SteamAPI_Init\n");
        Init();
        std::thread(BackgroundThread).detach();
    }
    return res;
}

static bool Hooked_SteamAPI_ManualDispatch_GetNextCallback(int hSteamPipe, Hax::Steam::EventMsg* msg)
{    
    bool res = Orig_SteamAPI_ManualDispatch_GetNextCallback(hSteamPipe, msg);
    if (res && msg != nullptr)
        Hax::Steam::HandleCallback(hSteamPipe, msg);

    return res;
}

static void Hooked_SteamAPI_RunCallbacks()
{
    Hax::Steam::SetDispatchType(Hax::Steam::DispatchType::Auto);
    Orig_SteamAPI_RunCallbacks();
}

// Callbacks

static void GetAchievementIconPixels(AchievementData& ach)
{
    std::lock_guard<std::mutex> lock(g_PixelsMutex);
    bool code;

    auto* utils = Hax::Steam::Utils();

    code = utils->GetImageSize(ach.Icon.SteamId, &ach.Icon.W, &ach.Icon.H); 
    HAX_PANIC(code, nullptr, L"GetImageSize");
    size_t size = 4ULL * ach.Icon.W * ach.Icon.H;
    ach.Icon.Pixels.resize(size);

    code = utils->GetImageRGBA(ach.Icon.SteamId, ach.Icon.Pixels.data(), (int)size);
    HAX_PANIC(code, nullptr, L"GetImageRGBA");
}

static void OnUserStatsReceived(Hax::Steam::UserStatsReceived* event)
{
    if (g_Achievements.empty())
    {
        printf("User stats received\n");
        Hax::Steam::UserStats()->RequestGlobalAchievementPercentages();

        HAX_ASSERT(!event || event->Result == Hax::Steam::EResult::kResultOk);

        Hax::Steam::IUserStats* userStats = Hax::Steam::UserStats();
        uint32_t nAchs = userStats->GetNumAchievements();
        g_Achievements.resize(nAchs);
        g_SortedAchievements.resize(nAchs);
        printf("Num achievements: %u\n", nAchs);
        for (uint32_t i = 0; i < nAchs; ++i)
        {
            g_SortedAchievements[i] = i;

            AchievementData& ach = g_Achievements[i];
            const char* tmp = userStats->GetAchievementName(i);
            ach.Id = tmp;
            ach.Icon.SteamId = userStats->GetAchievementIcon(ach.Id.c_str());
            if (ach.Icon.SteamId > 0)
                GetAchievementIconPixels(ach);

            uint32_t t;
            userStats->GetAchievementAndUnlockTime(tmp, &ach.Unlocked, &t);

            MultiByteToWChar(userStats->GetAchievementDisplayAttribute(ach.Id.c_str(), "name"), ach.Name);
            MultiByteToWChar(userStats->GetAchievementDisplayAttribute(ach.Id.c_str(), "desc"), ach.Desc);
        }
    }
}

static void OnUserAchievementIconFetched(Hax::Steam::UserAchievementIconFetched* event)
{
    std::string_view id = event->AchievementName;
    auto iter = std::find_if(g_Achievements.begin(), g_Achievements.end(), [id](const AchievementData& a) { return a.Id == id; });
    if (iter != g_Achievements.end())
    {
        iter->Icon.SteamId = event->IconHandle;
        GetAchievementIconPixels(*iter);
    }
    else
        printf("%s %d\n", event->AchievementName, event->IconHandle);
}

static void OnUserAchievementStored(Hax::Steam::UserAchievementStored* event)
{
    std::string_view id = event->AchievementName;
    auto iter = std::find_if(g_Achievements.begin(), g_Achievements.end(), [id](const AchievementData& a) { return a.Id == id; });
    HAX_ASSERT(iter != g_Achievements.end());

    auto& ach = *iter;
    ach.Unlocked = event->CurProgress == 0 && event->MaxProgress == 0;
    ach.Icon.SteamId = Hax::Steam::UserStats()->GetAchievementIcon(ach.Id.c_str());
    if (ach.Icon.SteamId > 0)
        GetAchievementIconPixels(*iter);
}

static void OnGlobalAchievementPercentagesReady(Hax::Steam::GlobalAchievementPercentagesReady* event)
{
    HAX_PANIC(event->Result == Hax::Steam::kResultOk, nullptr, L"%d. GlobalAchievementPercentages failed\n", event->Result);

    for (size_t i = 0; i < g_Achievements.size(); ++i)
        Hax::Steam::UserStats()->GetAchievementAchievedPercent(g_Achievements[i].Id.c_str(), &g_Achievements[i].Global);

    std::sort(g_SortedAchievements.begin(), g_SortedAchievements.end(), [](size_t i1, size_t i2) { return g_Achievements[i1].Global > g_Achievements[i2].Global; });
}

// Helper funcs

static std::wstring GetCurrentGameNameFromRegistry(uint32_t appID)
{
    if (appID == 0) return L"Unknown Game";
    std::wstring subKey = L"Software\\Valve\\Steam\\Apps\\" + std::to_wstring(appID);

    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS)
    {
        return L"Game Not Found in Registry";
    }
    wchar_t gameName[256]{};
    DWORD bufferSize = sizeof(gameName);
    LONG result = RegQueryValueExW(hKey, L"Name", nullptr, nullptr, (LPBYTE)gameName, &bufferSize);

    RegCloseKey(hKey);

    if (result == ERROR_SUCCESS)
        return std::wstring(gameName);

    return L"Name Parameter Missing";
}

static void MultiByteToWChar(const char* in, std::wstring& out)
{
    int size = MultiByteToWideChar(CP_UTF8, 0, in, -1, nullptr, 0);
    if (size <= 0) return;

    out.resize(size);
    MultiByteToWideChar(CP_UTF8, 0, in, -1, &out[0], size);

    if (!out.empty() && out.back() == L'\0')
        out.pop_back();
}
