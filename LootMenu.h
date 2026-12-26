#pragma once

#include <SKSE.h>
#include <SKSE/GameTypes.h>
#include <SKSE/GameInput.h>
#include <SKSE/GameEvents.h>
#include <SKSE/GameMenus.h>
#include <SKSE/GameReferences.h>
#include <vector>
#include "ItemData.h"

class LootMenu : public IMenu,
	public MenuEventHandler,
	public BSTEventSink<TESContainerChangedEvent>,
	public BSTEventSink<MenuOpenCloseEvent>,
	public BSTEventSink<SKSECrosshairRefEvent>
{
protected:
	TESObjectREFR *				m_targetRef;
	TESObjectREFR *				m_containerRef;
	TESForm *					m_owner;
	SInt32						m_selectedIndex;
	//std::vector<ItemData>		m_items;
	BSTArray<ItemData>			m_items;
	const char *				m_mcRoot;
	int							m_visual;		// visual com que este menu foi criado (Settings::iVisual)
	bool						m_bNowTaking;
	bool						m_bOpenAnim;
	bool						m_bUpdateRequest;
	bool						m_bDisabled;
	bool						m_engaged = false;

	static LootMenu *			ms_pSingleton;
	static BSSpinLock			ms_lock;

public:
	using GRefCountBaseStatImpl::operator new;
	using GRefCountBaseStatImpl::operator delete;

	LootMenu();
	virtual ~LootMenu();

	static bool Install();
	static bool SendRequestStart();
	static bool SendRequestStop();
	static void RequestVisualReload();
	static LootMenu * GetSingleton()	{ return ms_pSingleton; }

	void Setup();

	static bool CanOpen(TESObjectREFR *a_ref);
	bool IsOpen() const;
	bool IsVisible() const;
	bool IsInteractive() const;		// visivel e a responder (no modo passivo, so depois de selecionada)
	bool IsEngaged() const { return m_engaged; }
	bool WheelEngages() const;		// no modo passivo a roda do rato seleciona o menu
	void Engage();					// seleciona o menu (modo passivo)
	void CheckProximity();			// fecha a janela quando a mira nao esta no alvo e o jogador se afastou
	bool IsDisabled() const				{ return m_bDisabled; }
	TESObjectREFR * GetContainerRef() const	{ return m_containerRef; }
	void SetDisabled(bool disabled)		{ m_bDisabled = disabled; }
	const char * GetMcRoot()			{ return m_mcRoot; }

	bool Open(TESObjectREFR *a_ref);
	void Close();
	void Update();
	void Sort();
	void SetIndex(SInt32 index);
	void TakeItem(bool a_all = false, bool a_single = false);
	void TickIIAnim();		// sincroniza e estende animacao do Immersive Interactions LE
	void TakeAllItems();
	void HealVisibility();	// janela aberta mas escondida com a mira ainda no alvo: volta a mostrar
	void UseSelected(int a_hand);	// 0 = por omissao, 1 = mao direita, 2 = mao esquerda

	// for debugging purpose
	void Dump();

protected:
	// @override IMenu
	virtual UInt32 ProcessMessage(UIMessage *message) override;

	// @override MenuEventHandler
	virtual bool CanProcess(InputEvent *evn) override;
	virtual bool ProcessButton(ButtonEvent *evn) override;

	// @override BSTEventSink
	virtual EventResult ReceiveEvent(TESContainerChangedEvent *evn, BSTEventSource<TESContainerChangedEvent> *src) override;
	virtual EventResult ReceiveEvent(MenuOpenCloseEvent *evn, BSTEventSource<MenuOpenCloseEvent> *src) override;
	virtual EventResult ReceiveEvent(SKSECrosshairRefEvent *evn, BSTEventSource<SKSECrosshairRefEvent> *src) override;

	void OnMenuOpen();
	void OnMenuClose();

	void Clear();
	void TakeItemImmediate(bool a_all, bool a_single);

	// scaleform
	void InvokeScaleform_Open();
	void InvokeScaleform_Close();
	void InvokeScaleform_SetIndex();
	void InvokeScaleform_ButtonBar();
	bool IsNearTarget() const;

public:
	// executados na thread de UI (via QueueUITask), protocolo do LootMenuIE.swf
	void UI_Init(GFxMovieView *a_view);
	void UI_Open(GFxMovieView *a_view);
	void UI_Close(GFxMovieView *a_view);
	void UI_SetIndex(GFxMovieView *a_view);
	void UI_ButtonBar(GFxMovieView *a_view);

protected:

	// misc
	static void SendItemsPickpocketedEvent(UInt32 numItems);
	static void SendChestLootedEvent();
	void PlaySound(TESForm *item);
	void PlayAnimation(const char *fromName, const char *toName);
	void PlayAnimationOpen();
	void PlayAnimationClose();

};
