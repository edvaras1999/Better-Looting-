#include "LootMenu.h"
#include "CompareBridge.h"
#include <Skyrim/FileIO/TESDataHandler.h>
#include <Skyrim/Animation/IAnimationGraphManagerHolder.h>
#include "Settings.h"
#include "Highlight.h"
#include "Equip.h"
#include "Hooks.h"
#include "BTPS.h"
#include <string>
#include <SKSE/PluginAPI.h>
#include <SKSE/DebugLog.h>
#include <SKSE/GameRTTI.h>
#include <SKSE/GameForms.h>
#include <SKSE/GameObjects.h>
#include <SKSE/GameExtraData.h>
#include <SKSE/GameInput.h>
#include <SKSE/GameSettings.h>
#include <SKSE/Scaleform.h>
#include <SKSE/NiNodes.h>
#include <SKSE/NiControllers.h>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <algorithm>
#include <memory>


static void QueueUITask(void (LootMenu::*fn)(GFxMovieView *));
static void StopIIAnim();

LootMenu * LootMenu::ms_pSingleton = nullptr;
BSSpinLock LootMenu::ms_lock;


// Opens LootMenu when LoadingMenu is closed.
class AutoOpenLootMenuSink : public BSTEventSink<MenuOpenCloseEvent>
{
public:
	EventResult ReceiveEvent(MenuOpenCloseEvent *evn, BSTEventSource<MenuOpenCloseEvent> *src)
	{
		MenuManager *mm = MenuManager::GetSingleton();
		UIStringHolder *holder = UIStringHolder::GetSingleton();

		if (evn->menuName == holder->loadingMenu && !evn->opening)
		{
			LootMenu *lootMenu = LootMenu::GetSingleton();

			if (lootMenu || LootMenu::SendRequestStart())
			{
				mm->BSTEventSource<MenuOpenCloseEvent>::RemoveEventSink(this);
				delete this;
			}
		}

		return kEvent_Continue;
	}

	static void Register()
	{
		MenuManager *mm = MenuManager::GetSingleton();
		if (mm)
		{
			AutoOpenLootMenuSink *sink = new AutoOpenLootMenuSink();
			if (sink)
			{
				mm->BSTEventSource<MenuOpenCloseEvent>::AddEventSink(sink);
			}
		}
	}
};


class HasActivateChoiceVisitor : public PerkEntryVisitor
{
public:
	HasActivateChoiceVisitor(Actor *a_actor, TESObjectREFR *a_target)
	{
		m_actor = a_actor;
		m_target = a_target;
		m_result = false;
	}

	virtual UInt32 Visit(BGSPerkEntry *perkEntry) override
	{
		if (perkEntry->CanProcess(2, &m_actor))
		{
			BGSEntryPointPerkEntry *entryPoint = (BGSEntryPointPerkEntry *)perkEntry;
			if (entryPoint->functionData)
			{
				BGSEntryPointFunctionDataActivateChoice *activateChoice = (BGSEntryPointFunctionDataActivateChoice*)entryPoint->functionData;
				BGSPerk *perk = entryPoint->perk;

				// Ignora o perk AO_AnimPerk do Immersive Interactions (LE) (0x000802)
				// que interceta Activate quando a arma esta guardada e bloqueava o QuickLoot.
				if (perk)
				{
					static bool s_iiChecked = false;
					static UInt8 s_iiModIdx = 0xFF;
					if (!s_iiChecked)
					{
						s_iiChecked = true;
						TESDataHandler *dh = TESDataHandler::GetSingleton();
						s_iiModIdx = dh ? dh->GetModIndex("ImmersiveInteractions.esp") : 0xFF;
					}
					if (s_iiModIdx != 0xFF && (perk->formID >> 24) == s_iiModIdx && (perk->formID & 0x00FFFFFF) == 0x000802)
						return 1;
				}

				if ((activateChoice->flags & BGSEntryPointFunctionDataActivateChoice::kFlag_RunImmediately) == 0)
				{
					enum {
						VampireFeed = 0x0CF02C,
						Cannibalism = 0x0EE5C3
					};

					switch (perk->formID)
					{
					case VampireFeed:
					case Cannibalism:
						break;
					default:
						m_result = true;
					}
				}
				if ((activateChoice->flags & BGSEntryPointFunctionDataActivateChoice::kFlag_ReplaceDefault) != 0)
				{
					m_result = true;
				}
			}
		}

		return 1;
	}

	bool GetResult() const
	{
		return m_result;
	}

protected:
	Actor			* m_actor;
	TESObjectREFR	* m_target;
	bool			m_result;
};


class DelayedUpdater : public TaskDelegate
{
public:
	virtual void Run() override
	{
		LootMenu *lootMenu = LootMenu::GetSingleton();
		if (lootMenu)
		{
			lootMenu->Update();
		}
	}
	virtual void Dispose() override
	{
	}

	static void Register()
	{
		static DelayedUpdater singleton;

		const SKSEPlugin *plugin = SKSEPlugin::GetSingleton();
		const SKSETaskInterface *task = plugin->GetInterface<SKSETaskInterface>();
		
		task->AddTask(&singleton);
	}
};


//========================================================
// constructor & destructor
//========================================================

LootMenu::LootMenu() : m_targetRef(nullptr), m_containerRef(nullptr), m_owner(nullptr), m_items(), m_selectedIndex(-1),
	m_bNowTaking(false), m_bOpenAnim(false), m_bUpdateRequest(false), m_bDisabled(false), m_mcRoot(nullptr), m_visual(Settings::iVisual)
{
	// visual 0 = Redesigned (padrao), 1 = QuickLootIE original; sCustomSwf permite outros SWFs
	std::string customName;
	const char *swfPath = (m_visual == 1) ? "LootMenuIE" : "LootMenuRedesigned";
	if (Settings::sCustomSwf[0])
	{
		customName = Settings::sCustomSwf;
		// remove extensao .swf se o utilizador a escreveu
		if (customName.size() > 4 && _stricmp(customName.c_str() + customName.size() - 4, ".swf") == 0)
			customName.resize(customName.size() - 4);
		std::string fullPath = "Data\\Interface\\" + customName + ".swf";
		if (GetFileAttributesA(fullPath.c_str()) != INVALID_FILE_ATTRIBUTES)
			swfPath = customName.c_str();
		else
			_MESSAGE("AVISO: sCustomSwf '%s' nao encontrado; a usar '%s'", fullPath.c_str(), swfPath);
	}

	_MESSAGE("LootMenu::LootMenu()");

	if (LoadMovie(swfPath, GFxMovieView::SM_ShowAll, 0.0f))
	{
		_MESSAGE("  loaded Inteface/%s.swf successfully", swfPath);

		menuDepth = 2;			// set this lower than that of Fader Menu (3)
		flags = kType_DoNotDeleteOnClose | kType_DoNotPreventGameSave | kType_Unk10000;
		m_mcRoot = "_root.lootMenu";

		m_items.reserve(128);
	}

	_MESSAGE("");
}


LootMenu::~LootMenu()
{
	_MESSAGE("LootMenu::~LootMenu()");

	Clear();

	_MESSAGE("");
}


bool LootMenu::Install()
{
	_MESSAGE("LootMenu::Install()");

	MenuManager *mm = MenuManager::GetSingleton();
	if (!mm)
		return false;

	mm->Register("Better Looting Menu", []() -> IMenu * {
		return new LootMenu();
	});

	AutoOpenLootMenuSink::Register();

	_MESSAGE("  LootMenu has been Installed\n");
	
	return true;
}


bool LootMenu::SendRequestStart()
{
	if (ms_pSingleton)
		return false;

	MenuManager *mm = MenuManager::GetSingleton();
	UIStringHolder *holder = UIStringHolder::GetSingleton();
	if (mm->IsMenuOpen(holder->mainMenu))
		return false;

	UIManager *ui = UIManager::GetSingleton();
	ui->AddMessage("Better Looting Menu", UIMessage::kMessage_Open, nullptr);
	return true;
}


bool LootMenu::SendRequestStop()
{
	if (!ms_pSingleton)
		return false;

	UIManager *ui = UIManager::GetSingleton();
	ui->AddMessage("Better Looting Menu", UIMessage::kMessage_Close, nullptr);
	return true;
}


//===================================================
//
//===================================================

UInt32 LootMenu::ProcessMessage(UIMessage *message)
{
	UInt32 result = 2;

	if (message->type == UIMessage::kMessage_Open)
	{
		_MESSAGE("OPEN MESSAGE RECEIVED: (name=%s, view=%p)", message->name.c_str(), view);
		OnMenuOpen();
		_MESSAGE("");
	}
	else if (message->type == UIMessage::kMessage_Close)
	{
		_MESSAGE("CLOSE MESSAGE RECEIVED: (name=%s)", message->name.c_str());
		OnMenuClose();
		_MESSAGE("");
	}
	else if (message->type == UIMessage::kMessage_Scaleform)
	{
		if (view && view->GetVisible() && message->data)
		{
			BSUIScaleformData *scaleformData = (BSUIScaleformData *)message->data;
			GFxEvent *event = scaleformData->event;

			if (event->type == GFxEvent::MouseWheel)
			{
				GFxMouseEvent *mouse = (GFxMouseEvent *)event;
				if (mouse->scrollDelta > 0)
					SetIndex(-1);
				else if (mouse->scrollDelta < 0)
					SetIndex(1);
			}
			else if (event->type == GFxEvent::KeyDown)
			{
				GFxKeyEvent *key = (GFxKeyEvent *)event;
				if (key->keyCode == GFxKey::Up)
					SetIndex(-1);
				else if (key->keyCode == GFxKey::Down)
					SetIndex(1);
			}
			else if (event->type == GFxEvent::CharEvent)
			{
				GFxCharEvent *charEvent = (GFxCharEvent *)event;
				_MESSAGE("wchar = %p", charEvent->wcharCode);
			}
		}
	}

	return result;
}


void LootMenu::Setup()
{
	if (view)
		QueueUITask(&LootMenu::UI_Init);
}


void LootMenu::RequestVisualReload()
{
	// A troca e feita em OnMenuOpen, na proxima vez que o menu abrir.
	_MESSAGE("Visual alterado para %d: o menu sera recriado na proxima abertura", Settings::iVisual);
}


void LootMenu::OnMenuOpen()
{
	// O SWF so e lido quando o menu e criado. Se o visual mudou no MCM, tira-se a marca
	// que impede o jogo de apagar o menu e fecha-se: na proxima abertura cria-se um novo.
	if (m_visual != Settings::iVisual)
	{
		_MESSAGE("  visual alterado (%d -> %d): a recriar o menu", m_visual, Settings::iVisual);
		flags &= ~kType_DoNotDeleteOnClose;
		UIManager::GetSingleton()->AddMessage("Better Looting Menu", UIMessage::kMessage_Close, nullptr);
		return;
	}

	if (view)
	{
		BSSpinLockGuard guard(ms_lock);

		_MESSAGE("  registering MenuEventHandler...");
		MenuControls *controls = MenuControls::GetSingleton();
		controls->RegisterHandler(this);

		_MESSAGE("  registering skse crosshair event...");
		const SKSEPlugin *plugin = SKSEPlugin::GetSingleton();
		const SKSEMessagingInterface *mes = plugin->GetInterface(SKSEMessagingInterface::Version_1);
		BSTEventSource<SKSECrosshairRefEvent> *source = mes->GetEventDispatcher<SKSECrosshairRefEvent>();
		source->AddEventSink(this);

		Setup();

		ms_pSingleton = this;

		_MESSAGE("  LootMenu is opened successfully.");
	}
}


void LootMenu::OnMenuClose()
{
	if (ms_pSingleton)
	{
		BSSpinLockGuard guard(ms_lock);

		ms_pSingleton = nullptr;

		Clear();
		view->SetVisible(false);

		_MESSAGE("  unregistering MenuEventHandler");
		MenuControls *controls = MenuControls::GetSingleton();
		controls->RemoveHandler(this);

		_MESSAGE("  unregistering skse crosshair event");
		const SKSEPlugin *plugin = SKSEPlugin::GetSingleton();
		const SKSEMessagingInterface *mes = plugin->GetInterface(SKSEMessagingInterface::Version_1);
		BSTEventSource<SKSECrosshairRefEvent> *source = mes->GetEventDispatcher<SKSECrosshairRefEvent>();
		source->RemoveEventSink(this);

		_MESSAGE("  LootMenu is closed successfully.");
	}

	AutoOpenLootMenuSink::Register();
}


//===================================================
// input
//===================================================

bool LootMenu::CanProcess(InputEvent *evn)
{
	if (!IsVisible())
		return false;

	if (evn->eventType != InputEvent::kEventType_Button)
		return false;

	// modo passivo: so a roda do rato (se seleciona o menu); o resto e do jogo
	if (!IsInteractive())
	{
		return WheelEngages() && evn->deviceType == BSInputDevice::kType_Mouse &&
			(static_cast<ButtonEvent *>(evn)->keyMask == KeyCode::Mouse_WheelDown || static_cast<ButtonEvent *>(evn)->keyMask == KeyCode::Mouse_WheelUp);
	}

	ButtonEvent *button = static_cast<ButtonEvent *>(evn);
	if (evn->deviceType == BSInputDevice::kType_Gamepad)
	{
		return (button->keyMask == KeyCode::Gamepad_Up || button->keyMask == KeyCode::Gamepad_Down);
	}
	else if (evn->deviceType == BSInputDevice::kType_Mouse)
	{
		return (button->keyMask == KeyCode::Mouse_WheelDown || button->keyMask == KeyCode::Mouse_WheelUp);
	}
	else if (evn->deviceType == BSInputDevice::kType_Keyboard)
	{
		InputStringHolder *holder = InputStringHolder::GetSingleton();
		return (evn->GetControlID() == holder->zoomIn || evn->GetControlID() == holder->zoomOut);
	}

	return false;
}


bool LootMenu::ProcessButton(ButtonEvent *evn)
{
	if (!evn->IsDown())
		return true;

	// primeiro movimento da roda no modo passivo: seleciona o menu (sem mover a lista)
	if (!IsInteractive())
	{
		if (WheelEngages())
			Engage();
		return true;
	}

	if (evn->deviceType == BSInputDevice::kType_Gamepad)
	{
		if (evn->keyMask == KeyCode::Gamepad_Up)
			SetIndex(-1);
		else if (evn->keyMask == KeyCode::Gamepad_Down)
			SetIndex(1);
	}
	else if (evn->deviceType == BSInputDevice::kType_Mouse)
	{
		if (evn->keyMask == KeyCode::Mouse_WheelUp)
			SetIndex(-1);
		else if (evn->keyMask == KeyCode::Mouse_WheelDown)
			SetIndex(1);
	}
	else if (evn->deviceType == BSInputDevice::kType_Keyboard)
	{
		InputStringHolder *holder = InputStringHolder::GetSingleton();
		if (evn->GetControlID() == holder->zoomIn)
			SetIndex(-1);
		else if (evn->GetControlID() == holder->zoomOut)
			SetIndex(1);
	}

	return true;
}

//===================================================
// event handlers
//===================================================

EventResult LootMenu::ReceiveEvent(TESContainerChangedEvent *evn, BSTEventSource<TESContainerChangedEvent> *src)
{
	BSSpinLockGuard guard(ms_lock);

	if (m_containerRef && !m_bNowTaking)
	{
		FormID containerFormID = m_containerRef->formID;
		if (evn->from == containerFormID || evn->to == containerFormID)
		{
			if (m_bUpdateRequest == false)
			{
				_MESSAGE("CONTAINER HAS BEEN UPDATED WITHOUT QUICK LOOTING");
				_MESSAGE("    %p %s\n", containerFormID, m_containerRef->GetReferenceName());
			}

			MenuManager *mm = MenuManager::GetSingleton();
			if (mm->numPauseGame > 0)
			{
				// 現在ゲーム停止中なら、更新予約をする
				// 最後のポーズメニューが閉じた時に、まとめて更新する。
				m_bUpdateRequest = true;
			}
			else
			{
				// 直ちに更新する
				//Update();
				DelayedUpdater::Register();
			}
		}
	}

	return kEvent_Continue;
}

EventResult LootMenu::ReceiveEvent(MenuOpenCloseEvent *evn, BSTEventSource<MenuOpenCloseEvent> *src)
{
	BSSpinLockGuard guard(ms_lock);

	if (IsOpen())
	{
		UIStringHolder *holder = UIStringHolder::GetSingleton();
		MenuManager *mm = MenuManager::GetSingleton();

		if (evn->opening)
		{
			IMenu *menu = mm->GetMenu(evn->menuName);
			if (menu)
			{
				if ((menu->flags & kType_StopCrosshairUpdate) != 0)
				{
					// DialogueMenu, CraftingMenu
					Close();
				}
				else if ((menu->flags & kType_PauseGame) != 0)
				{
					view->SetVisible(false);
				}
			}
		}
		else	// close
		{
			if (mm->numPauseGame == 0 && view->GetVisible() == false)
			{
				view->SetVisible(true);

				if (m_bUpdateRequest && m_containerRef)
				{
					_MESSAGE("UPDATING CONTAINER");
					_MESSAGE("    %p %s", m_containerRef->formID, m_containerRef->GetReferenceName());

					//Update();
					DelayedUpdater::Register();
					_MESSAGE("");
				}
			}

			if (evn->menuName == holder->containerMenu)
			{
				m_bOpenAnim = false;
			}
		}
	}

	return kEvent_Continue;
}


EventResult LootMenu::ReceiveEvent(SKSECrosshairRefEvent *evn, BSTEventSource<SKSECrosshairRefEvent> *src)
{
	const bool canOpen = evn->crosshairRef && CanOpen(evn->crosshairRef);

	if (Settings::bHLDebug)
		_MESSAGE("Mira: alvo %08X, pode abrir=%d, aberto=%d, visivel=%d",
			evn->crosshairRef ? evn->crosshairRef->formID : 0, canOpen ? 1 : 0, IsOpen() ? 1 : 0, IsVisible() ? 1 : 0);

	if (canOpen)
	{
		Open(evn->crosshairRef);
	}
	else if (IsOpen())
	{
		// a mira saiu para o vazio (um movimento pequeno do rato): a janela fica enquanto o jogador estiver perto do alvo.
		// Se a mira passou para outra coisa (porta, NPC, outro objeto que nao abre) fecha, para o E voltar ao normal.
		if (Settings::bKeepOpenNear && !evn->crosshairRef && IsNearTarget())
		{
			if (Settings::bHLDebug)
				_MESSAGE("Mira: sem alvo, mas o jogador esta perto; a janela fica");
		}
		else
		{
			Close();
		}
	}

	return kEvent_Continue;
}


//===================================================
//
//===================================================

bool LootMenu::CanOpen(TESObjectREFR *a_ref)
{
	if (!ms_pSingleton || ms_pSingleton->m_bDisabled)
		return false;

	if (!a_ref || !a_ref->baseForm)
		return false;

	MenuManager *mm = MenuManager::GetSingleton();
	if (mm && mm->numPauseGame + mm->numStopCrosshairUpdate > 0)
		return false;

	InputMappingManager *mapping = InputMappingManager::GetSingleton();
	if (!mapping || !mapping->IsMovementControlsEnabled())
		return false;

	// player is grabbing / in favor state / in killmove
	if (g_thePlayer->GetGrabbedRef() || g_thePlayer->GetActorInFavorState() || g_thePlayer->IsInKillMove())
		return false;

	// in combat
	if (Settings::bDisableInCombat && g_thePlayer->IsInCombat())
		return false;

	// theft
	if (Settings::bDisableTheft && a_ref->IsOffLimits())
		return false;


	TESObjectREFR *containerRef = nullptr;
	TESForm *baseForm = a_ref->baseForm;

	if (baseForm->Is(FormType::Activator))
	{
		RefHandle refHandle;
		if (a_ref->extraData.GetAshPileRefHandle(refHandle) && refHandle != g_invalidRefHandle)
		{
			TESObjectREFRPtr refPtr;
			if (TESObjectREFR::LookupByHandle(refHandle, refPtr))
				containerRef = refPtr;
		}
	}
	else  if (baseForm->Is(FormType::Container))
	{
		if (!a_ref->IsLocked())
			containerRef = a_ref;
	}
	else if (baseForm->Is(FormType::NPC))
	{
		if (a_ref->IsDead(true))
			containerRef = a_ref;
		else if (!Settings::bDisablePickpocketing && g_thePlayer->IsSneaking())
			containerRef = a_ref;
	}
	if (!containerRef)
		return false;

	UInt32 numItems = containerRef->GetNumItems(false, false);

	// empty container
	if (Settings::bDisableIfEmpty && numItems == 0)
		return false;

	// container with meny item
	if (Settings::iItemLimit > 0 && numItems >= Settings::iItemLimit)
		return false;

	//// do not open it which is replaced activate label.
	//if (containerRef)
	//{
	//	BSString label;
	//	BGSEntryPointPerkEntry::Calculate(BGSEntryPointPerkEntry::kEntryPoint_Set_Activate_Label, g_thePlayer, a_ref, &label);
	//	if (label.GetLength() > 0)
	//		return false;
	//}

	// do not open it which has any activate choice or replaced default.
	if (g_thePlayer->CanProcessEntryPointPerkEntry(BGSEntryPointPerkEntry::kEntryPoint_Activate))
	{
		HasActivateChoiceVisitor visitor(g_thePlayer, a_ref);
		g_thePlayer->VisitEntryPointPerkEntries(BGSEntryPointPerkEntry::kEntryPoint_Activate, visitor);
		if (visitor.GetResult())
			return false;
	}

	return true;
}


bool LootMenu::IsOpen() const
{
	BSSpinLockGuard guard(ms_lock);

	return m_containerRef != nullptr;
}


bool LootMenu::IsVisible() const
{
	BSSpinLockGuard guard(ms_lock);

	return (m_containerRef && view && view->GetVisible());
}


bool LootMenu::Open(TESObjectREFR *a_ref)
{
	BSSpinLockGuard guard(ms_lock);

	// o mesmo alvo outra vez (a mira saiu e voltou): so volta a mostrar, sem perder a posicao nem a selecao do menu
	if (IsOpen() && m_targetRef == a_ref)
	{
		view->SetVisible(true);
		InvokeScaleform_SetIndex();
		return true;
	}

	m_engaged = false;

	if (IsOpen())	// is another container already opened ?
	{
		if (m_containerRef->IsNot(FormType::Character))
			PlayAnimationClose();
	}
	else
	{
		MenuManager *mm = MenuManager::GetSingleton();
		mm->BSTEventSource<MenuOpenCloseEvent>::AddEventSink(this);
		g_containerChangedEventSource.AddEventSink(this);
	}

	m_targetRef = a_ref;
	m_containerRef = a_ref;

	if (m_targetRef->baseForm->Is(FormType::Activator))		// is target a ash pile ?
	{
		RefHandle refHandle;
		if (m_targetRef->extraData.GetAshPileRefHandle(refHandle) && refHandle != g_invalidRefHandle)
		{
			TESObjectREFRPtr refPtr;
			if (TESObjectREFR::LookupByHandle(refHandle, refPtr))
				m_containerRef = refPtr;
		}
	}

	m_selectedIndex = 0;
	
	Update();
	view->SetVisible(true);

	return true;
}

bool LootMenu::IsInteractive() const
{
	return IsVisible() && (Settings::iLootMode != 1 || m_engaged);
}


bool LootMenu::WheelEngages() const
{
	return IsVisible() && Settings::iLootMode == 1 && !m_engaged && Settings::bEngageByScroll && !BTPS::OwnsWheel();
}


void LootMenu::Engage()
{
	{
		BSSpinLockGuard guard(ms_lock);

		if (!IsVisible() || m_engaged)
			return;

		m_engaged = true;
	}

	InvokeScaleform_ButtonBar();
}


bool LootMenu::IsNearTarget() const
{
	if (!m_targetRef || !g_thePlayer)
		return false;

	const float dx = m_targetRef->pos.x - g_thePlayer->pos.x;
	const float dy = m_targetRef->pos.y - g_thePlayer->pos.y;
	const float dz = m_targetRef->pos.z - g_thePlayer->pos.z;
	const float limit = (float)Settings::iKeepOpenDistance;
	return (dx * dx + dy * dy + dz * dz) <= limit * limit;
}


// Aberta, com a mira fora de qualquer alvo e o jogador longe do alvo: fecha (chamado 10 vezes por segundo).
void LootMenu::CheckProximity()
{
	if (!Settings::bKeepOpenNear || !IsOpen())
		return;

	BSSpinLockGuard guard(ms_lock);

	if (!m_targetRef)
		return;

	CrosshairRefHandleHolder *holder = CrosshairRefHandleHolder::GetSingleton();
	if (holder && holder->CrosshairRefHandle() != g_invalidRefHandle)
		return;		// ha um alvo na mira: os eventos da mira decidem

	if (!IsNearTarget())
		Close();
}


// A janela pode ficar aberta mas escondida (por exemplo depois de um menu do jogo) sem que a mira mude, e como o
// jogo so avisa quando o alvo muda, so voltava ao afastar-se. Aqui volta a mostra-la, so se a mira continua no
// mesmo alvo e nao ha nenhum menu a pausar o jogo.
void LootMenu::HealVisibility()
{
	MenuManager *mm = MenuManager::GetSingleton();
	if (!mm || mm->numPauseGame > 0 || mm->numStopCrosshairUpdate > 0)
		return;

	CrosshairRefHandleHolder *holder = CrosshairRefHandleHolder::GetSingleton();
	TESObjectREFR *current = nullptr;
	TESObjectREFRPtr refPtr;
	if (holder)
	{
		const RefHandle handle = holder->CrosshairRefHandle();
		if (handle != g_invalidRefHandle && TESObjectREFR::LookupByHandle(handle, refPtr))
			current = refPtr;
	}

	// Caso 1: a janela fechou (ou nunca abriu), mas a mira esta sobre um alvo valido -> reabrir
	bool needOpen = false;
	{
		BSSpinLockGuard guard(ms_lock);
		if (!m_containerRef || !m_targetRef)
			needOpen = (current && CanOpen(current));
	}
	if (needOpen)
	{
		Open(current);
		if (Settings::bHLDebug)
			_MESSAGE("Mira: janela fechada com mira em %08X; a reabrir", current->formID);
		return;
	}

	// Caso 2: a janela esta aberta mas escondida -> voltar a mostrar se a mira estiver no alvo ou se estiver perto
	BSSpinLockGuard guard(ms_lock);
	if (!m_containerRef || !m_targetRef || !view || view->GetVisible())
		return;

	const bool aimingTarget = (current && current == m_targetRef);
	const bool nearTarget = (Settings::bKeepOpenNear && !current && IsNearTarget());
	if (!aimingTarget && !nearTarget)
		return;

	view->SetVisible(true);
	InvokeScaleform_SetIndex();

	if (Settings::bHLDebug)
		_MESSAGE("Mira: janela escondida (%s) no alvo %08X; voltou a mostrar",
			aimingTarget ? "mira" : "perto", m_targetRef->formID);
}


void LootMenu::Close()
{
	if (!IsOpen())
		return;

	BSSpinLockGuard guard(ms_lock);

	m_engaged = false;

	if (m_containerRef->IsNot(FormType::Character))
		PlayAnimationClose();

	StopIIAnim();
	Clear();

	InvokeScaleform_Close();
	view->SetVisible(false);
}


static bool IsValidItem(TESForm *item)
{
	if (!item)
		return false;

	if (item->Is(FormType::LeveledItem))
		return false;

	if (item->Is(FormType::Light))
	{
		TESObjectLIGH *light = static_cast<TESObjectLIGH *>(item);
		if (!light->CanBeCarried())
			return false;
	}
	else
	{
		if (!item->IsPlayable())
			return false;
	}

	TESFullName *fullName = DYNAMIC_CAST<TESFullName*>(item);
	if (!fullName)
		return false;

	const char *name = fullName->GetFullName();
	if (!name || !name[0])
		return false;

	return true;
}


void LootMenu::Update()
{
	BSSpinLockGuard guard(ms_lock);

	if (!IsOpen() || m_bDisabled)
		return;

	// clear all item info before update
	m_items.clear();

	UInt32 numItems = m_containerRef->GetNumItems(false, false);
	if (numItems > m_items.capacity())
	{
		m_items.reserve(numItems);
	}

	// set owner
	m_owner = nullptr;
	if (m_containerRef->IsNot(FormType::Character))
	{
		m_owner = m_containerRef->GetOwner();
	}
	

	//===================================
	// default items
	//===================================
	BSTHashMap<TESForm *, SInt32> itemMap;

	TESContainer *container = m_containerRef->GetContainer();
	TESContainer::Entry *entry = nullptr;
	UInt32 index = 0;
	while (container && container->GetContainerItemAt(index++, entry))
	{
		if (!entry)
			continue;

		if (!IsValidItem(entry->form))
			continue;

		itemMap.SetAt(entry->form, entry->count);
	}


	//================================
	// changes
	//================================
	ExtraContainerChanges *exChanges = m_containerRef->extraData.GetExtraData<ExtraContainerChanges>();
	InventoryChanges *changes = (exChanges) ? exChanges->changes : nullptr;
	if (!changes)
	{
		_MESSAGE("FORCES CONTAINER TO SPAWN");
		_MESSAGE("  %p [%s]\n", m_containerRef->formID, m_containerRef->GetReferenceName());
		
		changes = new InventoryChanges(m_containerRef);
		m_containerRef->extraData.SetInventoryChanges(changes);
		changes->InitContainer();
	}
	
	if (changes->entryList)
	{
		for (InventoryEntryData *pEntry : *changes->entryList)
		{
			if (!pEntry)
				continue;

			TESForm *item = pEntry->baseForm;
			if (!IsValidItem(item))
				continue;

			SInt32 totalCount = pEntry->GetCount();
			SInt32 baseCount = 0;
			if (itemMap.GetAt(item, baseCount))
			{
				if (baseCount < 0)			// this entry is already processed. skip.
					continue;

				if (!item->IsGold())		// gold is special case.
					totalCount += baseCount;
			}
			itemMap.SetAt(item, -1);		// mark as processed.

			if (totalCount <= 0)
				continue;
			
			InventoryEntryData *defaultEntry = nullptr;
			if (!item->IsGold() && pEntry->extraList)
			{
				for (BaseExtraList *extraList : *pEntry->extraList)
				{
					if (!extraList)
						continue;

					int count = extraList->GetItemCount();
					if (count <= 0)
					{
						totalCount += count;
						continue;
					}
					totalCount -= count;

					InventoryEntryData *pNewEntry = nullptr;
					if (extraList->HasType<ExtraTextDisplayData>() || extraList->HasType<ExtraHealth>())
					{
						pNewEntry = new InventoryEntryData(item, count);
						pNewEntry->AddEntryList(extraList);
					}
					else if (extraList->HasType<ExtraOwnership>())
					{
						pNewEntry = new InventoryEntryData(item, count);
						pNewEntry->AddEntryList(extraList);
					}
					else
					{
						if (!defaultEntry)
							defaultEntry = new InventoryEntryData(item, 0);

						defaultEntry->AddEntryList(extraList);
						defaultEntry->countDelta += count;
					}

					if (pNewEntry)
					{
						m_items.emplace_back(pNewEntry, m_owner);
					}
				}
			}

			if (totalCount > 0)	// rest
			{
				if (!defaultEntry)
					defaultEntry = new InventoryEntryData(item, 0);
				
				defaultEntry->countDelta += totalCount;
			}

			if (defaultEntry)
			{
				m_items.emplace_back(defaultEntry, m_owner);
			}
		}
	}

	//================================
	// default items that were not processed
	//================================
	for (auto &node : itemMap)
	{
		if (node.value <= 0)
			continue;

		if (!IsValidItem(node.key))
			continue;

		InventoryEntryData *entry = new InventoryEntryData(node.key, node.value);
		m_items.emplace_back(entry, m_owner);
	}

	//================================
	// dropped items
	//================================
	ExtraDroppedItemList *exDroppedItemList = m_containerRef->extraData.GetExtraData<ExtraDroppedItemList>();
	if (exDroppedItemList)
	{
		for (RefHandle handle : exDroppedItemList->handles)
		{
			if (handle == g_invalidRefHandle)
				continue;

			TESObjectREFRPtr refPtr;
			if (!TESObjectREFR::LookupByHandle(handle, refPtr))
				continue;

			if (!IsValidItem(refPtr->baseForm))
				continue;

			InventoryEntryData *entry = new InventoryEntryData(refPtr->baseForm, 1);
			entry->AddEntryList(&refPtr->extraData);
			m_items.emplace_back(entry, m_owner);
		}
	}


	if (!m_items.empty())
	{
		Sort();
	}

	InvokeScaleform_Open();

	m_bUpdateRequest = false;
}


void LootMenu::Sort()
{
	//std::sort(m_items.begin(), m_items.end());

	qsort(&m_items[0], m_items.size(), sizeof(ItemData), [](const void *pA, const void *pB) -> int {
		const ItemData &a = *(const ItemData *)pA;
		const ItemData &b = *(const ItemData *)pB;

		if (a.pEntry == b.pEntry)
			return 0;
		return ItemSortLess(a, b) ? -1 : 1;
	});
}


void LootMenu::SetIndex(SInt32 index)
{
	BSSpinLockGuard guard(ms_lock);

	if (IsOpen())
	{
		const int tail = m_items.size() - 1;
		m_selectedIndex += index;
		if (m_selectedIndex > tail)
			m_selectedIndex = tail;
		else if (m_selectedIndex < 0)
			m_selectedIndex = 0;

		InvokeScaleform_SetIndex();
	}
}



// =====================================================================
// Integracao de animacoes com Immersive Interactions (LE)
// =====================================================================
namespace
{
	struct IIPendingLoot
	{
		bool  active;
		bool  all;
		bool  single;
		DWORD execMs;
		IIPendingLoot() : active(false), all(false), single(false), execMs(0) {}
	};

	bool          s_iiResolved = false;
	UInt8         s_iiModIdx = 0xFF;
	TESGlobal    *s_iiDogUp = nullptr;
	bool          s_iiAnimActive = false;
	DWORD         s_iiLastTriggerMs = 0;
	DWORD         s_iiAnimStopMs = 0;
	IIPendingLoot s_iiPendingLoot;

	static void ResolveII()
	{
		if (s_iiResolved)
			return;
		s_iiResolved = true;
		TESDataHandler *dh = TESDataHandler::GetSingleton();
		s_iiModIdx = dh ? dh->GetModIndex("ImmersiveInteractions.esp") : 0xFF;
		if (s_iiModIdx != 0xFF)
		{
			TESForm *g = TESForm::LookupByID(((UInt32)s_iiModIdx << 24) | 0x00AA13);
			s_iiDogUp = g ? DYNAMIC_CAST<TESGlobal *>(g) : nullptr;
		}
	}

	static bool ShouldPlayIIAnim()
	{
		ResolveII();
		if (s_iiModIdx == 0xFF || !g_thePlayer)
			return false;
		if (g_thePlayer->IsWeaponDrawn())
			return false;
		if (g_thePlayer->IsInCombat())
			return false;
		return true;
	}

	static bool IsMoveKeyDown()
	{
		return (GetAsyncKeyState('W') & 0x8000) != 0 ||
			   (GetAsyncKeyState('A') & 0x8000) != 0 ||
			   (GetAsyncKeyState('S') & 0x8000) != 0 ||
			   (GetAsyncKeyState('D') & 0x8000) != 0;
	}

	static void TriggerIILootAnim(TESObjectREFR *target)
	{
		if (!g_thePlayer || !target)
			return;

		const DWORD now = GetTickCount();
		if (s_iiDogUp)
		{
			const float dz = (target->pos.z - g_thePlayer->pos.z) / 100.0f;
			s_iiDogUp->value = (dz > 1.2f) ? 6.0f : 0.0f;
		}

		// Primeiro clique inicia AO_IdleTake; cliques rapidos estendem a sessao e repetem com cooldown seguro
		if (!s_iiAnimActive || (now - s_iiLastTriggerMs) >= 420)
		{
			static BSFixedString s_evTake("AO_IdleTake");
			static_cast<IAnimationGraphManagerHolder *>(g_thePlayer)->SendAnimationEvent(s_evTake);
			s_iiLastTriggerMs = now;
		}

		s_iiAnimActive = true;
		s_iiAnimStopMs = now + 700;
	}

}

static void StopIIAnim()
{
	s_iiPendingLoot.active = false;
	if (!s_iiAnimActive)
		return;
	s_iiAnimActive = false;
	if (s_iiDogUp)
		s_iiDogUp->value = 0.0f;
	if (g_thePlayer)
	{
		static BSFixedString s_evStop("OffsetStop");
		static_cast<IAnimationGraphManagerHolder *>(g_thePlayer)->SendAnimationEvent(s_evStop);
	}
}

void LootMenu::TickIIAnim()
{
	const DWORD now = GetTickCount();

	if (s_iiAnimActive && (!IsOpen() || IsMoveKeyDown()))
	{
		StopIIAnim();
		return;
	}

	if (s_iiPendingLoot.active && now >= s_iiPendingLoot.execMs)
	{
		const bool all = s_iiPendingLoot.all;
		const bool single = s_iiPendingLoot.single;
		s_iiPendingLoot.active = false;
		TakeItemImmediate(all, single);
	}

	if (s_iiAnimActive && now >= s_iiAnimStopMs)
	{
		StopIIAnim();
	}
}

void LootMenu::TakeItem(bool a_all, bool a_single)
{
	if (!IsOpen())
		return;

	if (ShouldPlayIIAnim())
	{
		TriggerIILootAnim(m_containerRef);
		s_iiPendingLoot.active = true;
		s_iiPendingLoot.all = a_all;
		s_iiPendingLoot.single = a_single;
		s_iiPendingLoot.execMs = GetTickCount() + 280;	// sincroniza sumico do item com a mao
		return;
	}

	TakeItemImmediate(a_all, a_single);
}

void LootMenu::TakeItemImmediate(bool a_all, bool a_single)
{
	BSSpinLockGuard guard(ms_lock);

	if (!IsOpen())
		return;

	if (m_selectedIndex < 0 || m_items.size() <= m_selectedIndex)
		return;

	m_bNowTaking = true;

	// um cadaver de que se pegou algo conta como revistado (deixa de ser realcado)
	Highlight::MarkSearched(m_containerRef);

	auto it = m_items.begin() + m_selectedIndex;
	InventoryEntryData *item = it->pEntry;
	
	bool bTakeSingle = false;

	BaseExtraList *extraData = nullptr;
	if (item->extraList && !item->extraList->empty())
		extraData = item->extraList->front();

	if (extraData && extraData->HasType<ExtraItemDropper>())
	{
		// picks up the weapons that dropped on the ground. 

		TESObjectREFR* refItem = (TESObjectREFR*)((UInt32)extraData - 0x48);
		g_thePlayer->PickUpItem(refItem, 1, false, true);
	}
	else
	{
		UInt32 lootMode = TESObjectREFR::kRemoveType_Take;			// take
		UInt32 numItems = item->countDelta;

		if (m_containerRef->IsDead(false))		// dead body
		{
			g_thePlayer->PlayPickupEvent(item->baseForm, m_owner, m_containerRef, 6);
		}
		else									// container
		{
			g_thePlayer->PlayPickupEvent(item->baseForm, m_owner, m_containerRef, 5);

			if (it->IsStolen() || m_containerRef->IsOffLimits())
				lootMode = TESObjectREFR::kRemoveType_Steal;		// steal
			
			if (!m_bOpenAnim)
			{
				SendChestLootedEvent();
			}
		}

		if (!a_all && a_single && numItems > 1)
		{
			bTakeSingle = true;
			numItems = 1;
		}
		
		RefHandle handle = 0;
		m_containerRef->RemoveItem(&handle, item->baseForm, numItems, lootMode, extraData, g_thePlayer, 0, 0);

		// remove arrow projectile 3D.
		static_cast<TESBoundObject*>(item->baseForm)->OnRemovedFrom(m_containerRef);

		if (m_containerRef->Is(FormType::Character))
		{
			Actor *actor = static_cast<Actor*>(m_containerRef);
			if (actor->processManager)
			{
				// dispel worn item enchants
				typedef void(*FnDispelWornItemEnchants)(Actor*);
				const FnDispelWornItemEnchants dispelWornItemEnchants = (FnDispelWornItemEnchants)0x00664B90;

				dispelWornItemEnchants(actor);
				actor->processManager->UpdateEquipment(actor);
			}
		}
		else
		{
			if (it->IsStolen() || m_containerRef->IsOffLimits())
			{
				_MESSAGE("SEND STEAL ALERM");
				UInt32 totalValue = item->GetValue() * numItems;
				g_thePlayer->SendStealAlerm(m_containerRef, nullptr, 0, totalValue, m_owner, true);
			}

			PlayAnimationOpen();
		}

		// plays item pickup sound
		PlaySound(item->baseForm);
	}

	m_bNowTaking = false;

	if (bTakeSingle)
	{
		Update();
		//DelayedUpdater::Register();
	}
	else
	{
		m_items.erase(it);
		InvokeScaleform_Open();
	}
}


// Usar/equipar o item selecionado: pega-o (so uma unidade; a municao pega-se inteira) e equipa-o ou usa-o.
// Livros, chaves e restantes itens so sao levados.
void LootMenu::UseSelected(int a_hand)
{
	BSSpinLockGuard guard(ms_lock);

	if (!IsOpen())
		return;

	if (m_selectedIndex < 0 || m_items.size() <= m_selectedIndex)
		return;

	TESForm *form = m_items[m_selectedIndex].pEntry->baseForm;
	if (!form)
		return;

	const FormType type = form->formType;
	const bool usable = type == FormType::Armor || type == FormType::Weapon || type == FormType::Ammo ||
		type == FormType::Potion || type == FormType::Ingredient || type == FormType::ScrollItem ||
		type == FormType::Book;

	if (!usable)
	{
		TakeItem(false, false);
		return;
	}

	// mao: so conta para armas de uma mao
	int slotId = 0;
	if (type == FormType::Weapon && a_hand != 0)
	{
		const UInt8 weaponType = static_cast<TESObjectWEAP *>(form)->type();
		const bool twoHanded = weaponType == TESObjectWEAP::GameData::kType_TwoHandSword ||
			weaponType == TESObjectWEAP::GameData::kType_TwoHandAxe ||
			weaponType == TESObjectWEAP::GameData::kType_Bow ||
			weaponType == TESObjectWEAP::GameData::kType_Bow2 ||
			weaponType == TESObjectWEAP::GameData::kType_CrossBow;
		if (!twoHanded)
			slotId = (a_hand == 1) ? Settings::iEquipSlotIdRight : Settings::iEquipSlotIdLeft;
	}

	const bool whole = (type == FormType::Ammo);
	TakeItem(false, !whole);

	Equip::EquipItem(g_thePlayer, form, slotId);
}


void LootMenu::TakeAllItems()
{
	BSSpinLockGuard guard(ms_lock);

	if (!IsOpen())
		return;

	if (Settings::bBlockTakeAllOverweight && g_thePlayer)
	{
		double addWeight = 0.0;
		for (const ItemData &d : m_items)
			addWeight += d.GetWeight() * (double)d.GetCount();
		const double curW = (double)g_thePlayer->GetCurrent(EffectSetting::Properties::kActorValue_InventoryWeight);
		const double maxW = (double)g_thePlayer->GetCurrent(EffectSetting::Properties::kActorValue_CarryWeight);
		if (curW + addWeight > maxW)
		{
			typedef void(*FnDebug_Notification)(const char *, bool, bool);
			const FnDebug_Notification notify = (FnDebug_Notification)0x008997A0;
			notify((Settings::iLanguage == 1) ? "Demasiado peso para pegar tudo." : "Too heavy to take all.", false, true);
			return;
		}
	}

	// cada TakeItem retira o primeiro item da lista; o limite evita ciclos infinitos
	size_t remaining = m_items.size();
	while (remaining-- > 0 && !m_items.empty() && IsOpen())
	{
		m_selectedIndex = 0;
		TakeItem(true);
	}
}


void LootMenu::Clear()
{
	if (m_containerRef)
	{
		MenuManager *mm = MenuManager::GetSingleton();
		mm->BSTEventSource<MenuOpenCloseEvent>::RemoveEventSink(this);
		g_containerChangedEventSource.RemoveEventSink(this);
	}

	m_targetRef = nullptr;
	m_containerRef = nullptr;
	m_owner = nullptr;
	m_selectedIndex = -1;

	m_items.clear();

	m_bNowTaking = false;
	m_bOpenAnim = false;
	m_bUpdateRequest = false;
}



//===================================================
// scaleform
//===================================================

class LootMenuUITask : public UIDelegate
{
public:
	typedef void (LootMenu::*FnUI)(GFxMovieView *);

	FnUI	m_fn;

	LootMenuUITask(FnUI fn) : m_fn(fn)
	{
	}

	TES_FORMHEAP_REDEFINE_NEW();

	void Run() override
	{
		LootMenu *lootMenu = LootMenu::GetSingleton();
		if (lootMenu)
		{
			GFxMovieView *view = lootMenu->GetMovieView();
			if (view)
				(lootMenu->*m_fn)(view);
		}
	}

	void Dispose() override
	{
		delete this;
	}
};

static void QueueUITask(void (LootMenu::*fn)(GFxMovieView *))
{
	const SKSEPlugin *plugin = SKSEPlugin::GetSingleton();
	const SKSETaskInterface *task = plugin->GetInterface(SKSETaskInterface::Version_2);
	if (task)
		task->AddUITask(new LootMenuUITask(fn));
}


bool IsUTF8(const char *str);	// UTF8.cpp


static void SetGFxString(GFxMovieView *view, GFxValue &value, const char *str)
{
	UInt32 codePage = (Settings::bForceAnsi || !IsUTF8(str)) ? CP_ACP : CP_UTF8;

	//if (codePage == CP_ACP)
	//	Settings::bForceAnsi = true;

	if (codePage == CP_UTF8)
	{
		//view->CreateString(&value, str);
		value.SetString(str);
	}
	else
	{
		// ANSI => UTF8
		const static std::size_t bufSize = 128;

		int sizeUnicode = MultiByteToWideChar(codePage, 0, str, -1, nullptr, 0);
		if (sizeUnicode >= bufSize)
		{
			// overflows loccal stack. use heap.

			// ANSI => Unicode
			wchar_t *strUnicode = static_cast<wchar_t *>(g_formHeap->Allocate(sizeof(wchar_t) * sizeUnicode, alignof(wchar_t), true));
			MultiByteToWideChar(codePage, 0, str, -1, strUnicode, sizeUnicode);

			// Unicode => UTF-8
			int sizeUTF8 = WideCharToMultiByte(CP_UTF8, 0, strUnicode, sizeUnicode, nullptr, 0, nullptr, nullptr);
			char *strUTF8 = static_cast<char *>(FormHeap_Allocate(sizeUTF8));
			WideCharToMultiByte(CP_UTF8, 0, strUnicode, sizeUnicode, strUTF8, sizeUTF8, nullptr, nullptr);

			view->CreateString(&value, strUTF8);

			FormHeap_Free(strUnicode);
			FormHeap_Free(strUTF8);
		}
		else
		{
			wchar_t strUnicode[bufSize];
			char	strUTF8[bufSize * 6];

			// ANSI => Unicode
			MultiByteToWideChar(codePage, 0, str, -1, strUnicode, bufSize);

			// Unicode => UTF-8
			WideCharToMultiByte(CP_UTF8, 0, strUnicode, sizeUnicode, strUTF8, sizeof(strUTF8), nullptr, nullptr);

			view->CreateString(&value, strUTF8);
		}
	}

	return;
}


void LootMenu::InvokeScaleform_Open()
{
	// fecha automaticamente quando fica vazio
	if (m_items.empty() && Settings::bCloseIfEmpty)
	{
		Close();
		return;
	}

	if (m_selectedIndex >= m_items.size())
		m_selectedIndex = m_items.size() - 1;
	else if (m_selectedIndex < 0)
		m_selectedIndex = 0;

	QueueUITask(&LootMenu::UI_Open);
}


void LootMenu::InvokeScaleform_Close()
{
	QueueUITask(&LootMenu::UI_Close);
}


void LootMenu::InvokeScaleform_SetIndex()
{
	QueueUITask(&LootMenu::UI_SetIndex);
}


//===================================================
// protocolo do SWF do QuickLootIE (LootMenuIE.swf)
// Tudo isto corre na thread de UI.
//===================================================

static const char kSwfRoot[] = "_root.lootMenu";

// indice do icone do botao do comando na barra de botoes (mascara XInput -> quadro do SWF)
static int GamepadArtIndex(int a_mask)
{
	switch (a_mask)
	{
	case 0x0001: return 266;	// cima
	case 0x0002: return 267;	// baixo
	case 0x0004: return 268;	// esquerda
	case 0x0008: return 269;	// direita
	case 0x0010: return 270;	// Start
	case 0x0020: return 271;	// Back
	case 0x0040: return 272;	// analogico esquerdo
	case 0x0080: return 273;	// analogico direito
	case 0x0100: return 274;	// LB
	case 0x0200: return 275;	// RB
	case 0x1000: return 276;	// A
	case 0x2000: return 277;	// B
	case 0x4000: return 278;	// X
	case 0x8000: return 279;	// Y
	case 9: return 280;			// LT
	case 10: return 281;		// RT
	}
	return -1;
}

static std::string KeyModifierPrefix(int a_mod)
{
	switch (a_mod)
	{
	case 1: return "Shift + ";
	case 2: return "Ctrl + ";
	case 3: return "Alt + ";
	}
	return "";
}

static std::string PadModifierPrefix(int a_mod)
{
	switch (a_mod)
	{
	case 0x100: return "LB + ";
	case 0x200: return "RB + ";
	case 9: return "LT + ";
	case 10: return "RT + ";
	}
	return "";
}

// IE: o SWF recebe um objecto de definicoes em init()
void LootMenu::UI_Init(GFxMovieView *a_view)
{
	BSSpinLockGuard guard(ms_lock);

	// diagnostico: o SWF foi carregado e tem o objecto esperado?
	GFxValue lootMenuObj;
	if (!a_view->GetVariable(&lootMenuObj, kSwfRoot) || !lootMenuObj.IsObject())
	{
		_MESSAGE("ERRO: _root.lootMenu nao existe no SWF carregado (SWF incompativel?)");
		return;
	}

	GFxValue version;
	if (a_view->Invoke("_root.lootMenu.getVersion", &version, nullptr, 0) && version.IsNumber())
		_MESSAGE("SWF: nivel de funcoes = %d", (int)version.GetNumber());
	else
		_MESSAGE("AVISO: o SWF nao respondeu a getVersion()");

	// definicoes da janela (BetterLooting.ini)
	double scale = 1.0;
	if (Settings::iScale >= 0)
	{
		double s = Settings::iScale;
		if (s < 25) s = 25;
		else if (s > 400) s = 400;
		scale = s * 0.01;
	}

	double maxLines = Settings::iMaxLines;
	if (maxLines < 1) maxLines = 1;
	if (maxLines > 25) maxLines = 25;

	double minLines = Settings::iMinLines;
	if (minLines < 0) minLines = 0;
	if (minLines > maxLines) minLines = maxLines;

	// ancora: 0 = esquerda/cima, 1 = centro, 2 = direita/baixo
	int ax = Settings::iAnchorX; if (ax < 0) ax = 0; if (ax > 2) ax = 2;
	int ay = Settings::iAnchorY; if (ay < 0) ay = 0; if (ay > 2) ay = 2;

	double alphaNormal = Settings::iAlphaNormal;
	if (alphaNormal < 10) alphaNormal = 10; if (alphaNormal > 100) alphaNormal = 100;
	double alphaEmpty = Settings::iAlphaEmpty;
	if (alphaEmpty < 0) alphaEmpty = 0; if (alphaEmpty > 100) alphaEmpty = 100;

	GFxValue settings;
	a_view->CreateObject(&settings);
	settings.SetMember("minLines", GFxValue(minLines));
	settings.SetMember("maxLines", GFxValue(maxLines));
	settings.SetMember("offsetX", GFxValue((double)Settings::iOffsetX));
	settings.SetMember("offsetY", GFxValue((double)Settings::iOffsetY));
	settings.SetMember("scale", GFxValue(scale));
	settings.SetMember("alphaNormal", GFxValue(alphaNormal * 0.01));
	settings.SetMember("alphaEmpty", GFxValue(alphaEmpty * 0.01));
	settings.SetMember("anchorFractionX", GFxValue(ax * 0.5));
	settings.SetMember("anchorFractionY", GFxValue(ay * 0.5));

	GFxValue infoColumns;
	a_view->CreateArray(&infoColumns);
	if (Settings::bShowValue)
		infoColumns.PushBack(GFxValue("value"));
	if (Settings::bShowWeight)
		infoColumns.PushBack(GFxValue("weight"));
	if (Settings::bShowValuePerWeight)
		infoColumns.PushBack(GFxValue("valuePerWeight"));
	settings.SetMember("infoColumns", infoColumns);

	settings.SetMember("showItemIcons", GFxValue(Settings::bShowItemIcons));

	// as listas de dados da barra de botoes e da barra de info (a barra de botoes enche em UI_Open)
	GFxValue emptyButtons;
	a_view->CreateArray(&emptyButtons);
	a_view->SetVariable("_root.lootMenu.buttonBar.dataProvider", emptyButtons);

	GFxValue emptyInfo;
	a_view->CreateArray(&emptyInfo);
	a_view->SetVariable("_root.lootMenu.infoBar.dataProvider", emptyInfo);

	GFxValue autoLeft("left");
	a_view->SetVariable("_root.lootMenu.title.autoSize", autoLeft);

	a_view->Invoke("_root.lootMenu.init", nullptr, &settings, 1);

	GFxValue hidden(false);
	a_view->SetVariable("_root.lootMenu._visible", hidden);

	_MESSAGE("UI_Init concluido");
}


// IE: cada item e um objecto com displayName, count, value, weight, stolen, iconLabel, ...
void LootMenu::UI_Open(GFxMovieView *a_view)
{
	BSSpinLockGuard guard(ms_lock);

	if (!m_targetRef || !m_containerRef)
		return;

	// titulo (mostra indicador discreto no modo passivo)
	{
		const char *rawTitle = m_targetRef->GetReferenceName();
		std::string fullTitle;
		if (Settings::iLootMode == 1 && !m_engaged)
			fullTitle = (Settings::iLanguage == 1) ? "[Passivo] " : "[Passive] ";
		fullTitle += (rawTitle ? rawTitle : "");

		GFxValue title;
		SetGFxString(a_view, title, fullTitle.c_str());
		a_view->SetVariable("_root.lootMenu.title.text", title);
	}

	// peso transportado / capacidade de carga do jogador (com cor de alerta de sobrecarga)
	{
		char weightText[48];
		const int current = (int)g_thePlayer->GetCurrent(EffectSetting::Properties::kActorValue_InventoryWeight);
		const int limit = (int)g_thePlayer->GetCurrent(EffectSetting::Properties::kActorValue_CarryWeight);
		sprintf_s(weightText, "%d / %d", current, limit);

		GFxValue weightValue;
		SetGFxString(a_view, weightValue, weightText);
		a_view->SetVariable("_root.lootMenu.weight.text", weightValue);

		double wColor = (double)0xFFFFFF;
		if (current > limit)
			wColor = (double)0xFF4444;
		else if (limit > 0 && current * 10 >= limit * 9)
			wColor = (double)0xFFAA33;
		GFxValue weightColor(wColor);
		a_view->SetVariable("_root.lootMenu.weight.textColor", weightColor);

		GFxValue weightVisible(true);
		a_view->SetVariable("_root.lootMenu.weight._visible", weightVisible);
	}

	// itens
	GFxValue items;
	a_view->CreateArray(&items);

	const bool isPickpocket = m_containerRef->Is(FormType::Character) && !m_containerRef->IsDead(true);
	const float ppSkill = isPickpocket ? g_thePlayer->GetCurrent(EffectSetting::Properties::kActorValue_Pickpocket) : 0.0f;

	for (ItemData &itemData : m_items)
	{
		TESForm *form = itemData.pEntry->baseForm;
		double rowColor = (double)0xFFFFFF;
		const char *rowHex = "#FFFFFF";
		const char *rawItemName = itemData.GetName() ? itemData.GetName() : "";
		std::string displayStr = rawItemName;

		if (Settings::bSmartItemColors)
		{
			const int itemVal = (int)itemData.GetValue();
			const double itemWt = itemData.GetWeight();
			const double vpw = (itemWt > 0.0) ? ((double)itemVal / itemWt) : ((itemVal > 0) ? 1000.0 : 0.0);
			const int itype = (int)itemData.GetType();
			const bool isLegendary = itemData.IsQuestItem() ||
				itype == ItemData::kType_MiscArtifact ||
				itype == ItemData::kType_MiscDragonClaw ||
				itype == ItemData::kType_SoulGemAzura ||
				itemVal >= 1000;

			if (isLegendary)
			{
				rowColor = (double)0xFFD700; rowHex = "#FFD700";  // lendario / unico / missao
			}
			else if (form->Is(FormType::Book))
			{
				TESObjectBOOK *book = static_cast<TESObjectBOOK*>(form);
				if (!book->IsRead())
				{
					if (book->data.flags & TESObjectBOOK::Data::kType_Skill)
					{
						rowColor = (double)0x66CCFF; rowHex = "#66CCFF";  // skill book nao lido
					}
					else
					{
						rowColor = (double)0x88CCFF; rowHex = "#88CCFF";  // livro nao lido
					}
				}
			}
			else if ((form->IsArmor() || form->IsWeapon()) && itemData.IsEnchanted())
			{
				rowColor = (double)0xC59BFF; rowHex = "#C59BFF";  // especial: encantado
			}
			else if (itemVal >= 150 || (itemWt > 0.0 && vpw >= 10.0))
			{
				rowColor = (double)0x98E698; rowHex = "#98E698";  // bom valor
			}
			else if (itemVal < 10 && itemWt > 0.0)
			{
				rowColor = (double)0xA0A0A0; rowHex = "#A0A0A0";  // lixo / baixo valor
			}
		}

		double textRowColor = rowColor;
		if (isPickpocket && Settings::bShowPickpocketChance)
		{
			// estimativa inspirada na formula base do Skyrim LE (0..90%)
			const double val = (double)itemData.GetValue();
			const double wt = itemData.GetWeight();
			double chance = 50.0 + (double)ppSkill * 0.6 - (val * 0.12 + wt * 2.5);
			if (chance < 0.0) chance = 0.0;
			if (chance > 90.0) chance = 90.0;
			const int pct = (int)(chance + 0.5);

			// 2 cores independentes no SWF atual:
			// - icone mantem a cor da classe/valor do item (iconColor)
			// - texto + % reflete o risco de roubo (verde / amarelo / vermelho)
			if (pct >= 70)
				textRowColor = (double)0x66FF66;
			else if (pct >= 40)
				textRowColor = (double)0xFFD966;
			else
				textRowColor = (double)0xFF5555;

			char ppBuf[512];
			sprintf_s(ppBuf, "%s (%d%%)", rawItemName, pct);
			displayStr = ppBuf;
		}

		GFxValue name;
		SetGFxString(a_view, name, displayStr.c_str());
		GFxValue count = (double)itemData.GetCount();
		GFxValue value = (double)itemData.GetValue();
		GFxValue weight = itemData.GetWeight();
		GFxValue stolen = itemData.IsStolen();
		GFxValue iconLabel = itemData.GetIcon();
		GFxValue iconColorVal = rowColor;
		GFxValue textColorVal = textRowColor;
		GFxValue processed = true;

		GFxValue item;
		a_view->CreateObject(&item);
		item.SetMember("displayName", name);
		item.SetMember("text", name);
		item.SetMember("count", count);
		item.SetMember("value", value);
		item.SetMember("weight", weight);
		const double vpwVal = (itemData.GetWeight() > 0.0) ? ((double)itemData.GetValue() / itemData.GetWeight()) : 0.0;
		item.SetMember("valuePerWeight", GFxValue(vpwVal));
		item.SetMember("stolen", stolen);
		item.SetMember("isStolen", stolen);
		item.SetMember("stolenIcon", stolen);
		item.SetMember("quest", GFxValue(itemData.IsQuestItem()));
		item.SetMember("isQuest", GFxValue(itemData.IsQuestItem()));
		item.SetMember("iconLabel", iconLabel);
		item.SetMember("iconColor", iconColorVal);
		item.SetMember("textColor", textColorVal);
		item.SetMember("textColorDefault", textColorVal);
		item.SetMember("skyui_itemDataProcessed", processed);
		if (form->Is(FormType::Book))
		{
			TESObjectBOOK *book = static_cast<TESObjectBOOK*>(form);
			GFxValue isRead = book->IsRead();
			item.SetMember("read", isRead);
			item.SetMember("isRead", isRead);
			item.SetMember("readIcon", isRead);
		}

		if (form->IsArmor() || form->IsWeapon())
		{
			GFxValue isEnchanted = itemData.IsEnchanted();
			item.SetMember("enchanted", isEnchanted);
			item.SetMember("enchantIcon", isEnchanted);
		}

		items.PushBack(item);
	}

	a_view->SetVariable("_root.lootMenu.itemList.dataProvider", items);
	a_view->Invoke("_root.lootMenu.itemList.invalidateData", nullptr, nullptr, 0);

	// barra de botoes (muda quando o menu e selecionado no modo passivo)
	UI_ButtonBar(a_view);

	a_view->Invoke("_root.lootMenu.refresh", nullptr, nullptr, 0);

	GFxValue index = (double)m_selectedIndex;
	a_view->SetVariable("_root.lootMenu.itemList.selectedIndex", index);

	{
		const double targetAlpha = (Settings::iLootMode == 1 && !m_engaged)
			? (double)Settings::iAlphaPassive
			: (double)Settings::iAlphaNormal;
		GFxValue alphaVal(targetAlpha);
		a_view->SetVariable("_root.lootMenu._alpha", alphaVal);
	}

	GFxValue shown(true);
	a_view->SetVariable("_root.lootMenu._visible", shown);

	if (m_selectedIndex >= 0 && m_selectedIndex < (SInt32)m_items.size())
		CompareBridge::PublishSelection(&m_items[m_selectedIndex], true);
	else
		CompareBridge::PublishSelection(nullptr, false);
}


void LootMenu::InvokeScaleform_ButtonBar()
{
	QueueUITask(&LootMenu::UI_ButtonBar);
}


void LootMenu::UI_ButtonBar(GFxMovieView *a_view)
{
	BSSpinLockGuard guard(ms_lock);

	if (!m_containerRef)
		return;

	// transparencia adaptativa no modo passivo (ex.: 50% quando inativo, 100% quando selecionado)
	{
		const double targetAlpha = (Settings::iLootMode == 1 && !m_engaged)
			? (double)Settings::iAlphaPassive
			: (double)Settings::iAlphaNormal;
		GFxValue alphaVal(targetAlpha);
		a_view->SetVariable("_root.lootMenu._alpha", alphaVal);
	}

	if (m_selectedIndex >= 0 && m_selectedIndex < (SInt32)m_items.size())
		CompareBridge::PublishSelection(&m_items[m_selectedIndex], true);

	// modo passivo, menu ainda nao selecionado: so a dica de como o selecionar
	if (Settings::iLootMode == 1 && !m_engaged)
	{
		const bool pad = Hooks::IsUsingGamepad();
		const bool pt = (Settings::iLanguage == 1);

		GFxValue buttons;
		a_view->CreateArray(&buttons);

		{
			const int art = pad ? GamepadArtIndex(Settings::iPadEngageKey) : Settings::iEngageKey;
			if (art >= 0)
			{
				std::string text = pad ? PadModifierPrefix(Settings::iPadEngageMod) : KeyModifierPrefix(Settings::iEngageMod);
				text += pt ? "Selecionar o menu" : "Select the menu";

				GFxValue label;
				SetGFxString(a_view, label, text.c_str());
				GFxValue index = (double)art;
				GFxValue stolenFlag(false);

				GFxValue button;
				a_view->CreateObject(&button);
				button.SetMember("label", label);
				button.SetMember("index", index);
				button.SetMember("stolen", stolenFlag);
				buttons.PushBack(button);
			}
		}

		if (!pad && Settings::bEngageByScroll && !BTPS::OwnsWheel())
		{
			GFxValue label;
			SetGFxString(a_view, label, pt ? "Roda do rato" : "Mouse wheel");
			GFxValue index = (double)(256 + KeyCode::Mouse_WheelUp);
			GFxValue stolenFlag(false);

			GFxValue button;
			a_view->CreateObject(&button);
			button.SetMember("label", label);
			button.SetMember("index", index);
			button.SetMember("stolen", stolenFlag);
			buttons.PushBack(button);
		}

		a_view->SetVariable("_root.lootMenu.buttonBar.dataProvider", buttons);
		a_view->Invoke("_root.lootMenu.buttonBar.invalidateData", nullptr, nullptr, 0);
		return;
	}

	Setting *stealSetting = g_gameSettingCollection->Get("sSteal");
	const char *sSteal = (stealSetting && stealSetting->data.s) ? stealSetting->data.s : "Steal";
	Setting *takeSetting = g_gameSettingCollection->Get("sTake");
	const char *sTake = (takeSetting && takeSetting->data.s) ? takeSetting->data.s : "Take";
	Setting *searchSetting = g_gameSettingCollection->Get("sSearch");
	const char *sSearch = (searchSetting && searchSetting->data.s) ? searchSetting->data.s : "Search";
	Setting *takeAllSetting = g_gameSettingCollection->Get("sTakeAll");
	const char *sTakeAll = (takeAllSetting && takeAllSetting->data.s) ? takeAllSetting->data.s : "Take All";
	const char *sUse = (Settings::iLanguage == 1) ? "Usar" : "Use";

	const bool isStolen = m_containerRef->IsOffLimits();
	const bool pad = Hooks::IsUsingGamepad();

	// pegar (ou roubar), pegar tudo, usar/equipar, procurar
	struct ButtonInfo
	{
		const char	*label;
		int			key, mod;
		int			padKey, padMod;
	};
	const ButtonInfo infos[4] = {
		{ isStolen ? sSteal : sTake, Settings::iKeyTake, Settings::iModTake, Settings::iPadTake, Settings::iPadModTake },
		{ sTakeAll, Settings::iKeyTakeAll, Settings::iModTakeAll, Settings::iPadTakeAll, Settings::iPadModTakeAll },
		{ sUse, Settings::iKeyUse, Settings::iModUse, Settings::iPadUse, Settings::iPadModUse },
		{ sSearch, Settings::iKeySearch, Settings::iModSearch, Settings::iPadSearch, Settings::iPadModSearch }
	};

	GFxValue buttons;
	a_view->CreateArray(&buttons);

	for (int i = 0; i < 4; ++i)
	{
		const ButtonInfo &info = infos[i];

		int art = -1;
		std::string text;
		if (pad)
		{
			art = GamepadArtIndex(info.padKey);
			text = PadModifierPrefix(info.padMod);
		}
		else
		{
			art = info.key;
			text = KeyModifierPrefix(info.mod);
		}

		if (art < 0)
			continue;		// sem botao atribuido neste dispositivo

		text += info.label;

		GFxValue label;
		SetGFxString(a_view, label, text.c_str());
		GFxValue index = (double)art;
		GFxValue stolenFlag = (i == 0) ? isStolen : false;

		GFxValue button;
		a_view->CreateObject(&button);
		button.SetMember("label", label);
		button.SetMember("index", index);
		button.SetMember("stolen", stolenFlag);
		buttons.PushBack(button);
	}

	// Botao [V] Comparar quando CompareEquipmentLE.dll estiver ativo e o item for arma/armadura
	if (!pad && m_selectedIndex >= 0 && m_selectedIndex < (SInt32)m_items.size())
	{
		const ItemData &sel = m_items[m_selectedIndex];
		if (sel.pEntry && sel.pEntry->baseForm && (sel.pEntry->baseForm->IsWeapon() || sel.pEntry->baseForm->IsArmor()))
		{
			HMODULE ceMod = GetModuleHandleA("CompareEquipmentLE.dll");
			if (ceMod)
			{
				typedef int (__cdecl *FnGetCompareKey)(int *);
				FnGetCompareKey fnKey = (FnGetCompareKey)GetProcAddress(ceMod, "CE_GetCompareKey");
				int dik = 47; // DIK_V por omissao
				if (fnKey && fnKey(&dik) && dik >= 0)
				{
					const char *cmpLabel = (Settings::iLanguage == 1) ? "Comparar" : "Compare";
					GFxValue label;
					SetGFxString(a_view, label, cmpLabel);
					GFxValue index = (double)dik;
					GFxValue stolenFlag(false);

					GFxValue button;
					a_view->CreateObject(&button);
					button.SetMember("label", label);
					button.SetMember("index", index);
					button.SetMember("stolen", stolenFlag);
					buttons.PushBack(button);
				}
			}
		}
	}

	a_view->SetVariable("_root.lootMenu.buttonBar.dataProvider", buttons);
	a_view->Invoke("_root.lootMenu.buttonBar.invalidateData", nullptr, nullptr, 0);
}


void LootMenu::UI_Close(GFxMovieView *a_view)
{
	BSSpinLockGuard guard(ms_lock);

	// Evita corrida: se o menu ja foi reaberto antes deste UI_Close correr, nao esconder
	if (m_containerRef != nullptr)
		return;

	GFxValue hidden(false);
	a_view->SetVariable("_root.lootMenu._visible", hidden);
	CompareBridge::PublishSelection(nullptr, false);
}


void LootMenu::UI_SetIndex(GFxMovieView *a_view)
{
	BSSpinLockGuard guard(ms_lock);

	if (!m_containerRef)
		return;

	GFxValue shown(true);
	a_view->SetVariable("_root.lootMenu._visible", shown);

	GFxValue index = (double)m_selectedIndex;
	a_view->SetVariable("_root.lootMenu.itemList.selectedIndex", index);
	if (m_containerRef && m_selectedIndex >= 0 && m_selectedIndex < (SInt32)m_items.size())
		CompareBridge::PublishSelection(&m_items[m_selectedIndex], true);
	else
		CompareBridge::PublishSelection(nullptr, false);
}


//===================================================
// dumps log for debugging purpose
//===================================================

void LootMenu::Dump()
{
	BSSpinLockGuard guard(ms_lock);

	if (!IsOpen())
		return;

	_MESSAGE("=== DUMP CONTAINER ===");
	_MESSAGE("%p [%s] numItems=%d owner=%p", m_targetRef->formID, m_targetRef->GetReferenceName(), m_items.size(), (m_owner ? m_owner->formID : 0));
	for (ItemData &itemData : m_items)
	{
		InventoryEntryData *pEntry = itemData.pEntry;
		TESForm *form = pEntry->baseForm;

		_MESSAGE("    %p [%s], count=%d, icon=%s, priority=%d isStolen=%d",
			form->formID,
			itemData.GetName(),
			itemData.GetCount(),
			itemData.GetIcon(),
			itemData.priority,
			itemData.IsStolen()
		);

		if (form->Is(FormType::Book))
		{
		}

		if (form->IsArmor() || form->IsWeapon())
		{
		}
	}

	TESContainer *container = m_containerRef->GetContainer();
	if (container)
	{
		_MESSAGE("DEFAULT ITEMS");
		TESContainer::Entry *entry;
		UInt32 lvl = 0;
		UInt32 idx = 0;
		while (container->GetContainerItemAt(idx++, entry))
		{
			if (!entry || !entry->form)
			{
				_MESSAGE("    INVALID ENTRY");
				continue;
			}

			TESForm *item = entry->form;

			if (item->Is(FormType::LeveledItem))
			{
				_MESSAGE("    %08X LeveledItem %d", item->formID, lvl);
				++lvl;
			}
			else
			{
				bool bPlayable = item->IsPlayable();
				TESFullName *name = DYNAMIC_CAST<TESFullName*>(item);
				_MESSAGE("    %08X [%s] count=%d playable=%d", item->formID, name->GetFullName(), entry->count, bPlayable);
			}
		}
	}

	if (m_containerRef->extraData.HasType<ExtraContainerChanges>())
	{
		_MESSAGE("CONTAINER CHANGES");

		ExtraContainerChanges *exChanges = m_containerRef->extraData.GetByType<ExtraContainerChanges>();
		InventoryChanges *changes = exChanges ? exChanges->changes : nullptr;

		if (changes && changes->entryList)
		{
			for (InventoryEntryData *pEntry : *changes->entryList)
			{
				if (!pEntry || !pEntry->baseForm)
				{
					_MESSAGE("    INVALID ENTRY");
					continue;
				}

				TESForm *item = pEntry->baseForm;

				bool bPlayable = item->IsPlayable();
				TESFullName *name = DYNAMIC_CAST<TESFullName*>(item);
				_MESSAGE("    %08X [%s] %p count=%d playable=%d", item->formID, name->GetFullName(), pEntry, pEntry->countDelta, bPlayable);

				if (!pEntry->extraList)
					continue;

				for (BaseExtraList *extraList : *pEntry->extraList)
				{
					if (!extraList)
					{
						_MESSAGE("      INVALID ENTRY");
						continue;
					}

					_MESSAGE("      extraList - %p", extraList);
					for (BSExtraData *extraData : *extraList)
					{
						const char *className = GetObjectClassName(extraData);
						if (extraData->GetType() == ExtraCount::kExtraTypeID)
							_MESSAGE("        %02X %s (%d)", extraData->GetType(), className, ((ExtraCount*)extraData)->count);
						else if (extraData->GetType() == ExtraLeveledItem::kExtraTypeID)
							_MESSAGE("        %02X %s (%d)", extraData->GetType(), className, ((ExtraLeveledItem*)extraData)->index);
						else
							_MESSAGE("        %02X %s", extraData->GetType(), className);
					}
				}
			}
		}
	}

	_MESSAGE("EXTRA DATA");
	for (BSExtraData *extraData : m_containerRef->extraData)
	{
		if (!extraData)
		{
			_MESSAGE("    INVALID ENTRY");
			continue;
		}

		UInt32 type = extraData->GetType();
		_MESSAGE("    %02X %s", type, GetObjectClassName(extraData));
		if (type == ExtraAshPileRef::kExtraTypeID)
		{
			ExtraAshPileRef *exAshPileRef = static_cast<ExtraAshPileRef *>(extraData);
			RefHandle handle = exAshPileRef->refHandle;
			if (handle && handle != g_invalidRefHandle)
			{
				TESObjectREFRPtr refPtr;
				if (TESObjectREFR::LookupByHandle(handle, refPtr))
				{
					_MESSAGE("      %p [%s]", refPtr->formID, refPtr->GetReferenceName());
				}
			}
		}
		else if (type == ExtraOwnership::kExtraTypeID)
		{
			ExtraOwnership *exOwnership = static_cast<ExtraOwnership *>(extraData);
			if (exOwnership && exOwnership->owner)
			{
				TESFullName *fullName = DYNAMIC_CAST<TESFullName *>(exOwnership->owner);
				_MESSAGE("      %p [%s]", exOwnership->owner->formID, fullName->GetFullName());
			}
		}
	}

	_MESSAGE("======================");
}


//===================================================
// misc
//===================================================

void LootMenu::SendItemsPickpocketedEvent(UInt32 numItems)
{
	typedef void(*FnSendItemsPickpocketedEvent)(UInt32);
	const FnSendItemsPickpocketedEvent fnSendItemsPickpocketedEvent = (FnSendItemsPickpocketedEvent)0x0084A650;

	(*fnSendItemsPickpocketedEvent)(numItems);
}

void LootMenu::SendChestLootedEvent()
{
	typedef void(*FnSendChestLootedEvent)();
	const FnSendChestLootedEvent fnSendChestLootedEvent = (FnSendChestLootedEvent)0x0084A580;

	(*fnSendChestLootedEvent)();
}

void LootMenu::PlaySound(TESForm *item)
{
	typedef bool(*FnPlaySound)(BGSSoundDescriptorForm *, UInt32 flag, const NiPoint3 *, NiNode *);
	const FnPlaySound fnPlaySound = (FnPlaySound)0x00653A60;

	BGSPickupPutdownSounds *sounds = DYNAMIC_CAST<BGSPickupPutdownSounds*>(item);
	if (sounds && sounds->pickUp)
		fnPlaySound(sounds->pickUp, false, &m_containerRef->pos, g_thePlayer->GetNiNode());
}


void LootMenu::PlayAnimation(const char *fromName, const char *toName)
{
	NiNode *niNode = m_containerRef->GetNiNode();
	if (!niNode)
		return;
	NiTimeController *controller = niNode->GetController();
	if (!controller)
		return;
	NiControllerManager* manager = NiDynamicCast<NiControllerManager*>(controller);
	if (!manager)
		return;
	NiControllerSequence *fromSeq = manager->GetSequenceByName(fromName);
	NiControllerSequence *toSeq = manager->GetSequenceByName(toName);
	if (!fromSeq || !toSeq)
		return;

	typedef void(*Fn)(TESObjectREFR *, NiControllerManager *, NiControllerSequence *, NiControllerSequence *, bool);
	const Fn fn = (Fn)0x0044B8C0;

	fn(m_containerRef, manager, toSeq, fromSeq, false);
}

void LootMenu::PlayAnimationOpen()
{
	if (m_containerRef && !m_bOpenAnim)
	{
		PlayAnimation("Close", "Open");
		if (m_containerRef->IsNot(FormType::Character))
			m_containerRef->ActivateRefChildren(g_thePlayer);
	}
	m_bOpenAnim = true;
}

void LootMenu::PlayAnimationClose()
{
	if (m_containerRef && m_bOpenAnim)
		PlayAnimation("Open", "Close");
	m_bOpenAnim = false;
}
