#include "hax_steam.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <malloc.h>

#include <algorithm>

#include "../hax.h"

namespace Hax::Steam
{
    struct AdapterNode
    {
        char _padding[16];
        HUser User;
        HPipe Pipe;
        const char* Name;
        void* Adapter;
    };

    class EventListener;
    class AsyncCallListener;

    static HMODULE g_hSteamApi, g_hSteamClient;
    static AdapterNode** g_NodesArray;
    static int* g_NumNodes;
    static Hax::HashMap<int, EventListener*> g_Listeners;
    static AsyncCallListener* g_AsyncCallListener;
    static DispatchType g_DispatchType;

    static const uint8_t* FindPattern(const uint8_t* startAddress, size_t searchSize, const uint8_t* pattern, const char* mask);
    static void* GetAdapter(const char* name);
    static void* GetFlatApi(const char* name);

    void Initialize(Hax::LogFile* logger)
    {
        g_hSteamApi = ::GetModuleHandleA("steam_api64.dll");
        HAX_PANIC(g_hSteamApi != 0, logger, L"Failed to find steam api module!");

        g_hSteamClient = ::GetModuleHandleA("steamclient64.dll");
        HAX_PANIC(g_hSteamClient != 0, logger, L"Failed to find steam client module!");

        {
            const uint8_t pattern[] =
            {
                0x3B, 0x3D, 0x00, 0x00, 0x00, 0x00,
                0x7D, 0x00,
                0x48, 0x63, 0xC7,
                0x48, 0x8D, 0x0C, 0x80,
                0x48, 0x8B, 0x05, 0x00, 0x00, 0x00, 0x00,
                0x39, 0x3C, 0xC8
            };
            const char mask[] = "xx????x?xxxxxxxxxx????xxx";
            const uint8_t* ptr = FindPattern((const uint8_t*)g_hSteamClient, 0x2000000, pattern, mask);
            printf("Code = %p\n", ptr);
            HAX_PANIC(ptr != nullptr, logger, L"Failed to find steam adapters: wrong pattern");

            g_NumNodes = (int*)((uintptr_t)ptr + 6 + (int64_t) * (int*)(ptr + 2));
            ptr += 15;
            g_NodesArray = (AdapterNode**)((uintptr_t)ptr + 7 + (int64_t) * (int*)(ptr + 3));
        }

        {
            #define HAX_STEAM_API(ret, f, args) f = (decltype(f))GetFlatApi(#f)
            #include "hax_steam_flat_api.h"
            #undef HAX_STEAM_API
        }

        g_Listeners.Reserve(16);
        g_AsyncCallListener = New<AsyncCallListener>();
    }

    void Shutdown()
    {
        for (auto& p : g_Listeners)
            Delete(p.Value);
        g_Listeners.ClearFree();
        g_NumNodes = 0;
    }

    bool ReadyToUse()
    {
        return g_NumNodes ? *g_NumNodes > 0 : false;
    }

    int GetNumInterfaces()
    {
        return g_NumNodes ? *g_NumNodes : 0;
    }

    IUtils* Utils()
    {
        static IUtils* s_Instance = (IUtils*)GetAdapter("SteamUtils");
        if (s_Instance == nullptr)
            s_Instance = (IUtils*)GetAdapter("SteamUtils");
        return s_Instance;
    }

    IUser* User()
    {
        static IUser* s_Instance;
        if (s_Instance == nullptr)
            s_Instance = (IUser*)GetAdapter("SteamUser");
        return s_Instance;
    }

    IApps* Apps()
    {
        static IApps* s_Instance = (IApps*)GetAdapter("STEAMAPPS");
        return s_Instance;
    }

    IFriends* Friends()
    {
        static IFriends* s_Instance = (IFriends*)GetAdapter("SteamFriends");
        return s_Instance;
    }

    IInput* Input()
    {
        static IInput* s_Instance = (IInput*)GetAdapter("SteamInput");
        return s_Instance;
    }

    IInventory* Inventory()
    {
        static IInventory* s_Instance = (IInventory*)GetAdapter("STEAMINVENTORY");
        return s_Instance;
    }

    IMatchmaking* MatchMaking()
    {
        static IMatchmaking* s_Instance = (IMatchmaking*)GetAdapter("SteamMatchMaking");
        return s_Instance;
    }

    IMatchmakingServers* MatchmakingServers()
    {
        static IMatchmakingServers* s_Instance = (IMatchmakingServers*)GetAdapter("SteamMatchMakingServers");
        return s_Instance;
    }

    IMusic* Music()
    {
        static IMusic* s_Instance = (IMusic*)GetAdapter("STEAMMUSIC");
        return s_Instance;
    }

    INetworking* Networking()
    {
        static INetworking* s_Instance = (INetworking*)GetAdapter("SteamNetworking");
        return s_Instance;
    }

    INetworkingSockets* NetworkingSockets()
    {
        static INetworkingSockets* s_Instance = (INetworkingSockets*)GetAdapter("SteamNetworkingSockets");
        return s_Instance;
    }

    INetworkingUtils* NetworkingUtils()
    {
        static INetworkingUtils* s_Instance = (INetworkingUtils*)GetAdapter("SteamNetworkingUtils");
        return s_Instance;
    }

    IParentalSettings* ParentalSettings()
    {
        static IParentalSettings* s_Instance = (IParentalSettings*)GetAdapter("STEAMPARENTALSETTINGS");
        return s_Instance;
    }

    IParties* Parties()
    {
        static IParties* s_Instance = (IParties*)GetAdapter("SteamParties");
        return s_Instance;
    }

    IRemoteStorage* RemoteStorage()
    {
        static IRemoteStorage* s_Instance = (IRemoteStorage*)GetAdapter("STEAMREMOTESTORAGE");
        return s_Instance;
    }

    IScreenshots* Screenshots()
    {
        static IScreenshots* s_Instance = (IScreenshots*)GetAdapter("STEAMSCREENSHOTS");
        return s_Instance;
    }

    IUgc* Ugc()
    {
        static IUgc* s_Instance = (IUgc*)GetAdapter("STEAMUGC");
        return s_Instance;
    }

    IUserStats* UserStats()
    {
        static IUserStats* s_Instance = (IUserStats*)GetAdapter("STEAMUSERSTATS");
        if (s_Instance == nullptr)
            s_Instance = (IUserStats*)GetAdapter("STEAMUSERSTATS");
        return s_Instance;
    }

    IVideo* Video()
    {
        static IVideo* s_Instance = (IVideo*)GetAdapter("STEAMVIDEO");
        return s_Instance;
    }

    IRemotePlay* RemotePlay()
    {
        static IRemotePlay* s_Instance = (IRemotePlay*)GetAdapter("STEAMREMOTEPLAY");
        return s_Instance;
    }

    IController* Controller()
    {
        static IController* s_Instance = (IController*)GetAdapter("SteamController");
        return s_Instance;
    }

    class EventListener : public Callback
    {
    public:
        EventListener(int iCallback, int cbSize) : m_EventSize(cbSize)
        {
            HAX_ASSERT(iCallback != SteamAPICallCompleted::kId);
            m_EventId = iCallback;
            if (g_DispatchType == DispatchType::Auto)
                SteamAPI_RegisterCallback(this, iCallback);
        }

        ~EventListener()
        {
            if (g_DispatchType == DispatchType::Auto)
                SteamAPI_UnregisterCallback(this);
        }

        void Run(void* event) override
        {
            printf("%d\n", m_EventId);
            for (auto& func : Actions)
                func(event);
        }

        void Run(void* event, bool failed, AsyncCallId callId) override
        {
            HAX_ASSERT(false);
        }

        int GetEventSizeBytes() override 
        { 
            return m_EventSize;
        }

        Vector<void(*)(void*)> Actions{};

    protected:
        int m_EventSize;
    };

    class AsyncCallListener : public Callback
    {
    public:
        AsyncCallListener()
        {
            m_EventId = SteamAPICallCompleted::kId;
            if (g_DispatchType == DispatchType::Auto)
                SteamAPI_RegisterCallback(this, m_EventId);
        }

        ~AsyncCallListener()
        {
            if (g_DispatchType == DispatchType::Auto)
                SteamAPI_UnregisterCallback(this);
        }

        void Run(void* event) override
        {
            SteamAPICallCompleted* callCompleted = (SteamAPICallCompleted*)event;
            void* result = _alloca(callCompleted->CompletedEventSize);
            bool failed;
            if (SteamAPI_ISteamUtils_GetAPICallResult(Utils(), callCompleted->CallId, result, callCompleted->CompletedEventSize, callCompleted->CompletedEventId, &failed))
            {
                if (auto* listener = g_Listeners.Get(callCompleted->CompletedEventId))
                    (*listener)->Run(result);

                AsyncCallId callId = callCompleted->CallId;
                auto* iter = std::find_if(Actions.begin(), Actions.end(), [callId](const auto& o) { return o.First == callId; });
                if (iter != Actions.end())
                {
                    iter->Second(event, failed);
                    Actions.Erase(iter);
                }
            }
        }

        void Run(void* event, bool failed, AsyncCallId callId) override
        {
            HAX_ASSERT(false);
        }

        int GetEventSizeBytes() override 
        { 
            return (int)sizeof(SteamAPICallCompleted);
        }

        Vector<Pair<AsyncCallId, void(*)(void*, bool)>> Actions;
    };

    void SetDispatchType(DispatchType type)
    {
        HAX_ASSERT(type != DispatchType::None);
        if (g_DispatchType == type)
            return;

        HAX_ASSERT(g_DispatchType == DispatchType::None);
        g_DispatchType = type;
        if (type == DispatchType::Auto)
        {
            SteamAPI_RegisterCallback(g_AsyncCallListener, SteamAPICallCompleted::kId);
            for (auto p : g_Listeners)
                SteamAPI_RegisterCallback(p.Value, p.Key);
        }
    }

    void HandleCallback(HPipe hPipe, EventMsg* msg)
    {
        if (g_DispatchType == DispatchType::None)
            SetDispatchType(DispatchType::Manual);

        if (msg->Id == SteamAPICallCompleted::kId)
        {
            g_AsyncCallListener->Run((void*)msg->Event);
        }
        else
        {
            EventListener** listener = g_Listeners.Get(msg->Id);
            if (listener != nullptr)
                (*listener)->Run(msg->Event);
        }
    }

    void AddEventAction(EventId eventId, void(*action)(void*), int eventSize)
    {
        HAX_ASSERT(eventId != SteamAPICallCompleted::kId);
        EventListener*& listener = g_Listeners.FindOrAdd(eventId);
        if (listener == nullptr)
        {
            listener = New<EventListener>(eventId, eventSize);
            listener->Actions.Reserve(10);
        }
        listener->Actions.PushBack(action);
    }

    void RemoveEventAction(EventId eventId, void(*action)(void*))
    {
        HAX_ASSERT(eventId != SteamAPICallCompleted::kId);
        EventListener** listener = g_Listeners.Get(eventId);
        if (listener != nullptr)
        {
            auto& actions = (*listener)->Actions;
            if (auto* iter = actions.Find(action); iter != actions.end())
                actions.Erase(iter);
        }
    }

    void OnAsyncCallCompleteDo(AsyncCallId id, void(*action)(void*, bool))
    {
        g_AsyncCallListener->Actions.PushBack({ id, action });
    }

    static const uint8_t* FindPattern(const uint8_t* startAddress, size_t searchSize, const uint8_t* pattern, const char* mask) 
    {
        size_t patternLength = strlen(mask);

        for (size_t i = 0; i < searchSize - patternLength; i++) 
        {
            bool found = true;

            for (size_t j = 0; j < patternLength; j++) 
            {
                if (mask[j] != '?' && pattern[j] != startAddress[i + j]) {
                    found = false;
                    break;
                }
            }

            if (found)
                return startAddress + i;
        }

        return nullptr;
    }

    static void* GetAdapter(const char* name)
    {
        HAX_ASSERT(g_NodesArray != nullptr);

        AdapterNode* nodes = *g_NodesArray;
        HAX_ASSERT(nodes != nullptr);

        size_t len = strlen(name);

        for (int i = 0; i < *g_NumNodes; ++i)
        {
            AdapterNode& node = nodes[i];
            if (strncmp(node.Name, name, len) == 0)
                return node.Adapter;
        }

        return nullptr;
    }

    static void* GetFlatApi(const char* name)
    {
        HAX_ASSERT(g_hSteamApi != 0);
        return ::GetProcAddress(g_hSteamApi, name);
    }
}