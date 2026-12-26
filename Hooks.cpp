#include <SKSE.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>		// GetAsyncKeyState e as teclas virtuais (VK_...)
#include <SKSE/DebugLog.h>
#include <SKSE/GameForms.h>
#include <SKSE/GameObjects.h>
#include <SKSE/GameEvents.h>
#include <SKSE/GameMenus.h>
#include <SKSE/GameInput.h>
#include <SKSE/GameRTTI.h>
#include <SKSE/SafeWrite.h>

#include "Hooks.h"
#include "LootMenu.h"
#include "Settings.h"
#include "Highlight.h"
#include "AutoLoot.h"
#include "BTPS.h"

//========================================================
// input patches
//========================================================

// ルートメニューが開いてる場合は、マウスホイールでカメラが移動しないよう書き換える
template <UInt32 VTBL>
class CameraStateHandler : public PlayerInputHandler
{
public:
	typedef bool(CameraStateHandler::*FnCanProcess)(InputEvent* evn);

	static FnCanProcess fnCanProcessOld;

	bool CanProcess_Hook(InputEvent* evn)
	{
		bool result = (this->*fnCanProcessOld)(evn);
		LootMenu *lootMenu = LootMenu::GetSingleton();

		if (result && lootMenu && (lootMenu->IsInteractive() || lootMenu->WheelEngages()))
		{
			result = (evn->GetControlID() == InputStringHolder::GetSingleton()->togglePOV);
		}

		return result;
	}

	static void InitHook()
	{
		fnCanProcessOld = SafeWrite32(VTBL + 4, &CanProcess_Hook);
	}
};

template <UInt32 VTBL> typename CameraStateHandler<VTBL>::FnCanProcess CameraStateHandler<VTBL>::fnCanProcessOld;

typedef CameraStateHandler<0x010E29D4> ThirdPersonStateHandler;
typedef CameraStateHandler<0x010E30B0> FirstPersonStateHandler;


// ルートメニューが開いている場合は、箱コン上下ボタンでお気に入りが開かないよう書き換える
class FavoritesHandler : public MenuEventHandler
{
public:
	typedef bool(FavoritesHandler::*FnCanProcess)(InputEvent *);

	static FnCanProcess fnCanProcess;

	bool CanProcess_Hook(InputEvent *evn)
	{
		bool result = (this->*fnCanProcess)(evn);
		LootMenu *lootMenu = LootMenu::GetSingleton();

		if (result && lootMenu && lootMenu->IsInteractive())
		{
			if (evn->deviceType == BSInputDevice::kType_Gamepad && evn->eventType == InputEvent::kEventType_Button)
			{
				ButtonEvent *button = static_cast<ButtonEvent *>(evn);
				result = (button->keyMask != KeyCode::Gamepad_Up && button->keyMask != KeyCode::Gamepad_Down);
			}
		}

		return result;
	}

	static void InitHook()
	{
		fnCanProcess = SafeWrite32(0x010E6A38 + 0x01 * 4, &CanProcess_Hook);
	}
};

FavoritesHandler::FnCanProcess FavoritesHandler::fnCanProcess;



#ifdef USE_JUMP_KEY
// ルートメニューが開いている場合は、ジャンプしないよう書き換える
class JumpHandlerEx : public JumpHandler
{
public:
	typedef bool(JumpHandlerEx::*FnCanProcess)(InputEvent* evn);

	static FnCanProcess fnCanProcessOld;

	bool CanProcess_Hook(InputEvent* evn)
	{
		LootMenu *lootMenu = LootMenu::GetSingleton();
		return (lootMenu && lootMenu->IsInteractive()) ? false : (this->*fnCanProcessOld)(evn);
	}

	static void InitHook()
	{
		fnCanProcessOld = SafeWrite32(0x010D460C + 4, &CanProcess_Hook);
	}
};

JumpHandlerEx::FnCanProcess JumpHandlerEx::fnCanProcessOld;
#endif


// ルートメニューが開いている場合は、武器構えボタンでコンテナが開くよう書き換える
class ReadyWeaponHandlerEx : public ReadyWeaponHandler
{
public:
	typedef void(ReadyWeaponHandlerEx::*FnProcessButton)(ButtonEvent* evn, PlayerControls::Data14 *data);

	static FnProcessButton fnProcessButtonOld;

	void ProcessButton_Hook(ButtonEvent* evn, PlayerControls::Data14 *data)
	{
		LootMenu *lootMenu = LootMenu::GetSingleton();

		static bool bProcessLongTap = false;

		if (!evn->IsDown())
		{
			if (bProcessLongTap && evn->timer > 2.0f)
			{
				bProcessLongTap = false;

				if (lootMenu && !lootMenu->IsInteractive())
				{
					bool disabled = !lootMenu->IsDisabled();
					lootMenu->SetDisabled(disabled);
					
					typedef void(*FnDebug_Notification)(const char *, bool, bool);
					const FnDebug_Notification fnDebug_Notification = (FnDebug_Notification)0x008997A0;

					fnDebug_Notification((disabled ? "Better Looting has been disabled." : "Better Looting has been enabled."), false, true);
				}
			}

			return;
		}

		bProcessLongTap = true;

		if (lootMenu && lootMenu->IsInteractive())
		{
			g_thePlayer->StartActivation();
		}
		else
		{
			(this->*fnProcessButtonOld)(evn, data);
		}
	}

	static void InitHook()
	{
		fnProcessButtonOld = SafeWrite32(0x010D45C4 + 0x04 * 4, &ProcessButton_Hook);
	}
};

ReadyWeaponHandlerEx::FnProcessButton ReadyWeaponHandlerEx::fnProcessButtonOld;


// アクティベート時の動作を書き換える
class PlayerCharacterEx : public PlayerCharacter
{
public:
	typedef void(PlayerCharacterEx::*FnStartActivation)();

	static FnStartActivation fnStartActivationOld;

	// abre o contentor/cadaver normalmente (sem passar pelo menu de loot)
	static void OpenContainer()
	{
		if (fnStartActivationOld)
			(static_cast<PlayerCharacterEx *>(g_thePlayer)->*fnStartActivationOld)();
	}

	void StartActivation_Hook()
	{
		LootMenu *lootMenu = LootMenu::GetSingleton();

		if (lootMenu && lootMenu->IsInteractive())
		{
			lootMenu->TakeItem();
		}
		else
		{
			(this->*fnStartActivationOld)();
		}
	}

	static void InitHook()
	{
		fnStartActivationOld = WriteRelCall(0x0077265A, &StartActivation_Hook);
	}
};

PlayerCharacterEx::FnStartActivation PlayerCharacterEx::fnStartActivationOld;


// Teclas da janela de loot. Com a janela aberta, cada acao tem a sua tecla e o seu modificador (Shift, Ctrl
// ou Alt), configuraveis, e tambem o seu botao do comando e modificador do comando (LB, RB, LT ou RT).
// Codigo da tecla: 1-255 = teclado (DirectInput), 256+ = rato. Botoes do comando: mascara XInput.
// As teclas que correspondem a uma acao sao retiradas da lista de eventos, para o jogo nao fazer o que
// elas fariam com a janela fechada (ativar, empunhar arma, atacar...). A tecla/botao de Ativar e de
// Empunhar arma do jogo tambem sao retirados, para nao pegarem itens por conta propria.
namespace
{
	bool g_usingGamepad = false;
}

bool Hooks::IsUsingGamepad()
{
	return g_usingGamepad;
}

class PlayerControlsEx : public PlayerControls
{
public:
	typedef EventResult(PlayerControlsEx::*FnReceiveEvent)(InputEvent **evn, BSTEventSource<InputEvent *> *source);

	static FnReceiveEvent fnReceiveEventOld;

	enum Action
	{
		kAct_Take,
		kAct_TakeOne,
		kAct_Use,
		kAct_TakeAll,
		kAct_Search,
		kAct_EquipRight,
		kAct_EquipLeft,
		kAct_Count
	};

	EventResult ReceiveEvent_Hook(InputEvent **evn, BSTEventSource<InputEvent *> *source)
	{
		Highlight::Tick();
		AutoLoot::Tick();
		if (LootMenu *iiMenu = LootMenu::GetSingleton())
			iiMenu->TickIIAnim();

		// a janela de loot nunca fica escondida com a mira ainda no alvo (verifica-se 10 vezes por segundo)
		{
			static DWORD s_lastHeal = 0;
			const DWORD healNow = GetTickCount();
			if (healNow - s_lastHeal > 100)
			{
				s_lastHeal = healNow;
				LootMenu *healMenu = LootMenu::GetSingleton();
				if (healMenu)
				{
					healMenu->HealVisibility();
					healMenu->CheckProximity();
					BTPS::SetWidgetHidden(healMenu->IsInteractive());	// o widget do BTPS so se esconde com a nossa janela a responder
				}
			}
		}

		if (evn && *evn)
		{
			FilterEvents(evn);
			if (!*evn)
				return kEvent_Continue;
		}

		return (this->*fnReceiveEventOld)(evn, source);
	}

	static int KeyOf(int a_action)
	{
		switch (a_action)
		{
		case kAct_Take:			return Settings::iKeyTake;
		case kAct_TakeOne:		return Settings::iKeyTakeOne;
		case kAct_Use:			return Settings::iKeyUse;
		case kAct_TakeAll:		return Settings::iKeyTakeAll;
		case kAct_Search:		return Settings::iKeySearch;
		case kAct_EquipRight:	return Settings::iKeyEquipRight;
		case kAct_EquipLeft:	return Settings::iKeyEquipLeft;
		}
		return 0;
	}

	static int ModOf(int a_action)
	{
		switch (a_action)
		{
		case kAct_Take:			return Settings::iModTake;
		case kAct_TakeOne:		return Settings::iModTakeOne;
		case kAct_Use:			return Settings::iModUse;
		case kAct_TakeAll:		return Settings::iModTakeAll;
		case kAct_Search:		return Settings::iModSearch;
		case kAct_EquipRight:	return Settings::iModEquipRight;
		case kAct_EquipLeft:	return Settings::iModEquipLeft;
		}
		return 0;
	}

	static int PadKeyOf(int a_action)
	{
		switch (a_action)
		{
		case kAct_Take:			return Settings::iPadTake;
		case kAct_TakeOne:		return Settings::iPadTakeOne;
		case kAct_Use:			return Settings::iPadUse;
		case kAct_TakeAll:		return Settings::iPadTakeAll;
		case kAct_Search:		return Settings::iPadSearch;
		case kAct_EquipRight:	return Settings::iPadEquipRight;
		case kAct_EquipLeft:	return Settings::iPadEquipLeft;
		}
		return 0;
	}

	static int PadModOf(int a_action)
	{
		switch (a_action)
		{
		case kAct_Take:			return Settings::iPadModTake;
		case kAct_TakeOne:		return Settings::iPadModTakeOne;
		case kAct_Use:			return Settings::iPadModUse;
		case kAct_TakeAll:		return Settings::iPadModTakeAll;
		case kAct_Search:		return Settings::iPadModSearch;
		case kAct_EquipRight:	return Settings::iPadModEquipRight;
		case kAct_EquipLeft:	return Settings::iPadModEquipLeft;
		}
		return 0;
	}

	// 0 = nenhum, 1 = Shift, 2 = Ctrl, 3 = Alt; 99 = combinacao que nao usamos.
	// Le o estado REAL das teclas no Windows: seguir so os eventos deixava um modificador "preso" (por exemplo o Alt,
	// depois de sair do jogo com Alt+Tab, em que o evento de soltar se perde) e o E passava a ser "pegar so um".
	static int ActiveModifier(const bool *)
	{
		const bool shift = (GetAsyncKeyState(VK_LSHIFT) & 0x8000) || (GetAsyncKeyState(VK_RSHIFT) & 0x8000);
		const bool ctrl = (GetAsyncKeyState(VK_LCONTROL) & 0x8000) || (GetAsyncKeyState(VK_RCONTROL) & 0x8000);
		const bool alt = (GetAsyncKeyState(VK_LMENU) & 0x8000) || (GetAsyncKeyState(VK_RMENU) & 0x8000);

		if (!shift && !ctrl && !alt) return 0;
		if (shift && !ctrl && !alt) return 1;
		if (ctrl && !shift && !alt) return 2;
		if (alt && !shift && !ctrl) return 3;
		return 99;
	}

	// 0 = nenhum, senao o botao modificador premido (0x100 LB, 0x200 RB, 9 LT, 10 RT); 99 = mais de um
	static int ActivePadModifier(bool a_lb, bool a_rb, bool a_lt, bool a_rt)
	{
		int count = 0;
		int code = 0;
		if (a_lb) { ++count; code = 0x100; }
		if (a_rb) { ++count; code = 0x200; }
		if (a_lt) { ++count; code = 9; }
		if (a_rt) { ++count; code = 10; }

		if (count == 0) return 0;
		if (count == 1) return code;
		return 99;
	}

	static void RunAction(int a_action, LootMenu *a_menu)
	{
		switch (a_action)
		{
		case kAct_Take:			a_menu->TakeItem(false, false);	break;
		case kAct_TakeOne:		a_menu->TakeItem(false, true);	break;
		case kAct_Use:			a_menu->UseSelected(0);			break;
		case kAct_TakeAll:		a_menu->TakeAllItems();			break;
		case kAct_EquipRight:	a_menu->UseSelected(1);			break;
		case kAct_EquipLeft:	a_menu->UseSelected(2);			break;
		}
	}

	static void FilterEvents(InputEvent **evn)
	{
		static bool s_padLB = false, s_padRB = false, s_padLT = false, s_padRT = false;
		static bool s_consumedKey[512] = {};		// teclas/botoes do rato cujo premir foi consumido
		static bool s_consumedPad[65536] = {};		// botoes do comando cujo premir foi consumido
		static bool s_anyConsumed = false;			// evita limpar 64 KB em todos os frames
		static int s_searchId = -1;					// Procurar premido e consumido (teclado: codigo; comando: 100000 + mascara)
		static bool s_searchDone = false;			// Procurar ja disparou neste premir
		static bool s_massDone[2] = { false, false }; // auto-loot em massa ja disparou neste premir (teclado/pad)

		LootMenu *lootMenu = LootMenu::GetSingleton();
		const bool windowShown = (lootMenu && lootMenu->IsVisible());			// a janela esta no ecra
		const bool visible = (lootMenu && lootMenu->IsInteractive());			// e responde aos controlos (no modo passivo, so depois de selecionada)

		// os modificadores do comando so contam com a janela aberta; fora dela esquece-se o que ficou "preso"
		// (se o botao continua premido, os eventos de repeticao voltam a marca-lo na mesma passagem)
		if (!windowShown)
		{
			s_padLB = false;
			s_padRB = false;
			s_padLT = false;
			s_padRT = false;
			if (s_anyConsumed)
			{
				memset(s_consumedKey, 0, sizeof(s_consumedKey));
				memset(s_consumedPad, 0, sizeof(s_consumedPad));
				s_searchId = -1;
				s_searchDone = false;
				s_anyConsumed = false;
			}
		}

		// teclas e botoes de Ativar e de Empunhar arma do jogo
		int gameActivate = -1, gameReady = -1, gamePadActivate = -1, gamePadReady = -1;
		if (visible)
		{
			InputStringHolder *holder = InputStringHolder::GetSingleton();
			InputMappingManager *mapping = InputMappingManager::GetSingleton();
			if (holder && mapping)
			{
				UInt32 k;
				k = mapping->GetMappedKey(holder->activate, BSInputDevice::kType_Keyboard);
				if (k != InputMappingManager::kInvalid) gameActivate = (int)k;
				k = mapping->GetMappedKey(holder->readyWeapon, BSInputDevice::kType_Keyboard);
				if (k != InputMappingManager::kInvalid) gameReady = (int)k;
				k = mapping->GetMappedKey(holder->activate, BSInputDevice::kType_Gamepad);
				if (k != InputMappingManager::kInvalid) gamePadActivate = (int)k;
				k = mapping->GetMappedKey(holder->readyWeapon, BSInputDevice::kType_Gamepad);
				if (k != InputMappingManager::kInvalid) gamePadReady = (int)k;
			}
		}

		InputEvent *prev = nullptr;
		InputEvent *cur = *evn;
		while (cur)
		{
			InputEvent *next = cur->next;
			bool consume = false;

			const bool isKeyboard = (cur->deviceType == BSInputDevice::kType_Keyboard);
			const bool isMouse = (cur->deviceType == BSInputDevice::kType_Mouse);
			const bool isPad = (cur->deviceType == BSInputDevice::kType_Gamepad);

			if (cur->eventType == InputEvent::kEventType_Button && (isKeyboard || isMouse || isPad))
			{
				ButtonEvent *btn = static_cast<ButtonEvent *>(cur);
				const UInt32 code = isKeyboard ? btn->keyMask : (isMouse ? (256 + btn->keyMask) : btn->keyMask);
				const bool codeOk = isPad ? (code < 65536) : (code < 512);

				if (btn->IsDown())
					g_usingGamepad = isPad;

				// modificadores (teclado lido via GetAsyncKeyState em ActiveModifier)
				if (isPad)
				{
					const bool held = !btn->IsUp();
					if (code == 0x100) s_padLB = held;
					else if (code == 0x200) s_padRB = held;
					else if (code == 9) s_padLT = held;
					else if (code == 10) s_padRT = held;
				}

				// varrimento: so observa a tecla/botao (nao o consome), por isso o E/A continua a funcionar normalmente
				if (!isPad && code == (UInt32)Settings::iHLScanKey)
					Highlight::OnScanKey(btn->IsDown(), btn->IsUp(), btn->timer, visible, false);
				else if (isPad && Settings::iHLScanPad != 0 && code == (UInt32)Settings::iHLScanPad)
					Highlight::OnScanKey(btn->IsDown(), btn->IsUp(), btn->timer, visible, true);

				// auto-loot em massa ao segurar a tecla de loot por iALMassHoldMs (funciona mesmo em modo passivo)
				if (Settings::bAutoLoot && Settings::iALMassHoldMs > 0)
				{
					const bool isMassKey = (!isPad && code == (UInt32)Settings::iKeyTake) ||
						(isPad && Settings::iPadTake != 0 && code == (UInt32)Settings::iPadTake);
					if (isMassKey)
					{
						const int midx = isPad ? 1 : 0;
						if (btn->IsDown())
							s_massDone[midx] = false;
						else if (btn->IsUp())
							s_massDone[midx] = false;
						else if (!s_massDone[midx] && !visible && btn->IsPressed() &&
							btn->timer * 1000.0f >= (float)Settings::iALMassHoldMs)
						{
							s_massDone[midx] = true;
							AutoLoot::RunAllInRadius();
						}
					}
				}

				// apanhar automatico: tecla/botao de ligar-desligar e de manter premido (so observa)
				if (!isPad)
				{
					if (Settings::iALToggleKey != 0 && code == (UInt32)Settings::iALToggleKey && btn->IsDown())
						AutoLoot::OnToggleKey(visible);
					if (Settings::iALHoldKey != 0 && code == (UInt32)Settings::iALHoldKey)
						AutoLoot::OnHoldKey(btn->IsDown(), btn->IsUp(), btn->timer, visible, false);
				}
				else
				{
					if (Settings::iALPadToggle != 0 && code == (UInt32)Settings::iALPadToggle && btn->IsDown())
						AutoLoot::OnToggleKey(visible);
					if (Settings::iALPadHold != 0 && code == (UInt32)Settings::iALPadHold)
						AutoLoot::OnHoldKey(btn->IsDown(), btn->IsUp(), btn->timer, visible, true);
				}

				if (codeOk)
				{
					bool &consumedFlag = isPad ? s_consumedPad[code] : s_consumedKey[code];
					const int id = isPad ? (100000 + (int)code) : (int)code;

					if (consumedFlag)
					{
						// repeticao ou soltar de uma tecla ja consumida
						consume = true;

						if (id == s_searchId)
						{
							const bool reached = (Settings::iSearchHoldMs <= 0) ||
								(btn->IsPressed() && btn->timer * 1000.0f >= (float)Settings::iSearchHoldMs);
							if (!s_searchDone && reached && !btn->IsUp())
							{
								s_searchDone = true;
								Highlight::MarkSearched(lootMenu ? lootMenu->GetContainerRef() : nullptr);
								PlayerCharacterEx::OpenContainer();
							}
						}

						if (btn->IsUp())
						{
							consumedFlag = false;
							if (id == s_searchId)
								s_searchId = -1;
						}
					}
					else if (windowShown && !visible && btn->IsDown() && Settings::iLootMode == 1)
					{
						// modo passivo: o E (e o resto) fazem o que o jogo faz; so esta combinacao seleciona o menu
						bool engage = false;
						if (isPad)
						{
							engage = Settings::iPadEngageKey != 0 && code == (UInt32)Settings::iPadEngageKey &&
								ActivePadModifier(s_padLB, s_padRB, s_padLT, s_padRT) == Settings::iPadEngageMod;
						}
						else
						{
							engage = code == (UInt32)Settings::iEngageKey && ActiveModifier(nullptr) == Settings::iEngageMod;
						}

						if (engage)
						{
							consume = true;
							consumedFlag = true;
							s_anyConsumed = true;
							lootMenu->Engage();
						}
					}
					else if (visible && btn->IsDown())
					{
						int matched = -1;

						if (isPad)
						{
							const int modifier = ActivePadModifier(s_padLB, s_padRB, s_padLT, s_padRT);
							for (int act = 0; act < kAct_Count; ++act)
							{
								const int key = PadKeyOf(act);
								if (key != 0 && (UInt32)key == code && PadModOf(act) == modifier)
								{
									matched = act;
									break;
								}
							}
						}
						else
						{
							const int modifier = ActiveModifier(nullptr);
							for (int act = 0; act < kAct_Count; ++act)
							{
								if ((UInt32)KeyOf(act) == code && ModOf(act) == modifier)
								{
									matched = act;
									break;
								}
							}
						}

						if (matched >= 0)
						{
							consume = true;
							consumedFlag = true;
							s_anyConsumed = true;

							if (matched == kAct_Search)
							{
								s_searchId = id;
								s_searchDone = false;
								if (Settings::iSearchHoldMs <= 0)
								{
									s_searchDone = true;
									Highlight::MarkSearched(lootMenu->GetContainerRef());
									PlayerCharacterEx::OpenContainer();
								}
							}
							else
							{
								RunAction(matched, lootMenu);
							}
						}
						else if ((isKeyboard && ((int)code == gameActivate || (int)code == gameReady)) ||
							(isPad && ((int)code == gamePadActivate || (int)code == gamePadReady)))
						{
							// o Ativar/Empunhar arma do jogo nao faz nada por conta propria com a janela aberta
							consume = true;
							consumedFlag = true;
							s_anyConsumed = true;
						}
					}
				}
			}

			if (consume)
			{
				if (prev)
					prev->next = next;
				else
					*evn = next;
			}
			else
			{
				prev = cur;
			}

			cur = next;
		}
	}

	static void InitHook()
	{
		fnReceiveEventOld = SafeWrite32(0x010D4680 + 0x04 * 1, &ReceiveEvent_Hook);
	}
};

PlayerControlsEx::FnReceiveEvent PlayerControlsEx::fnReceiveEventOld;


//========================================================
// crosshair text patches
//========================================================

template <UInt32 VTBL>
class TESBoundObjectEx : public TESObjectCONT
{
public:
	typedef bool(TESBoundObjectEx::*FnGetCrosshairText)(TESObjectREFR *ref, BSString * dst, bool arg3);

	static FnGetCrosshairText fnGetCrosshairText;

	bool GetCrosshairText_Hook(TESObjectREFR *ref, BSString * dst, bool unk)
	{
		UInt32 retnAddr = *(UInt32*)(&ref - 1);

		if (retnAddr == 0x0073A136 && LootMenu::CanOpen(ref))
			return false;

		return (this->*fnGetCrosshairText)(ref, dst, unk);
	}

	static void InitHook()
	{
		fnGetCrosshairText = SafeWrite32(VTBL + 0x4D * 4, &GetCrosshairText_Hook);
	}
};

template <UInt32 VTBL>
typename TESBoundObjectEx<VTBL>::FnGetCrosshairText TESBoundObjectEx<VTBL>::fnGetCrosshairText;

typedef TESBoundObjectEx<0x01084D44> TESObjectCONTEx;
typedef TESBoundObjectEx<0x010841B4> TESObjectACTIEx;	// for ash pile
typedef TESBoundObjectEx<0x010A5964> TESNPCEx;


//========================================================
// HDT patch
//========================================================

#include <map>

class FreezeEventHandler : public BSTEventSink<MenuOpenCloseEvent>
{
public:
	typedef EventResult(FreezeEventHandler::*FnReceiveEvent)(MenuOpenCloseEvent *evn, BSTEventSource<MenuOpenCloseEvent> *src);

	static std::map<UInt32, FnReceiveEvent> ms_handlerMap;

	UInt32 GetVPtr() const
	{
		return *(UInt32*)this;
	}

	EventResult ReceiveEvent_Hook(MenuOpenCloseEvent *evn, BSTEventSource<MenuOpenCloseEvent> *src)
	{
		static BSFixedString menuName = "Better Looting Menu";

		if (evn->menuName == menuName)
		{
			_MESSAGE("* hdt-pe sink is skipped");
			return kEvent_Continue;
		}

		auto it = ms_handlerMap.find(GetVPtr());
		if (it == ms_handlerMap.end())
			return kEvent_Continue;

		FnReceiveEvent handler = it->second;
		return (this->*handler)(evn, src);
	}

	void InstallHook()
	{
		UInt32 vptr = GetVPtr();
		FreezeEventHandler::FnReceiveEvent pFn = SafeWrite32(vptr + 4, &FreezeEventHandler::ReceiveEvent_Hook);
		ms_handlerMap[vptr] = pFn;
	}
};

std::map<UInt32, FreezeEventHandler::FnReceiveEvent> FreezeEventHandler::ms_handlerMap;


class MenuOpenCloseEventSource : public BSTEventSource<MenuOpenCloseEvent>
{
public:
	void ProcessHook()
	{
		lock.Lock();

		BSTEventSink<MenuOpenCloseEvent> *sink;
		UInt32 idx = 0;
		while (eventSinks.GetAt(idx, sink))
		{
			const char * className = GetObjectClassName(sink);
			if (strcmp(className, "class FreezeEventHandler") == 0)
			{
				FreezeEventHandler *freezeEventHandler = static_cast<FreezeEventHandler *>(sink);
				_MESSAGE("<< hdtPhysicsExtensions detected %p>>", freezeEventHandler->GetVPtr());

				freezeEventHandler->InstallHook();
			}

			++idx;
		}

		lock.Unlock();
	}


	static void InitHook()
	{
		MenuManager *mm = MenuManager::GetSingleton();
		if (mm)
		{
			MenuOpenCloseEventSource *pThis = static_cast<MenuOpenCloseEventSource*>(mm->GetMenuOpenCloseEventSource());
			pThis->ProcessHook();
		}
	}
};

//========================================================

namespace Hooks
{
	void Install()
	{
		// input patches: instala ambos para suportar troca a quente entre comando e teclado/rato
		FavoritesHandler::InitHook();				// directional pad
		ThirdPersonStateHandler::InitHook();		// mouse wheel
		FirstPersonStateHandler::InitHook();		// mouse wheel
#ifdef USE_JUMP_KEY
		JumpHandlerEx::InitHook();					// [Space] or (Y)
#endif
		ReadyWeaponHandlerEx::InitHook();			// [R] or (X)
		PlayerCharacterEx::InitHook();				// [E] or (A)
		PlayerControlsEx::InitHook();				// teclas da janela de loot (teclado, rato e comando)

		// crosshair text patches
		TESObjectCONTEx::InitHook();
		TESObjectACTIEx::InitHook();
		TESNPCEx::InitHook();

		// HDT patch
		MenuOpenCloseEventSource::InitHook();
	}
}
