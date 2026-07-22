#include "../pch.h"

#include "../achievements.h"

#define HOOK_API(f)\
MH_STATUS f ## _s1 = MH_CreateHook(f, Hooked_ ## f, (void**)&Orig_ ## f);\
HAX_PANIC(f ## _s1 == MH_OK, nullptr, L"MH_CreateHook failed at " #f);\
MH_STATUS f ## _s2 =  MH_EnableHook(f);\
HAX_PANIC(f ## _s2 == MH_OK, nullptr, L"MH_EnableHook failed at " #f)

static Hax::Eos::HPlatform g_IPlatform;
static Hax::Eos::HAchievements g_IAchievements;
static Hax::Eos::HStats g_IStats;
static Hax::Eos::ProductUserId g_LocalUserId;
static Hax::Eos::Connect_OnLoginCallback Orig_On_Connect_Login;

static decltype(EOS_Connect_Login) Orig_EOS_Connect_Login;
static decltype(EOS_Platform_GetConnectInterface) Orig_EOS_Platform_GetConnectInterface;

static void Hooked_EOS_Connect_Login(Hax::Eos::HConnect a1, const Hax::Eos::Connect_LoginOptions* a2, void* a3, Hax::Eos::Connect_OnLoginCallback a4);
static Hax::Eos::HConnect Hooked_EOS_Platform_GetConnectInterface(Hax::Eos::HPlatform Handle);

static void On_Connect_Login(const Hax::Eos::Connect_LoginCallbackInfo* data);
static void OnQueryDefinitionsComplete(const Hax::Eos::Achievements_OnQueryDefinitionsCompleteCallbackInfo* data);
static void OnPlayerAchievementsComplete(const Hax::Eos::Achievements_OnQueryPlayerAchievementsCompleteCallbackInfo* data);
static void OnUnlockAchievementsComplete(const Hax::Eos::Achievements_OnUnlockAchievementsCompleteCallbackInfo* data);
static void OnAchievementsUnlocked(const Hax::Eos::Achievements_OnAchievementsUnlockedCallbackInfo* data);
static void OnIngestStatComplete(const Hax::Eos::Stats_IngestStatCompleteCallbackInfo* data) {}

static void MultiByteToWideChar(const char* in, std::wstring& out);
static void MarkAchUnlocked(const char* id);

// Public funcs

void OnEosSdkLoaded(HMODULE hLib)
{
    static std::atomic_bool s_Hooked{false};
    if (!s_Hooked.exchange(true))
    {
        printf("EGS_Initialize\n");

        Hax::Eos::Initialize();

        HOOK_API(EOS_Platform_GetConnectInterface);
        HOOK_API(EOS_Connect_Login);
    }
}

void EosUnlockAch(size_t i)
{
    auto& ach = g_Achievements[i];
    if (ach.Unlocked)
        return;

    for (auto& stat : ach.Stats)
    {
        Hax::Eos::Stats_IngestData StatData = {stat.Name.c_str(), stat.Threshold};
        Hax::Eos::Stats_IngestStatOptions Options = {g_LocalUserId, &StatData, 1};
        EOS_Stats_IngestStat(g_IStats, &Options, nullptr, OnIngestStatComplete);
    }

    const char* str = ach.Id.c_str();
    Hax::Eos::Achievements_UnlockAchievementsOptions UnlockOptions = {g_LocalUserId, &str, 1};
    EOS_Achievements_UnlockAchievements(g_IAchievements, &UnlockOptions, (void*)(uintptr_t)i, OnUnlockAchievementsComplete);
}

void EosUnlockAllAchs()
{
    for (size_t i = 0; i < g_Achievements.size(); ++i)
        EosUnlockAch(i);
}

// Hooks

static void Hooked_EOS_Connect_Login(Hax::Eos::HConnect a1, const Hax::Eos::Connect_LoginOptions* a2, void* a3, Hax::Eos::Connect_OnLoginCallback a4)
{
    Orig_On_Connect_Login = a4;
    Orig_EOS_Connect_Login(a1, a2, a3, On_Connect_Login);
}

static Hax::Eos::HConnect Hooked_EOS_Platform_GetConnectInterface(Hax::Eos::HPlatform Handle)
{
    printf("Getting interfaces\n");

    g_IPlatform = Handle;
    g_IAchievements = EOS_Platform_GetAchievementsInterface(g_IPlatform);
    g_IStats = EOS_Platform_GetStatsInterface(g_IPlatform);

    if (EOS_Achievements_AddNotifyAchievementsUnlockedV2 != nullptr)
    {
        Hax::Eos::Achievements_AddNotifyAchievementsUnlockedOptions options{};
        EOS_Achievements_AddNotifyAchievementsUnlockedV2(g_IAchievements, &options, nullptr, OnAchievementsUnlocked);
    }
    else
    {
        Hax::Eos::Achievements_AddNotifyAchievementsUnlockedOptions options = {};
        EOS_Achievements_AddNotifyAchievementsUnlocked(g_IAchievements, &options, nullptr, OnAchievementsUnlocked);
    }

    return Orig_EOS_Platform_GetConnectInterface(Handle);
}

// Callbacks

static void On_Connect_Login(const Hax::Eos::Connect_LoginCallbackInfo* data)
{
    printf("Connected\n");

    g_Platform = 2;
    g_LocalUserId = data->LocalUserId;

    HAX_PANIC(data->ResultCode == Hax::Eos::Success, nullptr, L"%d. On_Hax::Eos::Connect_Login failed", data->ResultCode);
    Orig_On_Connect_Login(data);

    Hax::Eos::Achievements_QueryDefinitionsOptions opts = {g_LocalUserId};
    EOS_Achievements_QueryDefinitions(g_IAchievements, &opts, nullptr, OnQueryDefinitionsComplete);
}

static void OnQueryDefinitionsComplete(const Hax::Eos::Achievements_OnQueryDefinitionsCompleteCallbackInfo* data)
{
    HAX_PANIC(data->ResultCode == Hax::Eos::Success, nullptr, L"%d. OnQueryDefinitionsComplete failed", data->ResultCode);

    Hax::Eos::Achievements_QueryPlayerAchievementsOptions playerOptions = {g_LocalUserId};
    EOS_Achievements_QueryPlayerAchievements(g_IAchievements, &playerOptions, nullptr, OnPlayerAchievementsComplete);
}

static void OnPlayerAchievementsComplete(const Hax::Eos::Achievements_OnQueryPlayerAchievementsCompleteCallbackInfo* data)
{
    printf("Gettings achievements list\n");
    HAX_PANIC(data->ResultCode == Hax::Eos::Success, nullptr, L"%d. OnPlayerAchievementsComplete failed", data->ResultCode);
    
    Hax::Eos::Achievements_GetAchievementDefinitionCountOptions defCountOptions = {1};
    uint32_t totalAchievementsInGame = EOS_Achievements_GetAchievementDefinitionCount(g_IAchievements, &defCountOptions);
    g_Achievements.resize(totalAchievementsInGame);
    printf("Num achievements: %u\n", totalAchievementsInGame);

    for (uint32_t i = 0; i < totalAchievementsInGame; ++i)
    {
        Hax::Eos::EResult res;
        Hax::Eos::Achievements_Definition* outDefinition = Hax::Eos::Achievements_Definition::CopyByIndex(g_IAchievements, i, res);
        HAX_ASSERT(res == Hax::Eos::EResult::Success);

        auto& ach = g_Achievements[i];
        ach.Id = outDefinition->GetId();
        MultiByteToWideChar(outDefinition->GetDisplayName(), ach.Name);
        MultiByteToWideChar(outDefinition->GetDescription(), ach.Desc);
            
        int nStats = outDefinition->GetNumStats();
        const auto* stats = outDefinition->GetStats();
        for (int j = 0; j < nStats; ++j)
            ach.Stats.emplace_back(stats[j].Name, stats[j].Threshold);

        outDefinition->Release();
    }

    Hax::Eos::Achievements_GetPlayerAchievementCountOptions opts = {g_LocalUserId};
    uint32_t nAchs = EOS_Achievements_GetPlayerAchievementCount(g_IAchievements, &opts);
    printf("Num player achievements: %u\n", nAchs);

    for (uint32_t i = 0; i < nAchs; ++i)
    {
        Hax::Eos::Achievements_PlayerAchievement* def;
        Hax::Eos::Achievements_CopyPlayerAchievementByIndexOptions copyOpts = {i, g_LocalUserId};
        Hax::Eos::EResult res = EOS_Achievements_CopyPlayerAchievementByIndex(g_IAchievements, &copyOpts, &def);
        HAX_ASSERT(res == Hax::Eos::EResult::Success);

        auto iter = std::find_if(g_Achievements.begin(), g_Achievements.end(), [def](const AchievementData& d) { return d.Id == def->AchievementId(); });
        HAX_ASSERT(iter != g_Achievements.end());

        iter->Unlocked = def->UnlockTime() > 0;

        EOS_Achievements_PlayerAchievement_Release(def);
    }
}

static void OnUnlockAchievementsComplete(const Hax::Eos::Achievements_OnUnlockAchievementsCompleteCallbackInfo* data)
{
    size_t i = (size_t)(uintptr_t)data->ClientData;
    if (data->ResultCode == Hax::Eos::Success)
    {
        g_Achievements[i].Unlocked = true;
    }
    else
        printf("%d. OnUnlockAchievementsComplete failed %zu\n", data->ResultCode, i);
}

static void OnAchievementsUnlocked(const Hax::Eos::Achievements_OnAchievementsUnlockedCallbackInfo* data)
{
    for (uint32_t i = 0; i < data->AchievementsCount(); ++i)
        MarkAchUnlocked(data->AchievementIds()[i]);
}

// Helper funcs

static void MultiByteToWideChar(const char* in, std::wstring& out)
{
    int size = MultiByteToWideChar(CP_UTF8, 0, in, -1, nullptr, 0);
    out.resize(size);

    if (!out.empty() && out.back() == '\0')
        out.pop_back();

    MultiByteToWideChar(CP_UTF8, 0, in, -1, &out[0], size);
}

static void MarkAchUnlocked(const char* id)
{
    auto iter = std::find_if(g_Achievements.begin(), g_Achievements.end(), [id](const AchievementData& d) { return d.Id == id; });
    if (iter != g_Achievements.end())
    {
        iter->Unlocked = true;
    }
    else
        printf("%s skipped\n", id);
}