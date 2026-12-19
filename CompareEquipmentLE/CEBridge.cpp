#include "CEBridge.h"
#include <SKSE/DebugLog.h>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <cstring>

namespace
{
	typedef int(__cdecl *FnBLGetSelectedItem)(
		UInt32 *, SInt32 *, SInt32 *, double *, SInt32 *, SInt32 *, SInt32 *, char *, SInt32);
	typedef void(__cdecl *FnBLSetCompareActive)(int);

	FnBLGetSelectedItem  s_fnGetItem = nullptr;
	FnBLSetCompareActive s_fnSetActive = nullptr;
	bool                 s_connected = false;
	bool                 s_lastActive = false;
}

namespace CEBridge
{
	bool Init()
	{
		if (s_connected)
			return true;

		const char *candidates[2] = { "BetterLootingKhaos.dll", "BetterLooting.dll" };
		HMODULE mod = nullptr;
		for (int i = 0; i < 2 && !mod; ++i)
			mod = GetModuleHandleA(candidates[i]);

		if (!mod)
			return false;

		s_fnGetItem   = (FnBLGetSelectedItem)GetProcAddress(mod, "BL_GetSelectedItem");
		s_fnSetActive = (FnBLSetCompareActive)GetProcAddress(mod, "BL_SetCompareActive");

		s_connected = (s_fnGetItem != nullptr && s_fnSetActive != nullptr);
		if (s_connected)
			_MESSAGE("CompareEquipmentLE: ligado ao Better Looting (coordenacao DetailsCard ativa)");
		return s_connected;
	}

	bool IsConnected()
	{
		if (!s_connected)
			Init();
		return s_connected;
	}

	bool GetSelectedLootItem(SelectedItem &out)
	{
		std::memset(&out, 0, sizeof(out));
		if (!IsConnected() || !s_fnGetItem)
			return false;

		SInt32 stolen = 0, ench = 0, quest = 0;
		const int ok = s_fnGetItem(
			&out.formID, &out.count, &out.value, &out.weight,
			&stolen, &ench, &quest, out.name, (SInt32)sizeof(out.name));
		if (!ok || out.formID == 0)
			return false;

		out.isStolen    = (stolen != 0);
		out.isEnchanted = (ench != 0);
		out.isQuest     = (quest != 0);
		return true;
	}

	void SetCompareActive(bool active)
	{
		if (s_lastActive == active)
			return;
		s_lastActive = active;
		if (IsConnected() && s_fnSetActive)
			s_fnSetActive(active ? 1 : 0);
	}
}
