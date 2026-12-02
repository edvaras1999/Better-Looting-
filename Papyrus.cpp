#include <SKSE.h>
#include <SKSE/DebugLog.h>
#include <SKSE/PapyrusFunctions.h>

#include "Papyrus.h"
#include "Settings.h"
#include "LootMenu.h"
#include "AutoLoot.h"
#include "Hooks.h"

//========================================================
// funcoes nativas usadas pelo MCM (BetterLootingMCM.psc)
//========================================================
namespace
{
	// valor atual de uma definicao (ou o valor dado se a chave nao existir)
	SInt32 N_GetInt(BSFixedString key, SInt32 defaultValue)
	{
		int v = 0;
		if (Settings::Get(key.c_str(), v))
			return v;
		return defaultValue;
	}

	// valor por omissao de uma definicao
	SInt32 N_GetDefault(BSFixedString key, SInt32 fallback)
	{
		int v = 0;
		if (Settings::GetDefault(key.c_str(), v))
			return v;
		return fallback;
	}

	// altera uma definicao e grava-a no BetterLooting.ini
	void N_SetInt(BSFixedString key, SInt32 value)
	{
		if (!Settings::SetAndSave(key.c_str(), value))
			_MESSAGE("papyrus: SetInt com chave desconhecida: %s", key.c_str());
	}

	// o MCM mudou o visual: o menu de loot e recriado na proxima abertura
	void N_ApplyVisual()
	{
		LootMenu::RequestVisualReload();
	}

	SInt32 N_GetRule(BSFixedString section, BSFixedString key, SInt32 defaultValue)
	{
		int v = 0;
		if (AutoLoot::GetRule(section.c_str(), key.c_str(), v))
			return v;
		return defaultValue;
	}

	void N_SetRule(BSFixedString section, BSFixedString key, SInt32 value)
	{
		AutoLoot::SetRule(section.c_str(), key.c_str(), value);
	}

	// 1 se o ultimo botao premido foi do comando
	SInt32 N_UsingGamepad()
	{
		return Hooks::IsUsingGamepad() ? 1 : 0;
	}

	void N_Log(BSFixedString msg)
	{
		_MESSAGE("papyrus: %s", msg.c_str());
	}
}


bool Papyrus::RegisterFunctions(VMState *state)
{
	SKSEScript::RegisterFunction("BetterLootingNative", "GetInt", &N_GetInt, state);
	SKSEScript::RegisterFunction("BetterLootingNative", "GetDefault", &N_GetDefault, state);
	SKSEScript::RegisterFunction("BetterLootingNative", "SetInt", &N_SetInt, state);
	SKSEScript::RegisterFunction("BetterLootingNative", "ApplyVisual", &N_ApplyVisual, state);
	SKSEScript::RegisterFunction("BetterLootingNative", "GetRule", &N_GetRule, state);
	SKSEScript::RegisterFunction("BetterLootingNative", "SetRule", &N_SetRule, state);
	SKSEScript::RegisterFunction("BetterLootingNative", "UsingGamepad", &N_UsingGamepad, state);
	SKSEScript::RegisterFunction("BetterLootingNative", "Log", &N_Log, state);

	_MESSAGE("Funcoes Papyrus registadas (BetterLootingNative)");
	return true;
}
