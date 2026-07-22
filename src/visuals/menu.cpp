#include "../pch.h"

#include "../achievements.h"
#include "../resource.h"

using namespace Hax;

extern void SteamUnlockAch(size_t i); // steam.cpp
extern void SteamUnlockAllAchs(); // steam.cpp
extern size_t SteamGetSortedIndex(size_t i); // steam.cpp
extern void EosUnlockAch(size_t i); // eos.cpp
extern void EosUnlockAllAchs(); // eos.cpp

extern HMODULE g_CheatHandle; // dllmain.cpp

struct PopupState { bool Opened, IsFirstFrame; };

static Gui::FontHandle g_Regular, g_Bold, g_Medium, g_SemiBold, g_Icons;
static Gui::TextureHandle g_GameIcon = 0, g_EmptyIcon = 0;
static float g_FontSize = 13.f;
static wchar_t g_SearchBuf[16];
static bool g_Global;

// Menu general

static void BeginMenu(HWND hWnd);
static void EndMenu_();
static void BeginMainArea();
static void EndMainArea();
static void DrawHeader();

// Menu widgets

static void DrawTotalAch(Vector2 pos);
static float GetTotalAchW();

static void Image(Gui::TextureHandle img, Vector2 size);
static void Label(Gui::FontHandle font, WStringView text, float size, Gui::Color col);
static void DrawMark(Vector2 p1);
static bool UnlockBtn(size_t id, Vector2 pos, bool unlocked);
static void DrawAch(size_t i);
static void DrawGlobalAch(size_t i);

static float GetDropdownItemH();
static bool DropdownItem(WStringView preview);
static bool DropdownBtn(size_t id, WStringView preview, float w);
static void OpenDropdown(size_t id);
static void CloseDropdown(size_t id);
static bool BeginDropdown(size_t id, float w, size_t nItems);
static void EndDropdown();

static Vector2 GetSearchBarSize();
static void SearchBar();

static Vector2 GetUnlockAllBtnSize();
static bool UnlockAllBtn();

// Helper funcs

static void UpdateIconTex(size_t i);
static size_t GetNumAchievementsUnlocked();

// Public funcs

void Initialize()
{
    Gui::CreateLayer(L"Popups", 1);

    g_FontSize = Gui::Scale(g_FontSize);

    g_Icons = Gui::LoadFont(Gui::GetResourceData((Handle)g_CheatHandle, IDR_WOFF21, L"WOFF2"));

    g_Bold = Gui::LoadSystemFont(L"Segoe UI", Gui::FontWeight::Bold);
    g_Medium = Gui::LoadSystemFont(L"Segoe UI", Gui::FontWeight::Medium);
    g_SemiBold = Gui::LoadSystemFont(L"Segoe UI", Gui::FontWeight::SemiBold);
    g_Regular = Gui::LoadSystemFont(L"Segoe UI", Gui::FontWeight::Regular);

    g_GameIcon = g_EmptyIcon = Gui::LoadImageFromMemory(Gui::GetResourceData((Handle)g_CheatHandle, IDR_JPEG1, L"JPEG"));

    {
        wchar_t exePath[MAX_PATH];
        GetModuleFileNameW(NULL, exePath, MAX_PATH);

        HICON hGameIcon = nullptr;
        UINT iconCount = PrivateExtractIconsW(exePath, 0, 256, 256, &hGameIcon, nullptr, 1, 0);

        g_GameIcon = Gui::LoadIcon((Handle)hGameIcon);
    }
}

void DrawMenu(HWND hWnd)
{
    BeginMenu(hWnd);
    Gui::BeginVertical();
    {
        DrawHeader();

        BeginMainArea();
        {
            Gui::Space(18_px);
            const float spacing = 12_px;
            Gui::BeginHorizontal(spacing);
            {
                Gui::BeginVertical(5_px);
                if (g_Platform == 1 && DropdownBtn(HAX_LINE, g_Global ? L"Global" : L"Personal", 150_px))
                    OpenDropdown(Hash(L"Dropdown1"));

                if (BeginDropdown(Hash(L"Dropdown1"), 150_px, 1))
                {
                    if (DropdownItem(g_Global ? L"Personal" : L"Global"))
                    {
                        g_Global = !g_Global;
                        CloseDropdown(Hash(L"Dropdown1"));
                        memset(g_SearchBuf, sizeof(g_SearchBuf), 0);
                    }
                    EndDropdown();
                }
                Gui::EndVertical();

                const float btnW = GetUnlockAllBtnSize().X;
                Gui::Space(Gui::GetContentRegionAvail().X - GetSearchBarSize().X - btnW - spacing);
                SearchBar();
                if (!g_Global && UnlockAllBtn())
                    if (g_Platform == 1) SteamUnlockAllAchs(); else EosUnlockAllAchs();
            }
            Gui::EndHorizontal();
            Gui::Space(18_px);

            Gui::BeginVertical(8_px);
            {
                if (!g_Global)
                {
                    size_t nAchs = g_Achievements.size();
                    for (size_t i = 0; i < nAchs; ++i)
                    {
                        if (g_SearchBuf[0] == '\0' || ::StrStrIW(g_Achievements[i].Name.c_str(), g_SearchBuf) != nullptr)
                            DrawAch(i);
                    }
                }
                else
                {
                    size_t nAchs = g_Achievements.size();
                    for (size_t i = 0; i < nAchs; ++i)
                    {
                        size_t index = SteamGetSortedIndex(i);
                        if (g_SearchBuf[0] == '\0' || ::StrStrIW(g_Achievements[index].Name.c_str(), g_SearchBuf) != nullptr)
                            DrawGlobalAch(index);
                    }
                }
            }
            Gui::EndVertical();
        }
        EndMainArea();
    }
    Gui::EndVertical();
    EndMenu_();
}

// Widgets

static void Image(Gui::TextureHandle img, Vector2 size)
{
    Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), size);
    Gui::PlaceItem(size);
    if (Gui::IsItemVisible(bounds))
        Gui::DrawImage(img, bounds.Min, bounds.Max);
}

static void BeginMenu(HWND hWnd)
{
    const Rect menuBounds = {Vector2(), Gui::GetViewportSize()};

    constexpr size_t id = Hash("AchMenu");
    Gui::Interact(id, menuBounds);

    static Optional<Vector2> s_MouseToWindowOffset;
    if (Gui::IsItemActive(id))
    {
        POINT screenMousePoint;
        ::GetCursorPos(&screenMousePoint);
        Vector2 absMousePos((float)screenMousePoint.x, (float)screenMousePoint.y);

        if (!s_MouseToWindowOffset.HasValue())
            s_MouseToWindowOffset = Hax::Gui::GetMousePos();
        else
        {
            Vector2 newWinPos = absMousePos - *s_MouseToWindowOffset;
            ::SetWindowPos(hWnd, 0, (int)newWinPos.X, (int)newWinPos.Y, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
    else
        s_MouseToWindowOffset.Reset();

    Gui::BeginContainer(id, {.W = menuBounds.GetSize().X, .H = menuBounds.GetSize().Y});
}

static void EndMenu_()
{
    Gui::EndContainer();
}

static void Label(Gui::FontHandle font, WStringView text, float size, Gui::Color col)
{
    Hax::Gui::FontMetrics metrics = Hax::Gui::GetFontMetrics(font, size);

    float extra = metrics.LineHeight - metrics.Ascent;

    Vector2 textSize = Gui::CalcTextSize(font, text, size);
    textSize.Y -= extra;

    Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), textSize);
    Gui::PlaceItem(bounds.GetSize());
    if (Gui::IsItemVisible(bounds))
        Gui::DrawString(font, text, {bounds.Min.X, bounds.Min.Y - extra}, size, {.Color = col});
}

static void BeginMainArea()
{
    Vector2 size = Gui::GetContentRegionAvail();
    Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), size);
    Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x191C24FF});

    Gui::ScrollStyle style;
    style.TrackWidth = 8_px;
    style.ThumbPadding = 2_px;
    style.TrackCol = 0x0;
    style.ThumbCol = style.ThumbHovCol = style.ThumbActiveCol = 0x697281FF;
    Gui::BeginContainer(HAX_LINE, {.W = size.X, .H = size.Y, .Clip = true, .ScrollY = true, .Style = style});
    Gui::BeginHorizontal();
    Gui::Space(18_px);
    Gui::BeginContainer(HAX_LINE, {.W = size.X - 18_px * 2.f, .FitY = true});
    Gui::BeginVertical();
}

static void EndMainArea()
{
    Gui::Dummy({0.f, 10_px});
    Gui::EndVertical();
    Gui::EndContainer();
    Gui::EndHorizontal();
    Gui::EndContainer();
}

static void UpdateIconTex(size_t i)
{
    auto& ach = g_Achievements[i];
    std::vector<uint8_t>& pixels = ach.Icon.Pixels;
    if (!pixels.empty())
    {
        std::lock_guard<std::mutex> lock(g_PixelsMutex);

        Gui::TextureHandle& handle = ach.Icon.GpuTexture;
        std::pair<uint32_t, uint32_t> size = {ach.Icon.W, ach.Icon.H};

        if (handle != 0)
            Gui::UnloadImage(handle);
        handle = Gui::LoadImageFromPixels({pixels.data(), pixels.size()}, size.first, size.second);
        std::vector<uint8_t>().swap(pixels); 
    }
}

static void DrawMark(Vector2 p1)
{
    float px6 = 6_px;
    Vector2 p2 =Vector2(p1.X + px6, p1.Y + px6);
    Vector2 p3 = {p2.X + px6, p1.Y};
    
    const float th = 2_px;
    const float d = th / 2.83f;
    Gui::DrawLine(p1, p2 + Vector2(d , d), {.FillColor = 0xFFFFFFFF, .Th = th});
    Gui::DrawLine(p2 + Vector2(-d, d), p3, {.FillColor = 0xFFFFFFFF, .Th = th});
}

static float GetDropdownItemH()
{
    return 10_px * 2.f + Gui::GetFontMetrics(g_Medium, 16_px).LineHeight;
}

static bool DropdownItem(WStringView preview)
{
    const Vector2 padding = {10_px, 10_px};
    const Vector2 size = {Gui::GetContentRegionAvail().X, Gui::GetFontMetrics(g_Medium, 16_px).LineHeight + padding.Y * 2.f};
    const Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), size);

    Gui::PlaceItem(size);
    if (!Gui::IsItemVisible(bounds))
        return false;

    auto res = Gui::Interact(Hash(preview), bounds);
    if (res.Hovered)
        Gui::SetMouseIcon(Gui::MouseIcon_Hand);

    Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = Gui::Color(res.Hovered ? 0x2D3547FF : 0x282F3FFF)});
    Gui::DrawString(g_Medium, preview, bounds.Min + padding, 16_px, {.Color = 0xE3E3E3FF});

    return res.Clicked;
}

static bool DropdownBtn(size_t id, WStringView preview, float w)
{
    const Vector2 size = {w, 42_px};
    const Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), size);
    Gui::PlaceItem(size);

    if (!Gui::IsItemVisible(bounds))
        return false;

    Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x222733FF, .Rounding = 3_px});
    Gui::DrawString(g_Medium, preview, bounds.Min + Vector2(12_px, 11_px), 16_px, {.Color = 0xE3E3E3FF});

    DrawMark(Vector2(bounds.Min.X + w - 25_px, bounds.Min.Y + 18_px));

    Gui::Interact(id, bounds);
    if (Gui::IsItemHovered(id))
        Gui::SetMouseIcon(Gui::MouseIcon_Hand);

    return Gui::IsItemClicked(id);
}

static void OpenDropdown(size_t id)
{
    PopupState& state = Hax::Gui::GetState<PopupState>(id);
    state.Opened = state.IsFirstFrame = true;
}

static void CloseDropdown(size_t id)
{
    PopupState& state = Hax::Gui::GetState<PopupState>(id);
    state.Opened = false;
}

static bool BeginDropdown(size_t id, float w, size_t nItems)
{
    auto& state = Gui::GetState<PopupState>(id);
    if (!state.Opened)
        return false;

    const Vector2 padding = {10_px, 10_px};
    const Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), Vector2(w, nItems * GetDropdownItemH() + padding.Y * 2.f));
    auto res = Gui::Interact(id, bounds);
    if (!state.IsFirstFrame && Hax::Gui::IsLmbJustPressed() && !bounds.Contains(Hax::Gui::GetMousePos()))
    {
        state.Opened = false;
        return false;
    }

    state.IsFirstFrame = false;

    Gui::SwitchLayer(L"Popups");
    Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x282F3FFF, .Rounding = 3_px});

    Gui::SetCursorPos(bounds.Min + padding);
    Gui::BeginContainer(id, {.W = bounds.GetSize().X - padding.X * 2.f, .H = bounds.GetSize().Y - padding.Y * 2.f});
    Gui::BeginVertical();

    return true;
}

static void EndDropdown()
{
    Gui::EndVertical();
    Gui::EndContainer();
    Gui::RestoreLayer();
}

static bool UnlockBtn(size_t id, Vector2 pos, bool unlocked)
{
    const Vector2 size = {28_px, 28_px};
    const Rect bounds = Rect::FromPosSize(pos, size);
    if (!Gui::IsItemVisible(bounds))
        return false;

    if (unlocked)
    {
        Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x4CC591FF, .Rounding = 5_px});
        const Vector2 pos = bounds.Min + Vector2(7_px, 5_px);

        Gui::DrawString(g_Icons, L"\uf00c", pos, 18_px, {.Color = 0xFFFFFFFF});
    }
    else
    {
        Gui::Interact(id, bounds);
        if (Gui::IsItemHovered(id))
            Gui::SetMouseIcon(Gui::MouseIcon_Hand);

        Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x2F3847FF, .Rounding = 5_px});

        const Vector2 pos = bounds.Min + Vector2(8_px, 6_px);
        Gui::DrawString(g_Icons, L"\uf13e", pos, 15_px, {.Color = 0x687588FF});
    }

    return Gui::IsItemClicked(id);
}

static Vector2 GetSearchBarSize()
{
    return Vector2(220_px, Gui::GetFontMetrics(g_Medium, 16_px).LineHeight + 10_px * 2.f);
}

static void SearchBar()
{
    const Vector2 size = GetSearchBarSize();
    const Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), size);
    Gui::PlaceItem(size);

    if (Gui::IsItemVisible(bounds))
    {
        Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x222733FF, .Rounding = 3_px});

        Rect editBounds = bounds;
        editBounds.Min.X += 10_px;
        editBounds.Max.X -= 10_px;
        Gui::StringEdit(Hash("SearchBar"), g_Medium, g_SearchBuf, _countof(g_SearchBuf), 16_px, editBounds, {.CaretColor = 0x848484FF, .Hint = L"Search", .HintColor = 0x697183FF, .TextColor = 0xFBFEFFFF});
    }
}

static Vector2 GetUnlockAllBtnSize()
{
    return Gui::CalcTextSize(g_Medium, L"Unlock all", 16_px) + Vector2(10_px, 10_px) * 2.f;
}

static float GetTotalAchW()
{
    return GetUnlockAllBtnSize().X + GetSearchBarSize().X + 12_px;
}

static size_t GetNumAchievementsUnlocked()
{
    size_t n = 0;
    for (size_t i = 0; i < g_Achievements.size(); ++i)
        n += g_Achievements[i].Unlocked == true;
    return n;
}

static void DrawTotalAch(Vector2 pos)
{
    const Vector2 size = {GetTotalAchW(), 60_px};
    const Rect bounds = Rect::FromPosSize(pos, size);
    if (!Gui::IsItemVisible(bounds))
        return;

    Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x22273366, .Rounding = 10_px});

    const Vector2 padding = {17_px, 14_px};

    size_t unlocked = GetNumAchievementsUnlocked();
    size_t total = g_Achievements.size();

    pos = bounds.Min + padding;
    WStringBuilder<48> sb;
    sb.AppendF(L"%d OF %d ACHIEVEMENTS EARNED", unlocked, total);
    Gui::DrawString(g_Bold, sb.CStr(), pos, 13_px, {.Color = 0xFFFFFFFF});

    pos = bounds.Min + Vector2(padding.X, 44_px);
    Vector2 br = Vector2(bounds.Max.X - padding.X, pos.Y + 5_px);

    Gui::DrawRect(pos, br, {.FillColor = 0x303745FF});
    if (unlocked > 0)
    {
        br.X = pos.X + (br.X - pos.X) * ((float)unlocked / total);
        Gui::DrawRect(pos, br, {.FillColor = 0x4CC591FF});
    }
}

static bool UnlockAllBtn()
{
    const Vector2 size = GetUnlockAllBtnSize();
    const Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), size);
    Gui::PlaceItem(size);
    
    if (!Gui::IsItemVisible(bounds))
        return false;

    constexpr size_t id = Hash("UnlockAllBtn");
    Gui::Interact(id, bounds);
    if (Gui::IsItemHovered(id))
        Gui::SetMouseIcon(Gui::MouseIcon_Hand);

    Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x222733FF, .Rounding = 3_px});
    Gui::DrawString(g_Medium, L"Unlock all", bounds.Min + Vector2(10_px, 10_px), 16_px, {.Color = 0xE3E3E3FF});

    return Gui::IsItemClicked(id);
}

static void DrawAch(size_t i)
{
    const float iconSize = 48_px;
    const float padding = 10_px;
    Vector2 size = {Gui::GetContentRegionAvail().X, iconSize + padding * 2.f};
    Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), size);
    Gui::PlaceItem(size);
    if (!Gui::IsItemVisible(bounds))
        return;

    UpdateIconTex(i);

    auto& ach = g_Achievements[i];
    Gui::TextureHandle& handle = ach.Icon.GpuTexture;
    std::wstring& name = ach.Name;
    std::wstring& desc = ach.Desc;
    float global = ach.Global;

    Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x222733FF});

    Vector2 pos = bounds.Min + Vector2(padding, padding);
    Gui::DrawImage(handle, pos, pos + Vector2(iconSize, iconSize));

    pos = bounds.Min + Vector2(68_px, 15_px);
    Gui::DrawString(g_SemiBold, WStringView(name.c_str(), name.length()), pos, 16_px, {.Color = 0xFBFEFFFF});

    pos = bounds.Min + Vector2(67_px, 37_px);
    Gui::DrawString(g_Regular, WStringView(desc.c_str(), desc.length()), pos, 13_px, {.Color = 0x697281FF});

    pos = Vector2(bounds.Max.X - 42_px, bounds.Min.Y + 20_px);
    if (UnlockBtn(HAX_LINE * 1000 * (i + 1), pos, ach.Unlocked))
    {
        printf("%p\n", &g_Platform);
        if (g_Platform == 1) SteamUnlockAch(i); else EosUnlockAch(i);
    }
}

static void DrawGlobalAch(size_t i)
{
    const float iconSize = 48_px;
    const float padding = 10_px;
    const float lineH = 5_px;
    Vector2 size = {Gui::GetContentRegionAvail().X, iconSize + padding * 2.f + lineH};
    Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), size);
    Gui::PlaceItem(size);
    if (!Gui::IsItemVisible(bounds))
        return;

    UpdateIconTex(i);

    auto& ach = g_Achievements[i];
    Gui::TextureHandle& handle = ach.Icon.GpuTexture;
    std::wstring& name = ach.Name;
    std::wstring& desc = ach.Desc;
    float global = ach.Global;

    Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x222733FF});

    Vector2 pos = bounds.Min + Vector2(padding, padding);
    Gui::DrawImage(handle, pos, pos + Vector2(iconSize, iconSize));

    pos = bounds.Min + Vector2(68_px, 15_px);
    Gui::DrawString(g_SemiBold, WStringView(name.c_str(), name.length()), pos, 16_px, {.Color = 0xFBFEFFFF});

    pos = bounds.Min + Vector2(67_px, 37_px);
    Gui::DrawString(g_Regular, WStringView(desc.c_str(), desc.length()), pos, 13_px, {.Color = 0x697281FF});

    WStringBuilder<8> sb; 
    sb.AppendF(L"%.1f%%", global);
    Vector2 textSize = Gui::CalcTextSize(g_SemiBold, sb.View(), 14_px);
    pos = {bounds.Max.X - padding - textSize.X, bounds.Min.Y + 27_px};
    Gui::DrawString(g_Bold, sb.View(), pos, 14_px, {.Color = 0xE3E3E3FF});

    pos = {bounds.Min.X, bounds.Max.Y - lineH};
    Vector2 br = bounds.Max;
    Gui::DrawRect(pos, br, {.FillColor = 0x303745FF});

    if (global > 0.f)
    {
        br.X = pos.X + size.X * (global / 100.f);
        Gui::DrawRect(pos, br, {.FillColor = 0x4CC591FF});
    }

    if (!ach.Unlocked)
        Gui::DrawRect(bounds.Min, bounds.Max, {.FillColor = 0x1C212BC2});
}

static void DrawHeader()
{
    const Vector2 size = {Gui::GetContentRegionAvail().X, 106_px};
    const Rect bounds = Rect::FromPosSize(Gui::GetCursorPos(), size);

    Gui::PlaceItem(size);
    if (!Gui::IsItemVisible(bounds))
        return;

    Vector2 pos = bounds.Min + Vector2(20_px, 34_px);
    Gui::DrawImage(g_GameIcon, pos, pos + Vector2(42_px, 42_px));

    float fontH = 22_px;
    Hax::Gui::FontMetrics metrics = Hax::Gui::GetFontMetrics(g_Bold, fontH);
    pos.X += 52_px;
    pos.Y -= metrics.LineHeight - metrics.Ascent;
    Gui::DrawString(g_Bold, g_GameName.c_str(), pos, fontH, {.Color = 0xFFFFFFFF});

    pos.Y += metrics.LineHeight;
    Gui::DrawString(g_Medium, g_Platform == 1 ? L"Steam" : (g_Platform == 2 ? L"Epic Games" : L"Platform_TBD"), pos, 16_px, {.Color = 0x6E6E6EFF});

    pos = Vector2(bounds.Max.X - GetTotalAchW() - 18_px, bounds.Min.Y + 23_px);
    DrawTotalAch(pos);
}