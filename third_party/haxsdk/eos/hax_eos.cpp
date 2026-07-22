#include "hax_eos.h"

#include "../hax.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace Hax::Eos
{
    static HMODULE g_EosHandle;

    Achievements_Definition* Achievements_Definition::CopyByIndex(HAchievements handle, uint32_t index, EResult& code)
    {
        Achievements_Definition* ret;
        Achievements_CopyAchievementDefinitionByIndexOptions opts = {index};
        code = Achievements_CopyAchievementDefinitionByIndexOptions::s_Version == 1 
            ? EOS_Achievements_CopyAchievementDefinitionByIndex(handle, &opts, &ret)
            : EOS_Achievements_CopyAchievementDefinitionV2ByIndex(handle, &opts, &ret);
        return ret;
    }

    void Achievements_Definition::Release()
    {
        ApiVersion == 1 ? EOS_Achievements_Definition_Release(this) : EOS_Achievements_DefinitionV2_Release(this);
    }

    void Initialize()
    {
        g_EosHandle = ::GetModuleHandleA("EOSSDK-Win64-Shipping");
        HAX_PANIC(g_EosHandle != 0, nullptr, L"Failed to find EOSSDK module!");

        #define HAX_EOS_API(ret, f, args) f = (decltype(f))::GetProcAddress(g_EosHandle, #f)
        #include "hax_eos_api.h"
        #undef HAX_STEAM_API

        const char* ver = EOS_GetVersion();
        int major = 1;
        int minor = 0;
        int patch = 0;
        HAX_PANIC(sscanf_s(ver, "%d.%d.%d", &major, &minor, &patch) == 3, nullptr, L"Unable to parse EOS SDK version");

        if (minor >= 8)
        {
            Hax::Eos::Achievements_QueryDefinitionsOptions::s_Version = 2;
            Hax::Eos::Stats_IngestStatOptions::s_Version = 2;
        }
        if (minor >= 10)
        {
            Hax::Eos::Stats_IngestStatOptions::s_Version = 3;
        }
        if (minor >= 14)
        {
            Hax::Eos::Achievements_QueryDefinitionsOptions::s_Version = 3;
            Hax::Eos::Achievements_CopyPlayerAchievementByIndexOptions::s_Version = 2;
            Hax::Eos::Achievements_QueryPlayerAchievementsOptions::s_Version = 2;
            Hax::Eos::Achievements_PlayerAchievement::s_Version = 2;
            Hax::Eos::Achievements_AddNotifyAchievementsUnlockedOptions::s_Version = 2;
            Hax::Eos::Achievements_CopyAchievementDefinitionByIndexOptions::s_Version = 2;
        }
    }
}