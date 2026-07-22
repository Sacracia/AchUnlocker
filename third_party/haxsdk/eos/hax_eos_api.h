
#ifdef HAX_EOS_API
HAX_EOS_API(Hax::Eos::HAchievements, EOS_Platform_GetAchievementsInterface, (Hax::Eos::HPlatform handle));
HAX_EOS_API(Hax::Eos::HStats, EOS_Platform_GetStatsInterface, (Hax::Eos::HPlatform handle));
HAX_EOS_API(void, EOS_Achievements_QueryDefinitions, (Hax::Eos::HAchievements handle, const Hax::Eos::Achievements_QueryDefinitionsOptions* options, void* clientData, Hax::Eos::Achievements_OnQueryDefinitionsCompleteCallback completionDelegate));
HAX_EOS_API(uint32_t, EOS_Achievements_GetAchievementDefinitionCount, (Hax::Eos::HAchievements handle, const Hax::Eos::Achievements_GetAchievementDefinitionCountOptions* options));
HAX_EOS_API(Hax::Eos::EResult, EOS_Achievements_CopyAchievementDefinitionByIndex, (Hax::Eos::HAchievements handle, const Hax::Eos::Achievements_CopyAchievementDefinitionByIndexOptions* options, Hax::Eos::Achievements_Definition** outDefinition));
HAX_EOS_API(Hax::Eos::EResult, EOS_Achievements_CopyAchievementDefinitionV2ByIndex, (Hax::Eos::HAchievements Handle, const Hax::Eos::Achievements_CopyAchievementDefinitionByIndexOptions* Options, Hax::Eos::Achievements_Definition** OutDefinition));

HAX_EOS_API(void, EOS_Connect_Login, (Hax::Eos::HConnect Handle, const Hax::Eos::Connect_LoginOptions* Options, void* ClientData, Hax::Eos::Connect_OnLoginCallback CompletionDelegate));
HAX_EOS_API(void, EOS_Achievements_QueryPlayerAchievements, (Hax::Eos::HAchievements Handle, const Hax::Eos::Achievements_QueryPlayerAchievementsOptions* Options, void* ClientData, Hax::Eos::Achievements_OnQueryPlayerAchievementsComplete Callback));
HAX_EOS_API(uint32_t, EOS_Achievements_GetPlayerAchievementCount, (Hax::Eos::HAchievements Handle, const Hax::Eos::Achievements_GetPlayerAchievementCountOptions* Options));
HAX_EOS_API(void, EOS_Achievements_Definition_Release, (Hax::Eos::Achievements_Definition* AchievementDefinition));
HAX_EOS_API(void, EOS_Achievements_DefinitionV2_Release, (Hax::Eos::Achievements_Definition* AchievementDefinition));
HAX_EOS_API(Hax::Eos::EResult, EOS_Achievements_CopyPlayerAchievementByIndex, (Hax::Eos::HAchievements Handle, const Hax::Eos::Achievements_CopyPlayerAchievementByIndexOptions* Options, Hax::Eos::Achievements_PlayerAchievement** OutPlayerAchievement));
HAX_EOS_API(void, EOS_Achievements_PlayerAchievement_Release, (Hax::Eos::Achievements_PlayerAchievement* PlayerAchievement));
HAX_EOS_API(Hax::Eos::HConnect, EOS_Platform_GetConnectInterface, (Hax::Eos::HPlatform Handle));
HAX_EOS_API(void, EOS_Stats_IngestStat, (Hax::Eos::HStats Handle, const Hax::Eos::Stats_IngestStatOptions* Options, void* ClientData, const Hax::Eos::Stats_OnIngestStatCompleteCallback CompletionDelegate));
HAX_EOS_API(Hax::Eos::EResult, EOS_Achievements_UnlockAchievements, (Hax::Eos::HAchievements Handle, const Hax::Eos::Achievements_UnlockAchievementsOptions* Options, void* ClientData, const Hax::Eos::Achievements_OnUnlockAchievementsCompleteCallback CompletionDelegate));
HAX_EOS_API(void, EOS_Achievements_AddNotifyAchievementsUnlocked, (Hax::Eos::HAchievements Handle, const Hax::Eos::Achievements_AddNotifyAchievementsUnlockedOptions* Options, void* ClientData, const Hax::Eos::Achievements_OnAchievementsUnlockedCallback NotificationFn));
HAX_EOS_API(void, EOS_Achievements_AddNotifyAchievementsUnlockedV2, (Hax::Eos::HAchievements Handle, const Hax::Eos::Achievements_AddNotifyAchievementsUnlockedOptions* Options, void* ClientData, const Hax::Eos::Achievements_OnAchievementsUnlockedCallback NotificationFn));

HAX_EOS_API(const char*, EOS_GetVersion, ());
#endif
