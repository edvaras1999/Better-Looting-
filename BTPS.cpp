#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <string>

#include <SKSE.h>
#include <SKSE/DebugLog.h>

#include "BTPS.h"

namespace
{
	// Mesma interface da API V0 do BTPS (BTPS_API_decl.h): a ordem das funcoes virtuais tem de ser esta.
	class API_V0
	{
	public:
		virtual bool GetSelectionEnabled() noexcept = 0;
		virtual bool GetWidget3DEnabled() noexcept = 0;
		virtual void HideSelectionWidget(std::string source) noexcept = 0;
		virtual void ShowSelectionWidget(std::string source) noexcept = 0;
	};

	typedef void *(*RequestPluginAPIFn)(int a_version);

	API_V0		*g_api = nullptr;
	bool		g_present = false;
	bool		g_failed = false;
	bool		g_hidden = false;

	void *RequestApi(RequestPluginAPIFn a_fn)
	{
		__try
		{
			return a_fn(0);		// Version::V0
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return nullptr;
		}
	}

	void CallHideShow(bool a_hide)
	{
		std::string source("BetterLooting");
		if (a_hide)
			g_api->HideSelectionWidget(source);
		else
			g_api->ShowSelectionWidget(source);
	}

	bool SafeCallHideShow(bool a_hide)
	{
		__try
		{
			CallHideShow(a_hide);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return false;
		}
	}

	//-----------------------------------------------------------------
	// configuracao do BTPS (MCM Helper): Data\MCM\Settings\ (do jogador) por cima de Data\MCM\Config\...\settings.ini
	//-----------------------------------------------------------------
	const char *kUserIni = "Data\\MCM\\Settings\\BetterThirdPersonSelection.ini";
	const char *kDefaultIni = "Data\\MCM\\Config\\BetterThirdPersonSelection\\settings.ini";

	int ReadSetting(const char *a_key, int a_default)
	{
		const int missing = -99999;
		int value = (int)GetPrivateProfileIntA("General", a_key, missing, kUserIni);
		if (value == missing)
			value = (int)GetPrivateProfileIntA("General", a_key, missing, kDefaultIni);
		return (value == missing) ? a_default : value;
	}

	bool g_cycleEnabled = true;
	int g_cycleModifier = 42;		// Left Shift
	int g_cycleUp = 264;
	int g_cycleDown = 265;
	DWORD g_readAt = 0;

	void RefreshSettings()
	{
		const DWORD now = GetTickCount();
		if (g_readAt != 0 && now - g_readAt < 2000)
			return;

		g_readAt = now;
		g_cycleEnabled = ReadSetting("bEnableObjectCycle", 1) != 0;
		g_cycleModifier = ReadSetting("iObjectCycleModifierKey", 42);
		g_cycleUp = ReadSetting("iCycleUpKey", 264);
		g_cycleDown = ReadSetting("iCycleDownKey", 265);
	}

	bool IsWheelKey(int a_key)
	{
		return a_key == 264 || a_key == 265;
	}
}


void BTPS::Init()
{
	HMODULE module = GetModuleHandleA("BetterThirdPersonSelection.dll");
	g_present = (module != nullptr);

	if (!g_present)
		return;

	_MESSAGE("BTPS: Better Third Person Selection encontrado");

	RequestPluginAPIFn request = (RequestPluginAPIFn)GetProcAddress(module, "RequestPluginAPI");
	if (!request)
	{
		_MESSAGE("BTPS: esta versao nao tem a API (RequestPluginAPI); so a protecao da roda do rato fica ativa");
		return;
	}

	g_api = (API_V0 *)RequestApi(request);
	_MESSAGE(g_api ? "BTPS: API V0 obtida; o widget de selecao esconde-se enquanto a janela de loot responde"
		: "BTPS: nao consegui obter a API V0");
}


bool BTPS::IsPresent()
{
	return g_present;
}


void BTPS::SetWidgetHidden(bool a_hidden)
{
	if (!g_api || g_failed || a_hidden == g_hidden)
		return;

	if (!SafeCallHideShow(a_hidden))
	{
		_MESSAGE("BTPS: a chamada a API falhou; a integracao do widget fica desligada");
		g_failed = true;
		return;
	}

	g_hidden = a_hidden;
}


bool BTPS::OwnsWheel()
{
	if (!g_present)
		return false;

	RefreshSettings();

	if (!g_cycleEnabled || !(IsWheelKey(g_cycleUp) || IsWheelKey(g_cycleDown)))
		return false;

	// sem modificador, a roda e sempre do BTPS; com modificador, so enquanto ele esta premido
	if (g_cycleModifier <= 0 || g_cycleModifier > 255)
		return true;

	const UINT vk = MapVirtualKeyA((UINT)g_cycleModifier, MAPVK_VSC_TO_VK_EX);
	return vk != 0 && (GetAsyncKeyState((int)vk) & 0x8000) != 0;
}
