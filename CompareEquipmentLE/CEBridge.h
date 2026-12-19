#pragma once

#include <SKSE.h>

namespace CEBridge
{
	struct SelectedItem
	{
		UInt32 formID;
		SInt32 count;
		SInt32 value;
		double weight;
		bool   isStolen;
		bool   isEnchanted;
		bool   isQuest;
		char   name[256];
	};

	// Resolve dinamicamente as exportacoes de BetterLooting.dll ou BetterLootingKhaos.dll.
	// Nao cria dependencia obrigatoria: devolve false se Better Looting nao estiver carregado.
	bool Init();
	bool IsConnected();

	bool GetSelectedLootItem(SelectedItem &out);
	void SetCompareActive(bool active);
}
