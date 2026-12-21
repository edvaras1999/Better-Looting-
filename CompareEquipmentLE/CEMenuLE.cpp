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
#include <cstdio>

CompareEquipmentMenuLE *CompareEquipmentMenuLE::ms_pSingleton = nullptr;
BSSpinLock              CompareEquipmentMenuLE::ms_lock;

namespace
{
	const char kMenuName[] = "CompareEquipmentMenu";
	const char kSwfName[]  = "CompareEquipment_script";

	struct PendingState
	{
		bool                       show;
		std::string                actorName;
		CEItemDetails              selected;
		std::vector<CEItemDetails> equipped;
		int                        offsetX;
		int                        offsetY;
		int                        scale;
		int                        bgAlpha;
		int                        layout;
		int                        maxRows;

		PendingState() : show(false), offsetX(450), offsetY(250), scale(100), bgAlpha(88), layout(0), maxRows(4) {}
	};

	PendingState s_pending;
	bool         s_isShowing = false;

	class CompareUITask : public UIDelegate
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

	static void SetSwfVarStr(GFxMovieView *view, const char *name, const char *val)
	{
		GFxValue v(val ? val : "");
		view->SetVariable(name, v);
	}

	static void SetSwfVarNum(GFxMovieView *view, const char *name, double val)
	{
		GFxValue v(val);
		view->SetVariable(name, v);
	}

	static void SetBothStr(GFxMovieView *view, const char *ceName, const char *asName, const char *val)
	{
		SetSwfVarStr(view, ceName, val);
		SetSwfVarStr(view, asName, val);
	}

	static void SetBothNum(GFxMovieView *view, const char *ceName, const char *asName, double val)
	{
		SetSwfVarNum(view, ceName, val);
		SetSwfVarNum(view, asName, val);
	}

	static void PushConfigVars(GFxMovieView *view, const PendingState &st)
	{
		// CompareEquipment_script.as le de _parent.ce_*; como aqui o SWF esta em _root,
		// escrevemos tanto _root.ce_* como as variaveis globais reais usadas pelas funcoes AS2.
		SetBothStr(view, "_root.ce_comparingTo", "_root.comparingTo", "COMPARING TO");
		SetBothStr(view, "_root.ce_equippedTo", "_root.equippedTo", "EQUIPPED ON");
		SetBothStr(view, "_root.ce_damageLabelText", "_root.damageLabelText", "DMG");
		SetBothStr(view, "_root.ce_critLabelText", "_root.critLabelText", "CRIT");
		SetBothStr(view, "_root.ce_noneText", "_root.noneText", "None");
		SetBothStr(view, "_root.ce_armorTypeLabelText", "_root.armorTypeLabelText", "Type");
		SetBothStr(view, "_root.ce_armorRatingLabelText", "_root.armorRatingLabelText", "Armor");
		SetBothStr(view, "_root.ce_goldLabelText", "_root.goldLabelText", "Value");
		SetBothStr(view, "_root.ce_effectsLabelText", "_root.effectsLabelText", "Effects");
		SetBothStr(view, "_root.ce_slotsLabelText", "_root.slotsLabelText", "Slots");
		SetBothStr(view, "_root.ce_speedLabelText", "_root.speedLabelText", "Speed");
		SetBothStr(view, "_root.ce_reachLabelText", "_root.reachLabelText", "Reach");
		SetBothStr(view, "_root.ce_staggerLabelText", "_root.staggerLabelText", "Stagger");
		SetBothStr(view, "_root.ce_notApplicable", "_root.notApplicable", "-");
		SetBothStr(view, "_root.ce_buttonCompareText", "_root.buttonCompareText", "Compare");
		SetBothStr(view, "_root.ce_keyText", "_root.keyText", "V");
		SetBothStr(view, "_root.ce_keyInfo", "_root.keyInfo", "");
		SetBothStr(view, "_root.ce_totalKey", "_root.totalKey", "Total");
		SetBothStr(view, "_root.ce_averageKey", "_root.averageKey", "Avg");
		SetBothStr(view, "_root.ce_maxKey", "_root.maxKey", "Max");

		SetBothStr(view, "_root.ce_betterWrapperStart", "_root.betterWrapperStart", "<font color='#66FF66'>(+");
		SetBothStr(view, "_root.ce_betterWrapperEnd", "_root.betterWrapperEnd", ")</font>");
		SetBothStr(view, "_root.ce_worseWrapperStart", "_root.worseWrapperStart", "<font color='#FF5555'>(");
		SetBothStr(view, "_root.ce_worseWrapperEnd", "_root.worseWrapperEnd", ")</font>");
		SetBothStr(view, "_root.ce_normalWrapperStart", "_root.normalWrapperStart", "<font color='#FFFFFF'>");
		SetBothStr(view, "_root.ce_normalWrapperEnd", "_root.normalWrapperEnd", "</font>");
		SetBothStr(view, "_root.ce_diffTypeWrapperStart", "_root.diffTypeWrapperStart", "<font color='#FFD700'>");
		SetBothStr(view, "_root.ce_diffTypeWrapperEnd", "_root.diffTypeWrapperEnd", "</font>");

		SetBothNum(view, "_root.ce_diffOffset", "_root.diffOffset", 6.0);
		SetBothNum(view, "_root.ce_valueOffset", "_root.valueOffset", 4.0);
		SetBothNum(view, "_root.ce_columnTwoOffset", "_root.columnTwoOffset", 140.0);
		SetBothNum(view, "_root.ce_SPACING_FROM_SELECTED", "_root.spacingFromSelected", 5.0);
		SetBothNum(view, "_root.ce_SPACING_BETWEEN_EQUIPPED_X", "_root.spacingBetweenEquippedX", 5.0);
		SetBothNum(view, "_root.ce_SPACING_BETWEEN_EQUIPPED_Y", "_root.spacingBetweenEquippedY", 5.0);
		SetBothNum(view, "_root.ce_layout", "_root.layout", (double)st.layout);
		SetBothNum(view, "_root.ce_SCROLL_SPEED", "_root.SCROLL_SPEED", 100.0);
		SetBothNum(view, "_root.ce_SCROLL_DELAY", "_root.SCROLL_DELAY", 2.5);
		SetBothNum(view, "_root.ce_alpha", "_root.ALPHA", (double)st.bgAlpha);
		SetBothNum(view, "_root.ce_scale", "_root.scale", (double)st.scale);
		SetBothNum(view, "_root.ce_maxRows", "_root.maxRows", (double)st.maxRows);

		SetSwfVarNum(view, "_root.ce_assets._xscale", (double)st.scale);
		SetSwfVarNum(view, "_root.ce_assets._yscale", (double)st.scale);
		SetSwfVarNum(view, "_root.ce_assets.SelectedItemCard.Background._alpha", (double)st.bgAlpha);
	}

	static void MakeEntryObj(GFxMovieView *view, GFxValue &obj, const CEItemDetails &d)
	{
		view->CreateObject(&obj);
		obj.SetMember("iconLabel", GFxValue(d.iconLabel.c_str()));
		obj.SetMember("iconSource", GFxValue("skyui/icons_item_psychosteve.swf"));
		obj.SetMember("iconColor", GFxValue((double)0xFFFFFF));
	}
}

CompareEquipmentMenuLE::CompareEquipmentMenuLE()
{
	if (LoadMovie(kSwfName, GFxMovieView::SM_ShowAll, 0.0f))
	{
		_MESSAGE("CompareEquipmentLE: loaded Interface/%s.swf", kSwfName);
		menuDepth = 5;		// acima do LootMenu (2), Fader (3) e DetailsCard (4)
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

void CompareEquipmentMenuLE::ShowComparison(
	const std::string &actorName,
	const CEItemDetails &selected,
	const std::vector<CEItemDetails> &equipped,
	int offsetX,
	int offsetY,
	int scale,
	int bgAlpha,
	int layout,
	int maxRows)
{
	{
		BSSpinLockGuard guard(ms_lock);
		s_pending.show      = true;
		s_pending.actorName = actorName;
		s_pending.selected  = selected;
		s_pending.equipped  = equipped;
		s_pending.offsetX   = offsetX;
		s_pending.offsetY   = offsetY;
		s_pending.scale     = scale;
		s_pending.bgAlpha   = bgAlpha;
		s_pending.layout    = layout;
		s_pending.maxRows   = maxRows;
		s_isShowing         = true;
	}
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
		view->Invoke("_root.hideAndReset", nullptr, nullptr, 0);
		view->SetVisible(false);
		CEBridge::SetCompareActive(false);
		return;
	}

	GFxValue ceAssets;
	if (!view->GetVariable(&ceAssets, "_root.ce_assets") || !ceAssets.IsObject())
	{
		_MESSAGE("CompareEquipmentLE: AVISO _root.ce_assets ainda nao carregou (CompareEquipment_assets.swf)");
		CEBridge::SetCompareActive(false);
		return;
	}

	PushConfigVars(view, st);
	view->Invoke("_root.reset", nullptr, nullptr, 0);

	GFxValue actorArg(st.actorName.c_str());
	view->Invoke("_root.setActor", nullptr, &actorArg, 1);

	GFxValue xy[2];
	xy[0] = GFxValue((double)st.offsetX);
	xy[1] = GFxValue((double)st.offsetY);
	view->Invoke("_root.SetXYOffsets", nullptr, xy, 2);

	const CEItemDetails &sel = st.selected;
	const bool hasEq = !st.equipped.empty();
	const CEItemDetails eq0 = hasEq ? st.equipped[0] : CEItemDetails();

	if (sel.isArmor)
	{
		char arStr[32];
		sprintf_s(arStr, "%.0f", sel.armorRating);
		const double arDiff = hasEq ? (sel.armorRating - eq0.armorRating) : 0.0;
		const double valDiff = hasEq ? (double)(sel.value - eq0.value) : 0.0;

		GFxValue entryObj;
		MakeEntryObj(view, entryObj, sel);

		GFxValue args[9];
		args[0] = GFxValue(sel.name.c_str());
		args[1] = GFxValue(sel.slotText.c_str());
		args[2] = GFxValue(sel.typeText.c_str());
		args[3] = GFxValue(arStr);
		args[4] = GFxValue(arDiff);
		args[5] = GFxValue((double)sel.value);
		args[6] = GFxValue(valDiff);
		args[7] = GFxValue(sel.effects.c_str());
		args[8] = entryObj;
		view->Invoke("_root.populateSelectedArmorItemCard", nullptr, args, 9);

		for (size_t i = 0; i < st.equipped.size(); ++i)
		{
			const CEItemDetails &eq = st.equipped[i];
			char eqArStr[32];
			sprintf_s(eqArStr, "%.0f", eq.armorRating);
			GFxValue eqEntry;
			MakeEntryObj(view, eqEntry, eq);
			GFxValue cArgs[7];
			cArgs[0] = GFxValue(eq.name.c_str());
			cArgs[1] = GFxValue(eq.slotText.c_str());
			cArgs[2] = GFxValue(eq.typeText.c_str());
			cArgs[3] = GFxValue(eqArStr);
			cArgs[4] = GFxValue((double)eq.value);
			cArgs[5] = GFxValue(eq.effects.c_str());
			cArgs[6] = eqEntry;
			view->Invoke("_root.createArmorComparisonItemCard", nullptr, cArgs, 7);
		}
		GFxValue disp("DISPLAY");
		view->Invoke("_root.createArmorComparisonItemCard", nullptr, &disp, 1);
	}
	else if (sel.isWeapon)
	{
		char dmgStr[32], valStr[32];
		sprintf_s(dmgStr, "%.0f", sel.damage);
		sprintf_s(valStr, "%d", (int)sel.value);

		const double dmgDiff  = hasEq ? (sel.damage - eq0.damage) : 0.0;
		const double critDiff = hasEq ? (sel.crit - eq0.crit) : 0.0;
		const double valDiff  = hasEq ? (double)(sel.value - eq0.value) : 0.0;
		const double spdDiff  = hasEq ? (sel.speed - eq0.speed) : 0.0;
		const double stgDiff  = hasEq ? (sel.stagger - eq0.stagger) : 0.0;
		const double rchDiff  = hasEq ? (sel.reach - eq0.reach) : 0.0;

		GFxValue entryObj;
		MakeEntryObj(view, entryObj, sel);

		GFxValue args[15];
		args[0]  = GFxValue(sel.name.c_str());
		args[1]  = GFxValue(dmgStr);
		args[2]  = GFxValue(dmgDiff);
		args[3]  = GFxValue(sel.crit);
		args[4]  = GFxValue(critDiff);
		args[5]  = GFxValue(valStr);
		args[6]  = GFxValue(valDiff);
		args[7]  = GFxValue(sel.speed);
		args[8]  = GFxValue(spdDiff);
		args[9]  = GFxValue(sel.stagger);
		args[10] = GFxValue(stgDiff);
		args[11] = GFxValue(sel.reach);
		args[12] = GFxValue(rchDiff);
		args[13] = GFxValue(sel.effects.c_str());
		args[14] = entryObj;
		view->Invoke("_root.populateSelectedWeaponItemCard", nullptr, args, 15);

		for (size_t i = 0; i < st.equipped.size(); ++i)
		{
			const CEItemDetails &eq = st.equipped[i];
			char eqDmg[32], eqVal[32];
			sprintf_s(eqDmg, "%.0f", eq.damage);
			sprintf_s(eqVal, "%d", (int)eq.value);
			GFxValue eqEntry;
			MakeEntryObj(view, eqEntry, eq);
			GFxValue cArgs[10];
			cArgs[0] = GFxValue(eq.slotText.c_str());
			cArgs[1] = GFxValue(eq.name.c_str());
			cArgs[2] = GFxValue(eqDmg);
			cArgs[3] = GFxValue(eq.crit);
			cArgs[4] = GFxValue(eqVal);
			cArgs[5] = GFxValue(eq.speed);
			cArgs[6] = GFxValue(eq.stagger);
			cArgs[7] = GFxValue(eq.reach);
			cArgs[8] = GFxValue(eq.effects.c_str());
			cArgs[9] = eqEntry;
			view->Invoke("_root.createWeaponComparisonItemCard", nullptr, cArgs, 10);
		}
		GFxValue disp("DISPLAY");
		view->Invoke("_root.createWeaponComparisonItemCard", nullptr, &disp, 1);
	}

	const bool showOk = view->Invoke("_root.showMenu", nullptr, nullptr, 0);
	_MESSAGE("CompareEquipmentLE: showMenu item='%s' eq=%u ok=%d", st.selected.name.c_str(), (unsigned)st.equipped.size(), showOk ? 1 : 0);
	SetSwfVarNum(view, "_root.ce_assets._xscale", (double)st.scale);
	SetSwfVarNum(view, "_root.ce_assets._yscale", (double)st.scale);
	view->SetVisible(true);
	CEBridge::SetCompareActive(true);
}
