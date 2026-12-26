#include <SKSE.h>
#include <SKSE/DebugLog.h>
#include <Windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "Settings.h"

bool	Settings::bDisableInCombat = false;
bool	Settings::bDisableTheft = false;
bool	Settings::bDisablePickpocketing = false;
bool	Settings::bDisableIfEmpty = false;
bool	Settings::bCloseIfEmpty = false;
bool	Settings::bUseConsole = false;
bool	Settings::bForceAnsi = false;
bool	Settings::bSortByCategory = true;
bool	Settings::bSortDescending = false;
bool	Settings::bSortWeightlessFirst = false;
int		Settings::iSortBy = 0;
bool	Settings::bShowValue = true;
bool	Settings::bShowWeight = true;
bool	Settings::bShowValuePerWeight = false;
bool	Settings::bShowItemIcons = true;

int		Settings::iScale = 100;
int		Settings::iItemLimit = 0;
int		Settings::iMaxLines = 7;
int		Settings::iMinLines = 0;
int		Settings::iAnchorX = 0;
int		Settings::iAnchorY = 0;
int		Settings::iOffsetX = 100;
int		Settings::iOffsetY = -200;
int		Settings::iAlphaNormal = 100;
int		Settings::iAlphaEmpty = 30;

int		Settings::iKeyTake = 18;			// E
int		Settings::iModTake = 0;
int		Settings::iKeyTakeOne = 18;			// Alt+E
int		Settings::iModTakeOne = 3;
int		Settings::iKeyUse = 18;				// Shift+E
int		Settings::iModUse = 1;
int		Settings::iKeyTakeAll = 46;			// C
int		Settings::iModTakeAll = 0;
int		Settings::iKeySearch = 19;			// R
int		Settings::iModSearch = 0;
int		Settings::iSearchHoldMs = 0;		// 0 = um toque
int		Settings::iKeyEquipRight = 256;		// Shift + botao esquerdo do rato
int		Settings::iModEquipRight = 1;
int		Settings::iKeyEquipLeft = 257;		// Shift + botao direito do rato
int		Settings::iModEquipLeft = 1;
int		Settings::iEquipSlotIdRight = 1;
int		Settings::iEquipSlotIdLeft = 2;

bool	Settings::bHLEnabled = true;
bool	Settings::bHLRedStealable = true;
bool	Settings::bHLIgnoreUnnamed = true;
int		Settings::iHLCrosshairMs = 800;
int		Settings::iHLFillPercent = 45;
bool	Settings::bHLDebug = false;
bool	Settings::bHLScanEnabled = true;
int		Settings::iHLScanKey = 18;			// E
int		Settings::iHLScanHoldMs = 500;
int		Settings::iHLScanRadius = 1500;
int		Settings::iHLScanMs = 3000;
int		Settings::iHLScanMax = 64;
bool	Settings::bHLCorpses = true;
bool	Settings::bHLCorpseHideSearched = true;
int		Settings::iHLCorpseMaxDist = 2000;

int		Settings::iPadTake = 0x1000;			// A
int		Settings::iPadModTake = 0;
int		Settings::iPadTakeOne = 0;
int		Settings::iPadModTakeOne = 0;
int		Settings::iPadUse = 0x8000;				// Y
int		Settings::iPadModUse = 0;
int		Settings::iPadTakeAll = 0x4000;			// X
int		Settings::iPadModTakeAll = 0;
int		Settings::iPadSearch = 0x20;			// Back
int		Settings::iPadModSearch = 0;
int		Settings::iPadEquipRight = 0x8000;		// RB + Y
int		Settings::iPadModEquipRight = 0x200;
int		Settings::iPadEquipLeft = 0x8000;		// LB + Y
int		Settings::iPadModEquipLeft = 0x100;
int		Settings::iHLScanPad = 0x1000;			// A (manter)

bool	Settings::bHLCorpseFilter = false;
bool	Settings::bHLCFQuest = true;
bool	Settings::bHLCFKey = true;
bool	Settings::bHLCFEnchanted = true;
bool	Settings::bHLCFBooks = true;
bool	Settings::bHLCFConsumables = false;
int		Settings::iHLCMinValue = 250;
bool	Settings::bHLCorpseAlways = false;

bool	Settings::bAutoLoot = true;
bool	Settings::bALAlways = true;
int		Settings::iALPickupRadius = 300;
int		Settings::iALMaxPerTick = 20;
int		Settings::iALTimedMinutes = 0;
bool	Settings::bHLModule = true;
int		Settings::iALHoldMs = 300;
int		Settings::iALToggleKey = 0;
int		Settings::iALHoldKey = 18;				// E (manter)
int		Settings::iALPadToggle = 0;
int		Settings::iALPadHold = 0x1000;			// A (manter)

int		Settings::iLootMode = 0;
bool	Settings::bKeepOpenNear = true;
int		Settings::iKeepOpenDistance = 250;
bool	Settings::bEngageByScroll = true;
int		Settings::iEngageKey = 18;				// E
int		Settings::iEngageMod = 3;				// Alt
int		Settings::iPadEngageKey = 0x1000;		// A
int		Settings::iPadEngageMod = 0x100;		// LB
int		Settings::iControlsView = 0;
int		Settings::iHLCorpseGlow = 4;
int		Settings::iVisual = 0;			// Redesigned
char	Settings::sCustomSwf[128] = "";
bool	Settings::bBlockTakeAllOverweight = false;
bool	Settings::bShowPickpocketChance = true;
bool	Settings::bSmartItemColors = true;
int		Settings::iALMassHoldMs = 1000;
int		Settings::iKhaosFontScale = 135;
int		Settings::iHLStyle = 0;
int		Settings::iAlphaPassive = 50;
bool	Settings::bDetailsEnabled = false;
bool	Settings::bDetailsWorld = true;
int		Settings::iDetailsSide = 0;
int		Settings::iDetailsScale = 100;
int		Settings::iDetailsBgOpacity = 70;
bool	Settings::bDetailsIcons = true;
bool	Settings::bDetailsCompare = true;
int		Settings::iDetailsMaxRows = 4;
bool	Settings::bDetailsPluginSource = false;
int		Settings::iLanguage = 0;		// English

namespace
{
	struct Entry
	{
		const char	*name;
		void		*ptr;
		bool		isBool;
		int			def;
		int			minVal;
		int			maxVal;
	};

	const Entry kTable[] =
	{
		{ "bDisableInCombat",		&Settings::bDisableInCombat,		true,	0, 0, 1 },
		{ "bDisableTheft",			&Settings::bDisableTheft,			true,	0, 0, 1 },
		{ "bDisablePickpocketing",	&Settings::bDisablePickpocketing,	true,	0, 0, 1 },
		{ "bDisableIfEmpty",		&Settings::bDisableIfEmpty,			true,	0, 0, 1 },
		{ "bCloseIfEmpty",			&Settings::bCloseIfEmpty,			true,	0, 0, 1 },
		{ "bUseConsole",			&Settings::bUseConsole,				true,	0, 0, 1 },
		{ "bForceAnsi",				&Settings::bForceAnsi,				true,	0, 0, 1 },
		{ "bSortByCategory",		&Settings::bSortByCategory,			true,	1, 0, 1 },
		{ "bSortDescending",		&Settings::bSortDescending,			true,	0, 0, 1 },
		{ "bSortWeightlessFirst",	&Settings::bSortWeightlessFirst,		true,	0, 0, 1 },
		{ "iSortBy",				&Settings::iSortBy,					false,	0, 0, 3 },
		{ "bShowValue",				&Settings::bShowValue,				true,	1, 0, 1 },
		{ "bShowWeight",			&Settings::bShowWeight,				true,	1, 0, 1 },
		{ "bShowValuePerWeight",	&Settings::bShowValuePerWeight,		true,	0, 0, 1 },
		{ "bShowItemIcons",			&Settings::bShowItemIcons,			true,	1, 0, 1 },

		{ "iScale",					&Settings::iScale,					false,	100,	25,		400 },
		{ "iItemLimit",				&Settings::iItemLimit,				false,	0,		0,		200 },
		{ "iMaxLines",				&Settings::iMaxLines,				false,	7,		1,		25 },
		{ "iMinLines",				&Settings::iMinLines,				false,	0,		0,		25 },
		{ "iAnchorX",				&Settings::iAnchorX,				false,	0,		0,		2 },
		{ "iAnchorY",				&Settings::iAnchorY,				false,	0,		0,		2 },
		{ "iOffsetX",				&Settings::iOffsetX,				false,	100,	-2000,	2000 },
		{ "iOffsetY",				&Settings::iOffsetY,				false,	-200,	-2000,	2000 },
		{ "iAlphaNormal",			&Settings::iAlphaNormal,			false,	100,	10,		100 },
		{ "iAlphaEmpty",			&Settings::iAlphaEmpty,				false,	30,		0,		100 },

		{ "iKeyTake",		&Settings::iKeyTake,		false,	18, 1, 511 },
		{ "iModTake",		&Settings::iModTake,		false,	0, 0, 3 },
		{ "iKeyTakeOne",		&Settings::iKeyTakeOne,		false,	18, 1, 511 },
		{ "iModTakeOne",		&Settings::iModTakeOne,		false,	3, 0, 3 },
		{ "iKeyUse",		&Settings::iKeyUse,		false,	18, 1, 511 },
		{ "iModUse",		&Settings::iModUse,		false,	1, 0, 3 },
		{ "iKeyTakeAll",		&Settings::iKeyTakeAll,		false,	46, 1, 511 },
		{ "iModTakeAll",		&Settings::iModTakeAll,		false,	0, 0, 3 },
		{ "iKeySearch",		&Settings::iKeySearch,		false,	19, 1, 511 },
		{ "iModSearch",		&Settings::iModSearch,		false,	0, 0, 3 },
		{ "iSearchHoldMs",		&Settings::iSearchHoldMs,		false,	0, 0, 2000 },
		{ "iKeyEquipRight",		&Settings::iKeyEquipRight,		false,	256, 1, 511 },
		{ "iModEquipRight",		&Settings::iModEquipRight,		false,	1, 0, 3 },
		{ "iKeyEquipLeft",		&Settings::iKeyEquipLeft,		false,	257, 1, 511 },
		{ "iModEquipLeft",		&Settings::iModEquipLeft,		false,	1, 0, 3 },
		{ "iEquipSlotIdRight",		&Settings::iEquipSlotIdRight,		false,	1, 0, 5 },
		{ "iEquipSlotIdLeft",		&Settings::iEquipSlotIdLeft,		false,	2, 0, 5 },

		{ "bHLEnabled",				&Settings::bHLEnabled,				true,	1, 0, 1 },
		{ "bHLRedStealable",		&Settings::bHLRedStealable,			true,	1, 0, 1 },
		{ "bHLIgnoreUnnamed",		&Settings::bHLIgnoreUnnamed,			true,	1, 0, 1 },
		{ "iHLFillPercent",			&Settings::iHLFillPercent,			false,	45, 0, 100 },
		{ "bHLDebug",				&Settings::bHLDebug,				true,	0, 0, 1 },
		{ "bHLScanEnabled",			&Settings::bHLScanEnabled,			true,	1, 0, 1 },
		{ "iHLScanKey",				&Settings::iHLScanKey,				false,	18, 1, 511 },
		{ "iHLScanHoldMs",			&Settings::iHLScanHoldMs,			false,	500, 0, 2000 },
		{ "iHLScanRadius",			&Settings::iHLScanRadius,			false,	1500, 300, 5000 },
		{ "iHLScanMs",				&Settings::iHLScanMs,				false,	3000, 500, 10000 },
		{ "iHLScanMax",				&Settings::iHLScanMax,				false,	64, 8, 128 },
		{ "bHLCorpses",				&Settings::bHLCorpses,				true,	1, 0, 1 },
		{ "bHLCorpseHideSearched",	&Settings::bHLCorpseHideSearched,	true,	1, 0, 1 },
		{ "iHLCorpseMaxDist",		&Settings::iHLCorpseMaxDist,			false,	2000, 500, 5000 },
		{ "iHLCrosshairMs",			&Settings::iHLCrosshairMs,			false,	800, 100, 10000 },

		{ "iPadTake",		&Settings::iPadTake,		false,	4096, 0, 65535 },
		{ "iPadModTake",		&Settings::iPadModTake,		false,	0, 0, 65535 },
		{ "iPadTakeOne",		&Settings::iPadTakeOne,		false,	0, 0, 65535 },
		{ "iPadModTakeOne",		&Settings::iPadModTakeOne,		false,	0, 0, 65535 },
		{ "iPadUse",		&Settings::iPadUse,		false,	32768, 0, 65535 },
		{ "iPadModUse",		&Settings::iPadModUse,		false,	0, 0, 65535 },
		{ "iPadTakeAll",		&Settings::iPadTakeAll,		false,	16384, 0, 65535 },
		{ "iPadModTakeAll",		&Settings::iPadModTakeAll,		false,	0, 0, 65535 },
		{ "iPadSearch",		&Settings::iPadSearch,		false,	32, 0, 65535 },
		{ "iPadModSearch",		&Settings::iPadModSearch,		false,	0, 0, 65535 },
		{ "iPadEquipRight",		&Settings::iPadEquipRight,		false,	32768, 0, 65535 },
		{ "iPadModEquipRight",		&Settings::iPadModEquipRight,		false,	512, 0, 65535 },
		{ "iPadEquipLeft",		&Settings::iPadEquipLeft,		false,	32768, 0, 65535 },
		{ "iPadModEquipLeft",		&Settings::iPadModEquipLeft,		false,	256, 0, 65535 },
		{ "iHLScanPad",		&Settings::iHLScanPad,		false,	4096, 0, 65535 },
		{ "bHLCorpseFilter",		&Settings::bHLCorpseFilter,		true,	0, 0, 1 },
		{ "bHLCFQuest",		&Settings::bHLCFQuest,		true,	1, 0, 1 },
		{ "bHLCFKey",		&Settings::bHLCFKey,		true,	1, 0, 1 },
		{ "bHLCFEnchanted",		&Settings::bHLCFEnchanted,		true,	1, 0, 1 },
		{ "bHLCFBooks",		&Settings::bHLCFBooks,		true,	1, 0, 1 },
		{ "bHLCFConsumables",		&Settings::bHLCFConsumables,		true,	0, 0, 1 },
		{ "bHLCorpseAlways",		&Settings::bHLCorpseAlways,		true,	0, 0, 1 },
		{ "iHLCMinValue",		&Settings::iHLCMinValue,		false,	250, 0, 100000 },
		{ "bAutoLoot",				&Settings::bAutoLoot,				true,	1, 0, 1 },
		{ "bALAlways",				&Settings::bALAlways,				true,	1, 0, 1 },
		{ "iALPickupRadius",		&Settings::iALPickupRadius,			false,	300, 50, 1000 },
		{ "iALMaxPerTick",			&Settings::iALMaxPerTick,			false,	20, 1, 50 },
		{ "iALTimedMinutes",		&Settings::iALTimedMinutes,		false,	0, 0, 30 },
		{ "bHLModule",				&Settings::bHLModule,				true,	1, 0, 1 },
		{ "iALHoldMs",				&Settings::iALHoldMs,				false,	300, 0, 2000 },
		{ "iALToggleKey",			&Settings::iALToggleKey,			false,	0, 0, 511 },
		{ "iALHoldKey",				&Settings::iALHoldKey,				false,	18, 0, 511 },
		{ "iALPadToggle",			&Settings::iALPadToggle,			false,	0, 0, 65535 },
		{ "iALPadHold",				&Settings::iALPadHold,				false,	4096, 0, 65535 },
		{ "iLootMode",				&Settings::iLootMode,				false,	0, 0, 1 },
		{ "bKeepOpenNear",			&Settings::bKeepOpenNear,			true,	1, 0, 1 },
		{ "iKeepOpenDistance",		&Settings::iKeepOpenDistance,		false,	250, 50, 1000 },
		{ "bEngageByScroll",		&Settings::bEngageByScroll,			true,	1, 0, 1 },
		{ "iEngageKey",				&Settings::iEngageKey,				false,	18, 1, 511 },
		{ "iEngageMod",				&Settings::iEngageMod,				false,	3, 0, 3 },
		{ "iPadEngageKey",			&Settings::iPadEngageKey,			false,	4096, 0, 65535 },
		{ "iPadEngageMod",			&Settings::iPadEngageMod,			false,	256, 0, 65535 },
		{ "iControlsView",			&Settings::iControlsView,			false,	0, 0, 2 },
		{ "iHLCorpseGlow",			&Settings::iHLCorpseGlow,			false,	4, 0, 6 },
		{ "iVisual",				&Settings::iVisual,					false,	0,		0,		1 },
		{ "bBlockTakeAllOverweight",&Settings::bBlockTakeAllOverweight,	true,	0,		0,		1 },
		{ "bShowPickpocketChance",	&Settings::bShowPickpocketChance,		true,	1,		0,		1 },
		{ "bSmartItemColors",		&Settings::bSmartItemColors,			true,	1,		0,		1 },
		{ "iALMassHoldMs",			&Settings::iALMassHoldMs,				false,	1000,	0,		10000 },
		{ "iKhaosFontScale",		&Settings::iKhaosFontScale,			false,	135,	100,	250 },
		{ "iHLStyle",				&Settings::iHLStyle,				false,	0,		0,		1 },
		{ "iAlphaPassive",			&Settings::iAlphaPassive,			false,	50,		10,		100 },
		{ "bDetailsEnabled",		&Settings::bDetailsEnabled,			true,	0,		0,		1 },
		{ "bDetailsWorld",			&Settings::bDetailsWorld,			true,	1,		0,		1 },
		{ "iDetailsSide",			&Settings::iDetailsSide,			false,	0,		0,		2 },
		{ "iDetailsScale",			&Settings::iDetailsScale,			false,	100,	50,		200 },
		{ "iDetailsBgOpacity",		&Settings::iDetailsBgOpacity,		false,	70,		0,		100 },
		{ "bDetailsIcons",			&Settings::bDetailsIcons,			true,	1,		0,		1 },
		{ "bDetailsCompare",			&Settings::bDetailsCompare,			true,	1,		0,		1 },
		{ "iDetailsMaxRows",		&Settings::iDetailsMaxRows,			false,	4,		1,		8 },
		{ "bDetailsPluginSource",	&Settings::bDetailsPluginSource,		true,	0,		0,		1 },
		{ "iLanguage",				&Settings::iLanguage,				false,	0,		0,		1 },
	};

	const char kSection[] = "Settings";

	const Entry *Find(const char *name)
	{
		if (!name)
			return nullptr;
		for (const Entry &e : kTable)
		{
			if (_stricmp(e.name, name) == 0)
				return &e;
		}
		return nullptr;
	}

	int Clamp(const Entry &e, int v)
	{
		if (v < e.minVal) return e.minVal;
		if (v > e.maxVal) return e.maxVal;
		return v;
	}

	int Read(const Entry &e)
	{
		return e.isBool ? (*static_cast<bool *>(e.ptr) ? 1 : 0) : *static_cast<int *>(e.ptr);
	}

	void Write(const Entry &e, int v)
	{
		v = Clamp(e, v);
		if (e.isBool)
			*static_cast<bool *>(e.ptr) = (v != 0);
		else
			*static_cast<int *>(e.ptr) = v;
	}

	// BetterLooting.ini fica ao lado da DLL (funciona tambem com o MO2)
	const char *IniPath()
	{
		static char path[MAX_PATH] = "";
		if (!path[0])
		{
			HMODULE hm = nullptr;
			if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				(LPCSTR)&IniPath, &hm) && hm && GetModuleFileNameA(hm, path, MAX_PATH))
			{
				char *dot = strrchr(path, '.');
				if (dot)
					strcpy_s(dot, (size_t)(path + MAX_PATH - dot), ".ini");
				else
					strcat_s(path, MAX_PATH, ".ini");
			}
			else
			{
				strcpy_s(path, MAX_PATH, "Data\\SKSE\\Plugins\\BetterLooting.ini");
			}
		}
		return path;
	}
}


const char *Settings::GetAutoLootIniPath()
{
	static char path[MAX_PATH] = "";
	if (!path[0])
	{
		strcpy_s(path, MAX_PATH, IniPath());
		char *dot = strrchr(path, '.');
		if (dot)
			strcpy_s(dot, (size_t)(path + MAX_PATH - dot), "_AutoLoot.ini");
		else
			strcat_s(path, MAX_PATH, "_AutoLoot.ini");
	}
	return path;
}


bool Settings::Get(const char *name, int &out)
{
	const Entry *e = Find(name);
	if (!e)
		return false;
	out = Read(*e);
	return true;
}


bool Settings::GetDefault(const char *name, int &out)
{
	const Entry *e = Find(name);
	if (!e)
		return false;
	out = e->def;
	return true;
}


bool Settings::Set(const char *name, int val)
{
	const Entry *e = Find(name);
	if (!e)
		return false;
	Write(*e, val);
	_MESSAGE("  %s = %d", e->name, Read(*e));
	return true;
}


void Settings::SetCustomSwfAndSave(const char *name)
{
	if (!name) name = "";
	strncpy_s(Settings::sCustomSwf, name, _TRUNCATE);
	WritePrivateProfileStringA(kSection, "sCustomSwf", Settings::sCustomSwf, IniPath());
}

bool Settings::SetAndSave(const char *name, int val)
{
	const Entry *e = Find(name);
	if (!e)
		return false;

	Write(*e, val);

	char buf[16];
	sprintf_s(buf, "%d", Read(*e));
	if (!WritePrivateProfileStringA(kSection, e->name, buf, IniPath()))
		_MESSAGE("AVISO: nao consegui gravar %s no ini (erro %lu)", e->name, GetLastError());

	return true;
}


void Settings::Load()
{
	const char *path = IniPath();
	_MESSAGE("Settings::Load() de %s", path);

	DWORD attr = GetFileAttributesA(path);
	if (attr == INVALID_FILE_ATTRIBUTES)
	{
		_MESSAGE("  AVISO: o ficheiro nao existe, uso os valores por omissao");
		return;
	}

	for (const Entry &e : kTable)
	{
		char buf[32] = "";
		GetPrivateProfileStringA(kSection, e.name, "", buf, sizeof(buf), path);
		if (buf[0])
			Write(e, atoi(buf));
		else
			Write(e, e.def);
		_MESSAGE("  %s = %d", e.name, Read(e));
	}
	GetPrivateProfileStringA(kSection, "sCustomSwf", "", Settings::sCustomSwf, sizeof(Settings::sCustomSwf), path);
	_MESSAGE("  sCustomSwf = %s", Settings::sCustomSwf);
	_MESSAGE("");
}
