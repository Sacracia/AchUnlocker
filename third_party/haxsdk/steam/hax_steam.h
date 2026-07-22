#pragma once

#include "../hax.h"

namespace Hax::Steam
{
    class IClient;                  // ISteamClient
    class IUtils;                   // ISteamUtils
    class IUser;                    // ISteamUser
    class IApps;                    // ISteamApps
    class IFriends;                 // ISteamFriends
    class IInput;                   // ISteamInput
    class IInventory;               // ISteamInventory
    class IMatchmaking;             // ISteamMatchmaking
    class IMatchmakingServers;      // ISteamMatchmakingServers
    class IMusic;                   // ISteamMusic
    class INetworking;              // ISteamNetworking
    class INetworkingSockets;       // ISteamNetworkingSockets
    class INetworkingUtils;         // ISteamNetworkingUtils
    class IParentalSettings;        // ISteamParentalSettings
    class IParties;                 // ISteamParties
    class IRemoteStorage;           // ISteamRemoteStorage
    class IScreenshots;             // ISteamScreenshots
    class IUgc;                     // ISteamUGC
    class IUserStats;               // ISteamUserStats
    class IVideo;                   // ISteamVideo
    class IRemotePlay;              // ISteamRemotePlay
    class IController;              // ISteamController
    class IGameServer;              // ISteamGameServer
    class IGameServerStats;         // ISteamGameServerStats

    struct EventMsg;                // CallbackMsg_t
    class Callback;                 // CCallbackBase

    using AsyncCallId = uint64_t;   // SteamAPICall_t
    using HUser = int;              // HSteamUser
    using HPipe = int;              // HSteamPipe
    using EventId = int;            // k_iCallback
    using Id = uint64_t;            // CSteamID

    enum EResult
    {
        kResultNone,
        kResultOk,
        kResultFail,
    };

    enum class DispatchType
    {
        None,
        Auto,
        Manual
    };
}

#define HAX_STEAM_API(ret, f, args) inline ret (*f)args
#include "hax_steam_flat_api.h"
#undef HAX_STEAM_API

namespace Hax::Steam
{
    //
    // General
    //

    template <typename T>
    concept IsEvent = requires { T::kId; };

    void                Initialize(LogFile* logger = nullptr);
    void                Shutdown();
    int                 GetNumInterfaces();
    void                SetDispatchType(DispatchType type);

    IUtils*             Utils();
    IUser*              User();
    IApps*              Apps();
    IFriends*           Friends();
    IInput*             Input();
    IInventory*         Inventory();
    IMatchmaking*       MatchMaking();
    IMatchmakingServers* MatchmakingServers();
    IMusic*             Music();
    INetworking*        Networking();
    INetworkingSockets* NetworkingSockets();
    INetworkingUtils*   NetworkingUtils();
    IParentalSettings*  ParentalSettings();
    IParties*           Parties();
    IRemoteStorage*     RemoteStorage();
    IScreenshots*       Screenshots();
    IUgc*               Ugc();
    IUserStats*         UserStats();
    IVideo*             Video();
    IRemotePlay*        RemotePlay();
    IController*        Controller();

    class IClient
    {
    public:
        virtual HPipe CreateSteamPipe() = 0;
        virtual bool BReleaseSteamPipe( HPipe PipeHandle ) = 0;
        virtual HUser ConnectToGlobalUser( HPipe PipeHandle ) = 0;
        virtual HUser CreateLocalUser( HPipe *pPipeHandle, int eAccountType ) = 0;
        virtual void ReleaseUser( HPipe PipeHandle, HUser hUser ) = 0;
        virtual IUser *GetISteamUser( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual IGameServer *GetISteamGameServer( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual void SetLocalIPBinding( uint32 unIP, uint16 usPort ) = 0; 
        virtual IFriends *GetISteamFriends( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual IUtils *GetISteamUtils( HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual IMatchmaking *GetISteamMatchmaking( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual IMatchmakingServers *GetISteamMatchmakingServers( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual void *GetISteamGenericInterface( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual IUserStats *GetISteamUserStats( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual IGameServerStats *GetISteamGameServerStats( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual IApps *GetISteamApps( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual INetworking *GetISteamNetworking( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual IRemoteStorage *GetISteamRemoteStorage( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
        virtual IScreenshots *GetISteamScreenshots( HUser UserHandle, HPipe PipeHandle, const char *pchVersion ) = 0;
    };

    class IUser
    {
    public:
        bool            BLoggedOn()                                                         { return SteamAPI_ISteamUser_BLoggedOn(this); }
        uint64_t        GetSteamID()                                                        { return SteamAPI_ISteamUser_GetSteamID(this); }
    };

    class IUtils
    {
    public:
        bool            GetImageSize(int iImage, uint32_t* pnWidth, uint32_t* pnHeight)     { return SteamAPI_ISteamUtils_GetImageSize(this, iImage, pnWidth, pnHeight); }
        bool            GetImageRGBA(int iImage, uint8_t* pubDest, int nDestBufferSize)     { return SteamAPI_ISteamUtils_GetImageRGBA(this, iImage, pubDest, nDestBufferSize); }
        uint32_t        GetAppID()                                                          { return SteamAPI_ISteamUtils_GetAppID(this); }
        bool            IsAPICallCompleted(uint64_t hSteamAPICall, bool* pbFailed)          { return SteamAPI_ISteamUtils_IsAPICallCompleted(this, hSteamAPICall, pbFailed); }
        bool            IsOverlayEnabled()                                                  { return SteamAPI_ISteamUtils_IsOverlayEnabled(this); }
        const char*     GetSteamUILanguage()                                                { return SteamAPI_ISteamUtils_GetSteamUILanguage(this); }
    };

    class IApps
    {
    public:
        const char*     GetCurrentGameLanguage()                                            { return SteamAPI_ISteamApps_GetCurrentGameLanguage(this); }
        uint32_t        GetAppInstallDir(uint32_t appID, char* pchFolder, uint32_t cchFolderBufferSize) { return SteamAPI_ISteamApps_GetAppInstallDir(this, appID, pchFolder, cchFolderBufferSize); }
        int             GetLaunchCommandLine(char* pszCommandLine, int cubCommandLine)      { return SteamAPI_ISteamApps_GetLaunchCommandLine(this, pszCommandLine, cubCommandLine); }
        bool            BIsDlcInstalled(uint32_t appID)                                     { return SteamAPI_ISteamApps_BIsDlcInstalled(this, appID); }
    };

    class IUserStats
    {
    public:
        virtual bool    RequestCurrentStats() = 0;
        uint32_t        GetNumAchievements()                                                { return SteamAPI_ISteamUserStats_GetNumAchievements(this); }
        const char*     GetAchievementName(uint32_t i)                                      { return SteamAPI_ISteamUserStats_GetAchievementName(this, i); }
        bool            ClearAchievement(const char* name)                                  { return SteamAPI_ISteamUserStats_ClearAchievement(this, name); }
        bool            GetAchievement(const char* name, bool* achieved)                    { return SteamAPI_ISteamUserStats_GetAchievement(this, name, achieved); }
        bool            SetAchievement(const char* name)                                    { return SteamAPI_ISteamUserStats_SetAchievement(this, name); }
        bool            StoreStats()                                                        { return SteamAPI_ISteamUserStats_StoreStats(this); }
        bool            GetAchievementAndUnlockTime(const char* name, bool* achieved, uint32_t* unlockTime) { return SteamAPI_ISteamUserStats_GetAchievementAndUnlockTime(this, name, achieved, unlockTime); }
        AsyncCallId     RequestGlobalAchievementPercentages()                               { return SteamAPI_ISteamUserStats_RequestGlobalAchievementPercentages(this); }
        bool            GetAchievementAchievedPercent(const char* name, float* percent)     { return SteamAPI_ISteamUserStats_GetAchievementAchievedPercent(this, name, percent); }
        int             GetAchievementIcon(const char* name)                                { return SteamAPI_ISteamUserStats_GetAchievementIcon(this, name); }
        const char*     GetAchievementDisplayAttribute(const char* name, const char* key)   { return SteamAPI_ISteamUserStats_GetAchievementDisplayAttribute(this, name, key); }
        AsyncCallId     RequestUserStats(Id steamIDUser)                                    { return SteamAPI_ISteamUserStats_RequestUserStats(this, steamIDUser); }
    };

    class IFriends
    {
    public:
        bool            SetRichPresence(const char* key, const char* value)                 { return SteamAPI_ISteamFriends_SetRichPresence(this, key, value); }
        int             GetFriendCount(int iFriendFlags)                                    { return SteamAPI_ISteamFriends_GetFriendCount(this, iFriendFlags); }
        uint64_t        GetFriendByIndex(int iFriend, int iFriendFlags)                     { return SteamAPI_ISteamFriends_GetFriendByIndex(this, iFriend, iFriendFlags); }
        const char*     GetFriendPersonaName(uint64_t steamIDFriend)                        { return SteamAPI_ISteamFriends_GetFriendPersonaName(this, steamIDFriend); }
        const char*     GetPlayerNickname(uint64_t steamIDPlayer)                           { return SteamAPI_ISteamFriends_GetPlayerNickname(this, steamIDPlayer); }
        int             GetSmallFriendAvatar(uint64_t steamIDFriend)                        { return SteamAPI_ISteamFriends_GetSmallFriendAvatar(this, steamIDFriend); }
        int             GetMediumFriendAvatar(uint64_t steamIDFriend)                       { return SteamAPI_ISteamFriends_GetMediumFriendAvatar(this, steamIDFriend); }
        int             GetLargeFriendAvatar(uint64_t steamIDFriend)                        { return SteamAPI_ISteamFriends_GetLargeFriendAvatar(this, steamIDFriend); }
    };

    //
    // Callbacks
    //

    class Callback
    {
    public:
                        Callback() = default;
        virtual void    Run(void* param) = 0;
        virtual void    Run(void* param, bool failed, AsyncCallId callId) = 0;
        int             GetEventId() const { return m_EventId; }
        virtual int     GetEventSizeBytes() = 0;

    protected:
        uint8_t         m_Flags = 0;
        EventId         m_EventId = 0;
    };

    struct EventMsg
    {
        HUser      User;
        EventId         Id;
        uint8_t*        Event;
        int             EventSize;
    };

    void                HandleCallback(HPipe hPipe, EventMsg* msg);
    void                AddEventAction(EventId eventId, void(*action)(void*), int eventSize);
    template <IsEvent T>
    void                AddEventAction(void(*action)(T*)) { AddEventAction(T::kId, (void(*)(void*))action, sizeof(T)); }
    void                RemoveEventAction(EventId eventId, void(*action)(void*));
    template <IsEvent T>
    void                RemoveEventAction(void(*action)(void*)) { RemoveEventAction(T::kId, action); }
    void                OnAsyncCallCompleteDo(AsyncCallId id, void(*action)(void*,bool));

    struct SteamAPICallCompleted
    {
        static constexpr EventId kId = 703;

        AsyncCallId     CallId;
        EventId         CompletedEventId;
        uint32_t        CompletedEventSize;
    };

    struct UserStatsReceived
    {
        static constexpr EventId kId = 1100 + 1;

        uint64_t		GameId;
        EResult		    Result;
        Id	            UserId;
    };

    struct GlobalAchievementPercentagesReady
    {
        static constexpr EventId kId = 1100 + 10;

        uint64_t		GameId;
        EResult		    Result;
    };

    struct UserAchievementIconFetched
    {
        constexpr static EventId kId = 1109;

        uint64_t	    GameID;
        char		    AchievementName[128];
        bool		    Achieved;
        int			    IconHandle;
    };

    struct UserAchievementStored
    {
        constexpr static EventId kId = 1100 + 3;

        uint64		GameID;
        bool		GroupAchievement;
        char		AchievementName[128];
        uint32		CurProgress;
        uint32		MaxProgress;
    };
}