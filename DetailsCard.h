#pragma once

#include <SKSE.h>
#include <SKSE/GameMenus.h>
#include <SKSE/GameReferences.h>
#include "ItemData.h"

class DetailsCardMenu : public IMenu
{
public:
	using GRefCountBaseStatImpl::operator new;
	using GRefCountBaseStatImpl::operator delete;

	DetailsCardMenu();
	virtual ~DetailsCardMenu();

	virtual UInt32 ProcessMessage(UIMessage *message) override;

	static bool Install();
	static bool SendRequestStart();
	static DetailsCardMenu *GetSingleton() { return ms_pSingleton; }

	// Atualizado pelo LootMenu (na thread de UI ou jogo)
	static void UpdateFromLootMenu(
		const ItemData *item,
		TESObjectREFR *containerRef,
		bool isVisible,
		bool passiveInactive);

	// Esconde o cartao (ex.: ao fechar o LootMenu)
	static void Clear();
	static void HideOverlayOnly();

	// Chamado periodicamente (~10x/s) a partir de Hooks.cpp para o modo Mundo (crosshair)
	static void Tick();

	// Executado na thread de UI via SKSETaskInterface::AddUITask
	void UI_Render();

private:
	static DetailsCardMenu *ms_pSingleton;
	static BSSpinLock       ms_lock;
};
