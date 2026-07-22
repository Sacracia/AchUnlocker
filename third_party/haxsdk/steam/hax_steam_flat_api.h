#ifdef HAX_STEAM_API

HAX_STEAM_API(bool, SteamAPI_Init, ());
HAX_STEAM_API(int, SteamInternal_SteamAPI_Init, (const char* versions, void* msg));

HAX_STEAM_API(Hax::Steam::HPipe, SteamAPI_GetHSteamPipe, ());
HAX_STEAM_API(Hax::Steam::HUser, SteamAPI_GetHSteamUser, ());
HAX_STEAM_API(void, SteamAPI_RegisterCallback, (Hax::Steam::Callback* callback, int iCallback));
HAX_STEAM_API(void, SteamAPI_UnregisterCallback, (Hax::Steam::Callback* callback));
HAX_STEAM_API(void, SteamAPI_RunCallbacks, ());

// Manual Dispatch
HAX_STEAM_API(void, SteamAPI_ManualDispatch_RunFrame, (int hSteamPipe));
HAX_STEAM_API(bool, SteamAPI_ManualDispatch_GetNextCallback, (int hSteamPipe, Hax::Steam::EventMsg* pCallbackMsg));
HAX_STEAM_API(void, SteamAPI_ManualDispatch_FreeLastCallback, (int hSteamPipe));
HAX_STEAM_API(bool, SteamAPI_ManualDispatch_GetAPICallResult, (Hax::Steam::HPipe hSteamPipe, Hax::Steam::AsyncCallId hSteamAPICall, void *pCallback, int cubCallback, int iCallbackExpected, bool *pbFailed));

// IUser
HAX_STEAM_API(bool, SteamAPI_ISteamUser_BLoggedOn, (Hax::Steam::IUser* __this));
HAX_STEAM_API(uint64_t, SteamAPI_ISteamUser_GetSteamID, (Hax::Steam::IUser* __this));

// IUtils
HAX_STEAM_API(bool, SteamAPI_ISteamUtils_GetImageSize, (Hax::Steam::IUtils* __this, int iImage, uint32_t* pnWidth, uint32_t* pnHeight));
HAX_STEAM_API(bool, SteamAPI_ISteamUtils_GetImageRGBA, (Hax::Steam::IUtils* __this, int iImage, uint8_t* pubDest, int nDestBufferSize));
HAX_STEAM_API(uint32_t, SteamAPI_ISteamUtils_GetAppID, (Hax::Steam::IUtils* __this));
HAX_STEAM_API(bool, SteamAPI_ISteamUtils_IsAPICallCompleted, (Hax::Steam::IUtils* __this, uint64_t hSteamAPICall, bool* pbFailed));
HAX_STEAM_API(bool, SteamAPI_ISteamUtils_IsOverlayEnabled, (Hax::Steam::IUtils* __this));
HAX_STEAM_API(const char*, SteamAPI_ISteamUtils_GetSteamUILanguage, (Hax::Steam::IUtils* __this));
HAX_STEAM_API(bool, SteamAPI_ISteamUtils_GetAPICallResult, (Hax::Steam::IUtils* __this, Hax::Steam::AsyncCallId hSteamAPICall, void *pCallback, int cubCallback, int iCallbackExpected, bool *pbFailed ));

// IApps
HAX_STEAM_API(const char*, SteamAPI_ISteamApps_GetCurrentGameLanguage, (Hax::Steam::IApps* __this));
HAX_STEAM_API(uint32_t, SteamAPI_ISteamApps_GetAppInstallDir, (Hax::Steam::IApps* __this, uint32_t appID, char* pchFolder, uint32_t cchFolderBufferSize));
HAX_STEAM_API(int, SteamAPI_ISteamApps_GetLaunchCommandLine, (Hax::Steam::IApps* __this, char* pszCommandLine, int cubCommandLine));
HAX_STEAM_API(bool, SteamAPI_ISteamApps_BIsDlcInstalled, (Hax::Steam::IApps* __this, uint32_t appID));

// IUserStats
HAX_STEAM_API(bool, SteamAPI_ISteamUserStats_RequestCurrentStats, (Hax::Steam::IUserStats* __this));
HAX_STEAM_API(uint32_t, SteamAPI_ISteamUserStats_GetNumAchievements, (Hax::Steam::IUserStats* __this));
HAX_STEAM_API(const char*, SteamAPI_ISteamUserStats_GetAchievementName, (Hax::Steam::IUserStats* __this, uint32_t i));
HAX_STEAM_API(bool, SteamAPI_ISteamUserStats_ClearAchievement, (Hax::Steam::IUserStats* __this, const char* name));
HAX_STEAM_API(bool, SteamAPI_ISteamUserStats_GetAchievement, (Hax::Steam::IUserStats* __this, const char* name, bool* achieved));
HAX_STEAM_API(bool, SteamAPI_ISteamUserStats_SetAchievement, (Hax::Steam::IUserStats* __this, const char* name));
HAX_STEAM_API(bool, SteamAPI_ISteamUserStats_StoreStats, (Hax::Steam::IUserStats* __this));
HAX_STEAM_API(bool, SteamAPI_ISteamUserStats_GetAchievementAndUnlockTime, (Hax::Steam::IUserStats* __this, const char* name, bool* pbAchieved, uint32_t* unlockTime));
HAX_STEAM_API(uint64_t, SteamAPI_ISteamUserStats_RequestGlobalAchievementPercentages, (Hax::Steam::IUserStats* __this));
HAX_STEAM_API(bool, SteamAPI_ISteamUserStats_GetAchievementAchievedPercent, (Hax::Steam::IUserStats* __this, const char* name, float* percent));
HAX_STEAM_API(int, SteamAPI_ISteamUserStats_GetAchievementIcon, (Hax::Steam::IUserStats* __this, const char* name));
HAX_STEAM_API(const char*, SteamAPI_ISteamUserStats_GetAchievementDisplayAttribute, (Hax::Steam::IUserStats* __this, const char* name, const char* key));
HAX_STEAM_API(Hax::Steam::AsyncCallId, SteamAPI_ISteamUserStats_RequestUserStats, (Hax::Steam::IUserStats* __this, uint64_t steamIDUser));

// IFriends
HAX_STEAM_API(bool, SteamAPI_ISteamFriends_SetRichPresence, (Hax::Steam::IFriends* __this, const char* key, const char* value));
HAX_STEAM_API(int, SteamAPI_ISteamFriends_GetFriendCount, (Hax::Steam::IFriends* __this, int iFriendFlags));
HAX_STEAM_API(uint64_t, SteamAPI_ISteamFriends_GetFriendByIndex, (Hax::Steam::IFriends* __this, int iFriend, int iFriendFlags));
HAX_STEAM_API(const char*, SteamAPI_ISteamFriends_GetFriendPersonaName, (Hax::Steam::IFriends* __this, uint64_t steamIDFriend));
HAX_STEAM_API(const char*, SteamAPI_ISteamFriends_GetPlayerNickname, (Hax::Steam::IFriends* __this, uint64_t steamIDPlayer));
HAX_STEAM_API(int, SteamAPI_ISteamFriends_GetSmallFriendAvatar, (Hax::Steam::IFriends* __this, uint64_t steamIDFriend));
HAX_STEAM_API(int, SteamAPI_ISteamFriends_GetMediumFriendAvatar, (Hax::Steam::IFriends* __this, uint64_t steamIDFriend));
HAX_STEAM_API(int, SteamAPI_ISteamFriends_GetLargeFriendAvatar, (Hax::Steam::IFriends* __this, uint64_t steamIDFriend));

#endif