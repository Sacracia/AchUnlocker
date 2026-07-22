#pragma once

#include <cstdint>

namespace Hax::Eos
{
    using HPlatform = void*;       // EOS_HPlatform
    using HAchievements = void*;   // EOS_HAchievements
    using ProductUserId = void*;   // EOS_ProductUserId
    using HConnect = void*;        // EOS_HConnect
    using ProductUserId = void*;   // EOS_ProductUserId
    using HStats = void*;          // EOS_HStats
    using EpicAccountId = void*;   // EOS_EpicAccountId

    enum EResult
    {
        Success = 0,
        InvalidParameters = 10,
        IncompatibleVersion = 13,
        NotFound = 18,
    };

    struct Achievements_QueryDefinitionsOptions
    {
        static inline int s_Version = 1;

        Achievements_QueryDefinitionsOptions(ProductUserId userId) : V1(userId) {}

        auto UserId() const { return V1.UserId; }
        auto EpicUserId() const { return V1.EpicUserId; }
        auto HiddenAchievementIds() const { return V1.HiddenAchievementIds; }
        auto HiddenAchievementsCount() const { return V1.HiddenAchievementsCount; }

        int ApiVersion = s_Version;
        union
        {
            struct
            {
                ProductUserId UserId;
                EpicAccountId EpicUserId;
                const char** HiddenAchievementIds;
                uint32_t HiddenAchievementsCount;
            } V1;
            struct
            {
                ProductUserId LocalUserId;
                EpicAccountId EpicUserId_DEPRECATED;
                const char** HiddenAchievementIds_DEPRECATED;
                uint32_t HiddenAchievementsCount_DEPRECATED;
            } V2, V3;
        };
    };

    struct Achievements_CopyAchievementDefinitionByIndexOptions
    {
        static inline int s_Version = 1;

        Achievements_CopyAchievementDefinitionByIndexOptions(uint32_t index) : AchievementIndex(index) {}

    private:
        int ApiVersion = s_Version;
        uint32_t AchievementIndex;
    };

    struct Achievements_StatThresholds
    {
    private:
        int         ApiVersion = 1;
    public:
        const char* Name;
        int         Threshold;
    };

    struct Achievements_Definition
    {
        static Achievements_Definition* CopyByIndex(HAchievements handle, uint32_t index, EResult& code);

        auto GetId() const { return V1.AchievementId; }
        auto GetDisplayName() const { return V1.DisplayName; }
        auto GetDescription() const { return V1.Description; }
        auto GetNumStats() const { return ApiVersion == 1 ? V1.StatThresholdsCount : (int)V2.StatThresholdsCount; }
        auto GetStats() const { return ApiVersion == 1 ? V1.StatThresholds : V2.StatThresholds; }
        auto GetLockedIconUrl() const { return ApiVersion == 1 ? V1.LockedIconId : V2.LockedIconURL; }
        auto GetUnlockedIconUrl() const { return ApiVersion == 1 ? V1.UnlockedIconId : V2.UnlockedIconURL; }
        void Release();

        int ApiVersion;
        union
        {
            struct
            {
                const char* AchievementId;
                const char* DisplayName;
                const char* Description;
                const char* LockedDisplayName;
                const char* LockedDescription;
                const char* HiddenDescription;
                const char* CompletionDescription;
                const char* UnlockedIconId;
                const char* LockedIconId;
                int bIsHidden;
                int StatThresholdsCount;
                const Achievements_StatThresholds* StatThresholds;
            } V1;
            struct
            {
                const char* AchievementId;
                const char* UnlockedDisplayName;
                const char* UnlockedDescription;
                const char* LockedDisplayName;
                const char* LockedDescription;
                const char* FlavorText;
                const char* UnlockedIconURL;
                const char* LockedIconURL;
                int bIsHidden;
                uint32_t StatThresholdsCount;
                const Achievements_StatThresholds* StatThresholds;
            } V2;
        };
    };

    struct Connect_LoginOptions
    {
    private:
        int ApiVersion;
    public:
        const void* Credentials;
    };

    struct Achievements_GetAchievementDefinitionCountOptions
    {
        int ApiVersion = 1;
    };

    struct Achievements_QueryPlayerAchievementsOptions
    {
        static inline int s_Version = 1;

        Achievements_QueryPlayerAchievementsOptions(ProductUserId userId) : V2(userId, userId) {}

    private:
        int ApiVersion = s_Version;
        union
        {
            struct
            {
                ProductUserId UserId;
            } V1;
            struct
            {
                ProductUserId TargetUserId;
                ProductUserId LocalUserId;
            } V2;
        };
    };

    struct Achievements_GetPlayerAchievementCountOptions
    {
        static inline int s_Version = 1;

        Achievements_GetPlayerAchievementCountOptions(ProductUserId userId) : UserId(userId) {}

    private:
        int ApiVersion = s_Version;
        ProductUserId UserId;
    };

    struct Achievements_CopyPlayerAchievementByIndexOptions
    {
        static inline int s_Version = 1;

        Achievements_CopyPlayerAchievementByIndexOptions(uint32_t i, ProductUserId user)
        {
            if (ApiVersion == 1)
            {
                V1.AchievementIndex = i;
                V1.TargetUserId = user;
            }
            else
            {
                V2.AchievementIndex = i;
                V2.TargetUserId = V2.LocalUserId = user;
            }
        }

        auto AchievementIndex() const { return ApiVersion == 1 ? V1.AchievementIndex : V2.AchievementIndex; }
        auto TargetUserId() const { return ApiVersion == 1 ? V1.TargetUserId : V2.TargetUserId; }

        int ApiVersion = s_Version;
        union
        {
            struct
            {
                uint32_t AchievementIndex;
                ProductUserId TargetUserId;
            } V1;
            struct
            {
                ProductUserId TargetUserId;
                uint32_t AchievementIndex;
                ProductUserId LocalUserId;
            } V2;
        };
    };

    struct Achievements_PlayerStatInfo
    {
        Achievements_PlayerStatInfo(const char* name, int currentValue, int thresholdValue)
            : Name(name)
            , CurrentValue(currentValue)
            , ThresholdValue(thresholdValue) {}

    private:
        int ApiVersion = 1;
        const char* Name;
        int CurrentValue;
        int ThresholdValue;
    };

    struct Achievements_PlayerAchievement
    {
        static inline int s_Version = 1;

        Achievements_PlayerAchievement() = delete;

        auto AchievementId() const { return V1.AchievementId; }
        auto Progress() const { return V1.Progress; }
        auto UnlockTime() const { return V1.UnlockTime; }

    private:
        int ApiVersion;
        union
        {
            struct
            {
                const char* AchievementId;
                double Progress;
                int64_t UnlockTime;
                int StatInfoCount;
                const Achievements_PlayerStatInfo* StatInfo;
            } V1;
            struct
            {
                const char* AchievementId;
                double Progress;
                int64_t UnlockTime;
                int32_t StatInfoCount;
                const Achievements_PlayerStatInfo* StatInfo;
                const char* DisplayName;
                const char* Description;
                const char* IconURL;
                const char* FlavorText;
            } V2;
        };
    };


    struct Stats_IngestData
    {
        Stats_IngestData(const char* name, int amount)
            : StatName(name)
            , IngestAmount(amount) {}

    private:
        int ApiVersion = 1;
        const char* StatName;
        int IngestAmount;
    };

    struct Stats_IngestStatOptions
    {
        static inline int s_Version = 1;

        Stats_IngestStatOptions(ProductUserId user, const Stats_IngestData* stats, uint32_t nStats)
        {
            V2.LocalUserId = V2.TargetUserId = user;
            V2.StatsCount = nStats;
            V2.Stats = stats;
        }

    private:
        int ApiVersion = s_Version;
        union
        {
            struct
            {
                ProductUserId UserId;
                const Stats_IngestData* Stats;
                uint32_t StatsCount;
            } V1;
            struct
            {
                ProductUserId LocalUserId;
                const Stats_IngestData* Stats;
                uint32_t StatsCount;
                ProductUserId TargetUserId;
            } V2, V3;
        };
    };

    struct Achievements_UnlockAchievementsOptions
    {
        Achievements_UnlockAchievementsOptions(ProductUserId a1, const char** a2, uint32_t a3)
            : UserId(a1)
            , AchievementIds(a2)
            , AchievementsCount(a3) {}

    private:
        int ApiVersion = 1;
        ProductUserId UserId;
        const char** AchievementIds;
        uint32_t AchievementsCount;
    };

    struct Achievements_AddNotifyAchievementsUnlockedOptions
    {
        static inline int s_Version = 1;

        Achievements_AddNotifyAchievementsUnlockedOptions() = default;

    private:
        int ApiVersion = s_Version;
    };

    struct Achievements_OnQueryDefinitionsCompleteCallbackInfo
    {
        EResult ResultCode;
        void* ClientData;
    };

    struct Connect_LoginCallbackInfo
    {
        EResult ResultCode;
        void* ClientData;
        ProductUserId LocalUserId;
        void* ContinuanceToken;
    };

    struct Achievements_OnQueryPlayerAchievementsCompleteCallbackInfo
    {
        EResult ResultCode;
        void* ClientData;
        ProductUserId UserId;
    };

    struct Stats_IngestStatCompleteCallbackInfo
    {
        int ResultCode;
        void* ClientData;
        ProductUserId LocalUserId;
        ProductUserId TargetUserId;
    };

    struct Achievements_OnUnlockAchievementsCompleteCallbackInfo
    {
        EResult ResultCode;
        void* ClientData;
        ProductUserId UserId;
        uint32_t AchievementsCount;
    };

    struct Achievements_OnAchievementsUnlockedCallbackInfo
    {
        auto AchievementIds() const { return (Achievements_AddNotifyAchievementsUnlockedOptions::s_Version == 1 ? V1.AchievementIds : &V2.AchievementId); }
        auto AchievementsCount() const { return Achievements_AddNotifyAchievementsUnlockedOptions::s_Version == 1 ? V1.AchievementsCount : 1; }

    private:
        union
        {
            struct
            {
                void* ClientData;
                ProductUserId UserId;
                const char** AchievementIds;
                uint32_t AchievementsCount;
            } V1;
            struct
            {
                void* ClientData;
                ProductUserId UserId;
                const char* AchievementId;
                int64_t UnlockTime;
            } V2;
        };
    };

    using Achievements_OnQueryDefinitionsCompleteCallback = void(*)(const Achievements_OnQueryDefinitionsCompleteCallbackInfo* data);
    using Connect_OnLoginCallback = void (*)(const Connect_LoginCallbackInfo* Data);
    using Achievements_OnQueryPlayerAchievementsComplete = void (*)(const Achievements_OnQueryPlayerAchievementsCompleteCallbackInfo* Data);
    using Stats_OnIngestStatCompleteCallback = void (*)(const Stats_IngestStatCompleteCallbackInfo* Data);
    using Achievements_OnUnlockAchievementsCompleteCallback = void(*)(const Achievements_OnUnlockAchievementsCompleteCallbackInfo* Data);
    using Achievements_OnAchievementsUnlockedCallback = void(*)(const Achievements_OnAchievementsUnlockedCallbackInfo* Data);
}

#define HAX_EOS_API(ret, f, args) inline ret (*f)args
#include "hax_eos_api.h"
#undef HAX_EOS_API

namespace Hax::Eos
{
    void Initialize();
}