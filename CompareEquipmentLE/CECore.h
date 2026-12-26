#pragma once

#include <SKSE.h>

namespace CECore
{
	struct Config
	{
		// Geral
		bool bEnabled;
		bool bUseIcons;
		int  iMaxRows;
		int  iLayout;			// 0 = centered, 1 = upward, 2 = downward
		int  iScale;
		int  iBgAlpha;
		int  iVisualPreset;		// 0 = Modern (Badges + Big Numbers), 1 = Minimal (Arrows + Colors)
		bool bDynamicUpdate;		// atualizar automaticamente ao mudar de item selecionado

		// Em Menus (Inventory / Container / Barter / Gift / Crafting)
		bool bInMenuEnabled;
		int  iInMenuOffsetX;
		int  iInMenuOffsetY;

		// Fora de Menus (Mundo)
		bool bOutOfMenuEnabled;
		bool bToggleMode;
		int  iOutMenuOffsetX;
		int  iOutMenuOffsetY;

		// Better Looting (QuickLoot)
		bool bUseBetterLooting;
		int  iBLOffsetX;
		int  iBLOffsetY;

		// Controlos
		int  iCompareKeyVK;		// Virtual-Key (omissao 'V' = 86)
		int  iHoldDurationMs;	// segurar para voltar ao jogador (500ms)
		int  iReloadHoldMs;		// segurar para recarregar INI (3000ms)
		int  iPadMask;			// XInput mask (omissao D-pad Left = 0x0004)

		Config() :
			bEnabled(true), bUseIcons(true), iMaxRows(4), iLayout(0), iScale(100), iBgAlpha(88), iVisualPreset(0), bDynamicUpdate(true),
			bInMenuEnabled(true), iInMenuOffsetX(590), iInMenuOffsetY(250),
			bOutOfMenuEnabled(true), bToggleMode(true), iOutMenuOffsetX(450), iOutMenuOffsetY(250),
			bUseBetterLooting(true), iBLOffsetX(120), iBLOffsetY(320),
			iCompareKeyVK('V'), iHoldDurationMs(500), iReloadHoldMs(3000), iPadMask(0x0004)
		{}
	};

	extern Config g_cfg;

	void LoadConfig();
	void SaveConfig();
	void StartTicker();
}
