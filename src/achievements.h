#pragma once

#include <string>
#include <vector>
#include <third_party/haxsdk/gui/hax_gui.h>

struct Stat
{
    std::string Name;
    int Threshold;
};

struct AchievementData
{
    std::string Id;
    std::wstring Name;
    std::wstring Desc;
    std::string LockedIconUrl;
    std::string UnlockedIconUrl;
    std::vector<Stat> Stats; 
    struct
    {
        Hax::Gui::TextureHandle GpuTexture = 0;
        int SteamId;
        std::vector<uint8_t> Pixels;
        uint32_t W, H;
    } Icon;
    float Global;
    bool Unlocked;
};

inline std::vector<AchievementData> g_Achievements;
inline int g_Platform;
inline std::wstring g_GameName = L"Name_TBD";
inline std::mutex g_PixelsMutex;
