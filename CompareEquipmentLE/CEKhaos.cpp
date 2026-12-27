#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>
#include <string.h>
#include <cstdint>

#include <SKSE/DebugLog.h>

#include "CEKhaos.h"
#include "CECore.h"
#include "CEBridge.h"
#include "KhaosAPI.h"
#include "KhaosIntegrator.h"
#include "KhaosThemeAPI.h"

#include "imgui.h"
#include "backends/imgui_impl_dx9.h"
#include "backends/imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace
{
	CRITICAL_SECTION s_lock;
	bool             s_lockReady = false;
	volatile LONG    s_hosted = 0;
	volatile LONG    s_open = 0;
	bool             s_failed = false;
	int              s_failures = 0;

	ImGuiContext    *s_context = nullptr;
	HWND             s_hwnd = nullptr;
	IDirect3DDevice9 *s_device = nullptr;
	uint32_t         s_themeGen = 0xFFFFFFFF;

	HWND             s_rfHwnd = nullptr;
	IDirect3DDevice9 *s_rfDev = nullptr;
	int              s_rfW = 0, s_rfH = 0;

	void            *s_wpHwnd = nullptr;
	unsigned int     s_wpMsg = 0;
	std::uintptr_t   s_wpW = 0;
	std::intptr_t    s_wpL = 0;
	bool             s_wpRes = false;

	static void ShutdownBackends()
	{
		if (ImGui::GetIO().BackendRendererUserData)
			ImGui_ImplDX9_Shutdown();
		if (ImGui::GetIO().BackendPlatformUserData)
			ImGui_ImplWin32_Shutdown();
		s_hwnd = nullptr;
		s_device = nullptr;
	}

	static void ApplyThemeIfChanged()
	{
		KHAOS_UI_ThemeSnapshot snap = {};
		snap.apiVersion = KHAOS_UI_THEME_API_VERSION;
		snap.structSize = sizeof(snap);
		HMODULE khaos = GetModuleHandleA("KHAOS.dll");
		if (!khaos)
			return;
		KHAOS_UI_GetThemeSnapshotFn fn = (KHAOS_UI_GetThemeSnapshotFn)GetProcAddress(khaos, "KHAOS_UI_GetThemeSnapshot");
		if (!fn || !fn(&snap))
			return;
		if (snap.generation == s_themeGen)
			return;
		s_themeGen = snap.generation;
		ImGui::StyleColorsDark();
	}

	static void DrawMenu()
	{
		ImGui::SetNextWindowSize(ImVec2(620.0f, 440.0f), ImGuiCond_FirstUseEver);
		bool open = true;
		if (!ImGui::Begin("Compare Equipment LE", &open))
		{
			ImGui::End();
			if (!open) InterlockedExchange(&s_open, 0);
			return;
		}
		if (!open)
			InterlockedExchange(&s_open, 0);

		ImGui::TextDisabled(CEBridge::IsConnected()
			? "Better Looting link: CONNECTED"
			: "Better Looting link: standalone mode");

		if (ImGui::BeginTabBar("CE_Tabs"))
		{
			if (ImGui::BeginTabItem("General"))
			{
				bool ch = false;
				ch |= ImGui::Checkbox("Enable Compare Equipment LE", &CECore::g_cfg.bEnabled);
				ch |= ImGui::Checkbox("Use item icons", &CECore::g_cfg.bUseIcons);
				ch |= ImGui::Checkbox("Dynamic update (follow selection)", &CECore::g_cfg.bDynamicUpdate);
				const char *layouts[] = { "Centered", "Upward", "Downward" };
				ch |= ImGui::Combo("Card layout", &CECore::g_cfg.iLayout, layouts, 3);
				ch |= ImGui::SliderInt("Scale (%)", &CECore::g_cfg.iScale, 50, 200, "%d%%", ImGuiSliderFlags_NoInput);
				ch |= ImGui::SliderInt("Background opacity (%)", &CECore::g_cfg.iBgAlpha, 0, 100, "%d%%", ImGuiSliderFlags_NoInput);
				const char *presets[] = { "Modern (Badges + Big Numbers)", "Minimal (Arrows + Colors)" };
				ch |= ImGui::Combo("Visual preset", &CECore::g_cfg.iVisualPreset, presets, 2);
				ch |= ImGui::SliderInt("Max comparison rows", &CECore::g_cfg.iMaxRows, 1, 4, "%d", ImGuiSliderFlags_NoInput);
				if (ch) CECore::SaveConfig();
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("In Menus"))
			{
				bool ch = false;
				ch |= ImGui::Checkbox("Enable in Inventory / Container / Barter / Gift", &CECore::g_cfg.bInMenuEnabled);
				ch |= ImGui::SliderInt("Offset X##in", &CECore::g_cfg.iInMenuOffsetX, 0, 1280, "%d", ImGuiSliderFlags_NoInput);
				ch |= ImGui::SliderInt("Offset Y##in", &CECore::g_cfg.iInMenuOffsetY, 0, 720, "%d", ImGuiSliderFlags_NoInput);
				if (ch) CECore::SaveConfig();
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("World"))
			{
				bool ch = false;
				ch |= ImGui::Checkbox("Enable outside menus (crosshair)", &CECore::g_cfg.bOutOfMenuEnabled);
				ch |= ImGui::Checkbox("Toggle mode (off = hold key)", &CECore::g_cfg.bToggleMode);
				ch |= ImGui::SliderInt("Offset X##world", &CECore::g_cfg.iOutMenuOffsetX, 0, 1280, "%d", ImGuiSliderFlags_NoInput);
				ch |= ImGui::SliderInt("Offset Y##world", &CECore::g_cfg.iOutMenuOffsetY, 0, 720, "%d", ImGuiSliderFlags_NoInput);
				if (ch) CECore::SaveConfig();
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("Better Looting"))
			{
				bool ch = false;
				ch |= ImGui::Checkbox("Read selected item from QuickLoot", &CECore::g_cfg.bUseBetterLooting);
				ch |= ImGui::SliderInt("Offset X##bl", &CECore::g_cfg.iBLOffsetX, 0, 1280, "%d", ImGuiSliderFlags_NoInput);
				ch |= ImGui::SliderInt("Offset Y##bl", &CECore::g_cfg.iBLOffsetY, 0, 720, "%d", ImGuiSliderFlags_NoInput);
				if (ch) CECore::SaveConfig();
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("Controls"))
			{
				bool ch = false;
				ch |= ImGui::SliderInt("Hotkey VK code (86 = V)", &CECore::g_cfg.iCompareKeyVK, 8, 222, "%d", ImGuiSliderFlags_NoInput);
				ch |= ImGui::SliderInt("Gamepad XInput mask (4 = D-Pad Left)", &CECore::g_cfg.iPadMask, 0, 0x8000, "%d", ImGuiSliderFlags_NoInput);
				ch |= ImGui::SliderInt("Reload INI hold (ms)", &CECore::g_cfg.iReloadHoldMs, 0, 5000, "%d", ImGuiSliderFlags_NoInput);
				if (ch) CECore::SaveConfig();
				if (ImGui::Button("Reload INI now"))
					CECore::LoadConfig();
				ImGui::EndTabItem();
			}
			ImGui::EndTabBar();
		}

		ImGui::End();
	}

	static void RenderBody()
	{
		if (!s_context)
		{
			s_context = ImGui::CreateContext();
			ImGui::SetCurrentContext(s_context);
			ImGuiIO &io = ImGui::GetIO();
			io.IniFilename = nullptr;
			if (!io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f))
				io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\arial.ttf", 18.0f);
			ImGui::StyleColorsDark();
		}
		ImGui::SetCurrentContext(s_context);

		if (s_hwnd != s_rfHwnd || s_device != s_rfDev)
		{
			ShutdownBackends();
			s_hwnd = s_rfHwnd;
			s_device = s_rfDev;
			ImGui_ImplWin32_Init(s_hwnd);
			ImGui_ImplDX9_Init(s_device);
		}

		ApplyThemeIfChanged();
		ImGuiIO &io = ImGui::GetIO();
		io.DisplaySize = ImVec2((float)s_rfW, (float)s_rfH);

		ImGui_ImplDX9_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();
		DrawMenu();
		ImGui::Render();
		ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
	}

	static void WndProcBody()
	{
		ImGui::SetCurrentContext(s_context);
		ImGui_ImplWin32_WndProcHandler((HWND)s_wpHwnd, s_wpMsg, (WPARAM)s_wpW, (LPARAM)s_wpL);
		ImGuiIO &io = ImGui::GetIO();
		if (s_wpMsg >= WM_MOUSEFIRST && s_wpMsg <= WM_MOUSELAST)
			s_wpRes = io.WantCaptureMouse;
		else if (s_wpMsg >= WM_KEYFIRST && s_wpMsg <= WM_KEYLAST)
			s_wpRes = io.WantCaptureKeyboard;
		else
			s_wpRes = false;
	}

	static bool RunGuarded(void(*fn)())
	{
		__try
		{
			fn();
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			if (++s_failures >= 3)
				s_failed = true;
			return false;
		}
	}
}

void CEKhaos::Init()
{
	if (!s_lockReady)
	{
		InitializeCriticalSection(&s_lock);
		s_lockReady = true;
	}
	_MESSAGE("CompareEquipmentLE: pagina KHA-OS preparada");
}

void CEKhaos::Shutdown()
{
	if (!s_context) return;
	__try
	{
		ImGui::SetCurrentContext(s_context);
		ShutdownBackends();
		ImGui::DestroyContext(s_context);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {}
	s_context = nullptr;
	s_themeGen = 0xFFFFFFFF;
}

KHAOS_ABI bool KHAOS_Query(KHAOS_PluginInfo *info)
{
	if (!info || info->structSize < sizeof(KHAOS_PluginInfo) || info->apiVersion < KHAOS_API_VERSION_MIN)
		return false;
	info->apiVersion = KHAOS_API_VERSION;
	info->structSize = sizeof(KHAOS_PluginInfo);
	info->flags = 0;
	info->pluginId = "compare.equipment.le";
	info->displayName = "Compare Equipment LE";
	info->category = "Interface";
	info->dllName = "CompareEquipmentLE.dll";
	info->originalHotkey = "V / D-Pad Left";
	info->description = "Compare weapons and armor side-by-side in menus, world crosshair, and Better Looting.";
	return true;
}

KHAOS_ABI void KHAOS_SetHosted(bool hosted)
{
	InterlockedExchange(&s_hosted, hosted ? 1 : 0);
	if (!hosted)
	{
		InterlockedExchange(&s_open, 0);
		if (s_lockReady) EnterCriticalSection(&s_lock);
		CEKhaos::Shutdown();
		if (s_lockReady) LeaveCriticalSection(&s_lock);
	}
}

KHAOS_ABI void KHAOS_ToggleMenu()
{
	if (!s_hosted) return;
	InterlockedExchange(&s_open, s_open ? 0 : 1);
}

KHAOS_ABI bool KHAOS_IsMenuOpen()
{
	return s_open != 0;
}

KHAOS_ABI void KHAOS_RenderFrame(void *hwnd, void *device, int width, int height)
{
	if (!s_hosted || !s_open || !s_lockReady || s_failed) return;
	EnterCriticalSection(&s_lock);
	s_rfHwnd = (HWND)hwnd;
	s_rfDev = (IDirect3DDevice9 *)device;
	s_rfW = width;
	s_rfH = height;
	RunGuarded(RenderBody);
	LeaveCriticalSection(&s_lock);
}

KHAOS_ABI bool KHAOS_ProcessWndProc(void *hwnd, unsigned int message, std::uintptr_t wParam, std::intptr_t lParam)
{
	if (!s_hosted || !s_open || !s_lockReady || !s_context || s_failed) return false;
	EnterCriticalSection(&s_lock);
	s_wpHwnd = hwnd;
	s_wpMsg = message;
	s_wpW = wParam;
	s_wpL = lParam;
	bool res = false;
	if (RunGuarded(WndProcBody))
		res = s_wpRes;
	LeaveCriticalSection(&s_lock);
	return res;
}


// =====================================================================
// KHA-OS Nordic 6.1 Settings Registration (Deno46 & Mhacks79 SDK)
// =====================================================================
namespace CENordic
{
	using namespace KhaosUI;

	enum Id : unsigned
	{
		Enabled = 1, UseIcons, DynamicUpdate, VisualPreset, Layout, Scale, BgAlpha, MaxRows,
		InMenuEnabled, InMenuOffsetX, InMenuOffsetY,
		OutOfMenuEnabled, ToggleMode, OutMenuOffsetX, OutMenuOffsetY,
		UseBetterLooting, BLOffsetX, BLOffsetY,
		CompareKeyVK, ReloadHoldMs,
		ActReload, ActReset
	};

	const char *const kLayouts[] = { "Centered", "Upward", "Downward" };
	const char *const kPresets[] = { "Modern (Big Numbers)", "Minimal (Compact)" };

	float __cdecl Read(unsigned id)
	{
		switch (id)
		{
		case Enabled:          return CECore::g_cfg.bEnabled ? 1.0f : 0.0f;
		case UseIcons:         return CECore::g_cfg.bUseIcons ? 1.0f : 0.0f;
		case DynamicUpdate:    return CECore::g_cfg.bDynamicUpdate ? 1.0f : 0.0f;
		case VisualPreset:     return (float)CECore::g_cfg.iVisualPreset;
		case Layout:           return (float)CECore::g_cfg.iLayout;
		case Scale:            return (float)CECore::g_cfg.iScale;
		case BgAlpha:          return (float)CECore::g_cfg.iBgAlpha;
		case MaxRows:          return (float)CECore::g_cfg.iMaxRows;
		case InMenuEnabled:    return CECore::g_cfg.bInMenuEnabled ? 1.0f : 0.0f;
		case InMenuOffsetX:    return (float)CECore::g_cfg.iInMenuOffsetX;
		case InMenuOffsetY:    return (float)CECore::g_cfg.iInMenuOffsetY;
		case OutOfMenuEnabled: return CECore::g_cfg.bOutOfMenuEnabled ? 1.0f : 0.0f;
		case ToggleMode:       return CECore::g_cfg.bToggleMode ? 1.0f : 0.0f;
		case OutMenuOffsetX:   return (float)CECore::g_cfg.iOutMenuOffsetX;
		case OutMenuOffsetY:   return (float)CECore::g_cfg.iOutMenuOffsetY;
		case UseBetterLooting: return CECore::g_cfg.bUseBetterLooting ? 1.0f : 0.0f;
		case BLOffsetX:        return (float)CECore::g_cfg.iBLOffsetX;
		case BLOffsetY:        return (float)CECore::g_cfg.iBLOffsetY;
		case CompareKeyVK:     return (float)CECore::g_cfg.iCompareKeyVK;
		case ReloadHoldMs:     return (float)CECore::g_cfg.iReloadHoldMs;
		default:               return 0.0f;
		}
	}

	void __cdecl Write(unsigned id, float value)
	{
		const bool b = (value >= 0.5f);
		const int  iv = (int)(value + (value >= 0.0f ? 0.5f : -0.5f));
		switch (id)
		{
		case Enabled:          CECore::g_cfg.bEnabled = b; break;
		case UseIcons:         CECore::g_cfg.bUseIcons = b; break;
		case DynamicUpdate:    CECore::g_cfg.bDynamicUpdate = b; break;
		case VisualPreset:     CECore::g_cfg.iVisualPreset = (iv < 0 ? 0 : (iv > 1 ? 1 : iv)); break;
		case Layout:           CECore::g_cfg.iLayout = (iv < 0 ? 0 : (iv > 2 ? 2 : iv)); break;
		case Scale:            CECore::g_cfg.iScale = (iv < 50 ? 50 : (iv > 200 ? 200 : iv)); break;
		case BgAlpha:          CECore::g_cfg.iBgAlpha = (iv < 0 ? 0 : (iv > 100 ? 100 : iv)); break;
		case MaxRows:          CECore::g_cfg.iMaxRows = (iv < 1 ? 1 : (iv > 4 ? 4 : iv)); break;
		case InMenuEnabled:    CECore::g_cfg.bInMenuEnabled = b; break;
		case InMenuOffsetX:    CECore::g_cfg.iInMenuOffsetX = iv; break;
		case InMenuOffsetY:    CECore::g_cfg.iInMenuOffsetY = iv; break;
		case OutOfMenuEnabled: CECore::g_cfg.bOutOfMenuEnabled = b; break;
		case ToggleMode:       CECore::g_cfg.bToggleMode = b; break;
		case OutMenuOffsetX:   CECore::g_cfg.iOutMenuOffsetX = iv; break;
		case OutMenuOffsetY:   CECore::g_cfg.iOutMenuOffsetY = iv; break;
		case UseBetterLooting: CECore::g_cfg.bUseBetterLooting = b; break;
		case BLOffsetX:        CECore::g_cfg.iBLOffsetX = iv; break;
		case BLOffsetY:        CECore::g_cfg.iBLOffsetY = iv; break;
		case CompareKeyVK:     CECore::g_cfg.iCompareKeyVK = iv; break;
		case ReloadHoldMs:     CECore::g_cfg.iReloadHoldMs = iv; break;
		case ActReload:        CECore::LoadConfig(); return;
		case ActReset:         CECore::g_cfg = CECore::Config(); CECore::SaveConfig(); return;
		default: return;
		}
		CECore::SaveConfig();
	}

	const Setting kGenCore[] = {
		{ Enabled,       "Enable Compare Equipment LE",  Check },
		{ UseIcons,      "Use item icons",               Check },
		{ DynamicUpdate, "Dynamic update on selection",  Check },
		{ VisualPreset,  "Visual preset",                Choice, 0, 0, kPresets, Count(kPresets) },
		{ Layout,        "Card layout",                  Choice, 0, 0, kLayouts, Count(kLayouts) },
		{ Scale,         "Scale (%)",                    Slider, 50, 200 },
		{ BgAlpha,       "Background opacity (%)",       Slider, 0, 100 },
		{ MaxRows,       "Max effect rows",              Slider, 1, 4 },
	};
	const Setting kMenuSet[] = {
		{ InMenuEnabled, "Enable in item menus",         Check },
		{ InMenuOffsetX, "Offset X",                     Slider, 0, 1280 },
		{ InMenuOffsetY, "Offset Y",                     Slider, 0, 720 },
	};
	const Setting kWorldSet[] = {
		{ OutOfMenuEnabled, "Enable on world crosshair", Check },
		{ ToggleMode,       "Toggle mode (off = hold)",  Check },
		{ OutMenuOffsetX,   "Offset X",                  Slider, 0, 1280 },
		{ OutMenuOffsetY,   "Offset Y",                  Slider, 0, 720 },
	};
	const Setting kBLSet[] = {
		{ UseBetterLooting, "Read QuickLoot selection",  Check },
		{ BLOffsetX,        "Offset X",                  Slider, 0, 1280 },
		{ BLOffsetY,        "Offset Y",                  Slider, 0, 720 },
	};
	const Setting kCtrlSet[] = {
		{ CompareKeyVK, "Hotkey VK code (86 = V)",       Slider, 8, 222 },
		{ ReloadHoldMs, "Reload INI hold (ms)",          Slider, 0, 5000 },
	};
	const Setting kActSet[] = {
		{ ActReload, "Reload INI now",                   Action },
		{ ActReset,  "Restore defaults",                 Action },
	};

	const Group kGeneralGroups[] = { { "CORE", kGenCore, Count(kGenCore), 0 } };
	const Group kMenuGroups[]    = { { "INVENTORY / CONTAINER", kMenuSet, Count(kMenuSet), 0 } };
	const Group kWorldGroups[]   = {
		{ "WORLD CROSSHAIR", kWorldSet, Count(kWorldSet), 0 },
		{ "BETTER LOOTING",  kBLSet,    Count(kBLSet),    1 },
	};
	const Group kCtrlGroups[]    = {
		{ "CONTROLS", kCtrlSet, Count(kCtrlSet), 0 },
		{ "PROFILE",  kActSet,  Count(kActSet),  1 },
	};

	const Tab kTabs[] = {
		{ "General",      kGeneralGroups, Count(kGeneralGroups) },
		{ "In Menus",     kMenuGroups,    Count(kMenuGroups) },
		{ "World & Loot", kWorldGroups,   Count(kWorldGroups) },
		{ "Controls",     kCtrlGroups,    Count(kCtrlGroups) },
	};

	const Page kPage = {
		1, sizeof(Page),
		"SIDE-BY-SIDE EQUIPMENT COMPARISON   /   KHA-OS NORDIC",
		"VERSION 2.0",
		kTabs, Count(kTabs),
		Read, Write
	};
}
KHAOS_REGISTER_SETTINGS(CENordic::kPage)
