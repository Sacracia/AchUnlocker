#pragma once

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <process.h>
#include <shlwapi.h>
#include <psapi.h>
#include <io.h>
#include <fcntl.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "Shlwapi.lib")

#undef LoadIcon

#include <cstdint>
#include <fstream>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <unordered_map>
#include <queue>
#include <condition_variable>

#include <third_party/haxsdk/gui/hax_gui_dx11.h>
#include <third_party/haxsdk/steam/hax_steam.h>
#include <third_party/haxsdk/eos/hax_eos.h>
#include <third_party/minhook/MinHook.h>