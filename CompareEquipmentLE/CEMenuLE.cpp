#include "CEMenuLE.h"
#include "CEBridge.h"
#include <SKSE/PluginAPI.h>
#include <SKSE/DebugLog.h>
#include <SKSE/Scaleform.h>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

CompareEquipmentMenuLE *CompareEquipmentMenuLE::ms_pSingleton = nullptr;
BSSpinLock              CompareEquipmentMenuLE::ms_lock;

namespace
{
	const char kMenuName[] = "CompareEquipmentMenu";
	const char kSwfName[]  = "CompareEquipment_script";

	struct PendingState
	{
		bool           show;
		CEItemCardData selected;
		CEItemCardData equipped;
		int            scale;
		int            bgAlpha;

		PendingState() : show(false), scale(100), bgAlpha(88) {}
	};

	PendingState s_pending;
	bool         s_isShowing = false;

	class CompareUITask : public UIDelegate_v1
	{
	public:
		virtual void Run() override
		{
			CompareEquipmentMenuLE *m = CompareEquipmentMenuLE::GetSingleton();
			if (m)
				m->UI_Apply();
		}
		virtual void Dispose() override { delete this; }
	};

	static void QueueUI()
	{
		const SKSEPlugin *plugin = SKSEPlugin::GetSingleton();
		if (!plugin)
			return;
		const SKSETaskInterface *task = plugin->GetInterface(SKSETaskInterface::Version_2);
		if (task)
			task->AddUITask(new CompareUITask());
	}

	class AutoOpenSink : public BSTEventSink<MenuOpenCloseEvent>
	{
	public:
		EventResult ReceiveEvent(MenuOpenCloseEvent *evn, BSTEventSource<MenuOpenCloseEvent> *src) override
		{
			MenuManager *mm = MenuManager::GetSingleton();
			UIStringHolder *holder = UIStringHolder::GetSingleton();
			if (evn && holder && evn->menuName == holder->loadingMenu && !evn->opening)
			{
				if (CompareEquipmentMenuLE::GetSingleton() || CompareEquipmentMenuLE::SendRequestStart())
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
				AutoOpenSink *sink = new AutoOpenSink();
				if (sink)
					mm->BSTEventSource<MenuOpenCloseEvent>::AddEventSink(sink);
			}
		}
	};

	static void PushCard(GFxMovieView *view, GFxValue &obj, const CEItemCardData &d)
	{
		view->CreateObject(&obj);
		obj.SetMember("name", GFxValue(d.name.c_str()));
		obj.SetMember("category", GFxValue(d.category.c_str()));
		obj.SetMember("stats", GFxValue(d.stats.c_str()));
		obj.SetMember("compareLine", GFxValue(d.compareLine.c_str()));
		obj.SetMember("effects", GFxValue(d.effects.c_str()));
		obj.SetMember("value", GFxValue((double)d.value));
		obj.SetMember("weight", GFxValue(d.weight));
		obj.SetMember("isEquipped", GFxValue(d.isEquipped));
		obj.SetMember("isEnchanted", GFxValue(d.isEnchanted));
	}
}

CompareEquipmentMenuLE::CompareEquipmentMenuLE()
{
	if (LoadMovie(kSwfName, GFxMovieView::SM_ShowAll, 0.0f))
	{
		_MESSAGE("CompareEquipmentLE: loaded Interface/%s.swf", kSwfName);
		menuDepth = 3;
		flags = kType_DoNotDeleteOnClose | kType_DoNotPreventGameSave | kType_Unk10000;
	}
	else
	{
		_MESSAGE("CompareEquipmentLE: AVISO falha ao carregar Interface/%s.swf", kSwfName);
	}
}

CompareEquipmentMenuLE::~CompareEquipmentMenuLE()
{
	CEBridge::SetCompareActive(false);
	if (ms_pSingleton == this)
		ms_pSingleton = nullptr;
}

UInt32 CompareEquipmentMenuLE::ProcessMessage(UIMessage *message)
{
	if (!message)
		return 2;

	switch (message->type)
	{
	case UIMessage::kMessage_Open:
		ms_pSingleton = this;
		if (view)
			view->SetVisible(false);
		return 0;
	case UIMessage::kMessage_Close:
		s_isShowing = false;
		CEBridge::SetCompareActive(false);
		if (view)
			view->SetVisible(false);
		return 0;
	default:
		break;
	}
	return 2;
}

bool CompareEquipmentMenuLE::Install()
{
	MenuManager *mm = MenuManager::GetSingleton();
	if (!mm)
		return false;

	mm->Register(kMenuName, []() -> IMenu * {
		return new CompareEquipmentMenuLE();
	});

	AutoOpenSink::Register();
	return true;
}

bool CompareEquipmentMenuLE::SendRequestStart()
{
	if (ms_pSingleton)
		return false;

	MenuManager *mm = MenuManager::GetSingleton();
	UIStringHolder *holder = UIStringHolder::GetSingleton();
	if (!mm || !holder || mm->IsMenuOpen(holder->mainMenu))
		return false;

	UIManager *ui = UIManager::GetSingleton();
	if (!ui)
		return false;

	ui->AddMessage(kMenuName, UIMessage::kMessage_Open, nullptr);
	return true;
}

void CompareEquipmentMenuLE::ShowComparison(const CEItemCardData &selected, const CEItemCardData &equipped, int scale, int bgAlpha)
{
	{
		BSSpinLockGuard guard(ms_lock);
		s_pending.show     = true;
		s_pending.selected = selected;
		s_pending.equipped = equipped;
		s_pending.scale    = scale;
		s_pending.bgAlpha  = bgAlpha;
		s_isShowing        = true;
	}
	// Informa o Better Looting para esconder o DetailsCard automaticamente
	CEBridge::SetCompareActive(true);
	QueueUI();
}

void CompareEquipmentMenuLE::Hide()
{
	bool wasShowing = false;
	{
		BSSpinLockGuard guard(ms_lock);
		wasShowing = s_isShowing;
		s_pending.show = false;
		s_isShowing = false;
	}
	CEBridge::SetCompareActive(false);
	if (wasShowing)
		QueueUI();
}

bool CompareEquipmentMenuLE::IsShowing()
{
	BSSpinLockGuard guard(ms_lock);
	return s_isShowing;
}

void CompareEquipmentMenuLE::UI_Apply()
{
	if (!view)
		return;

	PendingState st;
	{
		BSSpinLockGuard guard(ms_lock);
		st = s_pending;
	}

	if (!st.show)
	{
		view->Invoke("_root.ClearCards", nullptr, nullptr, 0);
		view->SetVisible(false);
		return;
	}

	GFxValue selObj, eqObj;
	PushCard(view, selObj, st.selected);
	PushCard(view, eqObj, st.equipped);

	GFxValue args[4];
	args[0] = selObj;
	args[1] = eqObj;
	args[2] = GFxValue((double)st.scale);
	args[3] = GFxValue((double)st.bgAlpha);

	view->Invoke("_root.ShowComparison", nullptr, args, 4);
	view->SetVisible(true);
}
