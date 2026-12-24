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
#include <string>

CompareEquipmentMenuLE *CompareEquipmentMenuLE::ms_pSingleton = nullptr;
BSSpinLock              CompareEquipmentMenuLE::ms_lock;

namespace
{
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
		int                        visualPreset;

		PendingState() : show(false), offsetX(590), offsetY(250), scale(100), bgAlpha(88), layout(0), maxRows(4), visualPreset(0) {}
	};

	PendingState s_pending;
	bool         s_isShowing = false;

	// Host ativo (mesma tecnica comprovada no DetailsCard / ESDPlugin / CompareEquipment NG)
	struct HostInfo
	{
		GFxMovieView *view;
		std::string   menuName;
		std::string   parentPath;   // "_root.Menu_mc" ou "_root"
		std::string   holderPath;   // "<parentPath>.CEHolder"
		HostInfo() : view(nullptr) {}
	};

	static bool ResolveActiveHost(HostInfo &out)
	{
		out = HostInfo();
		MenuManager *mm = MenuManager::GetSingleton();
		if (!mm)
			return false;

		static const char *kItemMenus[4] = { "InventoryMenu", "ContainerMenu", "BarterMenu", "GiftMenu" };
		for (int i = 0; i < 4; ++i)
		{
			if (mm->IsMenuOpen(kItemMenus[i]))
			{
				IMenu *m = mm->GetMenu(kItemMenus[i]);
				if (m && m->view)
				{
					out.view = m->view;
					out.menuName = kItemMenus[i];
					out.parentPath = "_root.Menu_mc";
					out.holderPath = "_root.Menu_mc.CEHolder";
					return true;
				}
			}
		}

		UIStringHolder *h = UIStringHolder::GetSingleton();
		if (h && mm->IsMenuOpen(h->hudMenu))
		{
			IMenu *hud = mm->GetMenu(h->hudMenu);
			if (hud && hud->view)
			{
				out.view = hud->view;
				out.menuName = "HUDMenu";
				out.parentPath = "_root";
				out.holderPath = "_root.CEHolder";
				return true;
			}
		}
		return false;
	}

	static void SetSwfVarStr(GFxMovieView *view, const std::string &path, const char *val)
	{
		GFxValue v(val ? val : "");
		view->SetVariable(path.c_str(), v);
	}

	static void SetSwfVarNum(GFxMovieView *view, const std::string &path, double val)
	{
		GFxValue v(val);
		view->SetVariable(path.c_str(), v);
	}

	static void PushConfigVarsOnHost(const HostInfo &host, const PendingState &st)
	{
		const std::string p = host.parentPath + ".";
		SetSwfVarStr(host.view, p + "ce_comparingTo", (st.visualPreset == 0) ? "COMPARE" : "VS");
		SetSwfVarStr(host.view, p + "ce_equippedTo", "EQUIPPED ON");
		SetSwfVarStr(host.view, p + "ce_damageLabelText", "DMG");
		SetSwfVarStr(host.view, p + "ce_critLabelText", "CRIT");
		SetSwfVarStr(host.view, p + "ce_noneText", "None");
		SetSwfVarStr(host.view, p + "ce_armorTypeLabelText", "Type");
		SetSwfVarStr(host.view, p + "ce_armorRatingLabelText", "Armor");
		SetSwfVarStr(host.view, p + "ce_goldLabelText", "Value");
		SetSwfVarStr(host.view, p + "ce_effectsLabelText", "Effects");
		SetSwfVarStr(host.view, p + "ce_slotsLabelText", "Slots");
		SetSwfVarStr(host.view, p + "ce_speedLabelText", "Speed");
		SetSwfVarStr(host.view, p + "ce_reachLabelText", "Reach");
		SetSwfVarStr(host.view, p + "ce_staggerLabelText", "Stagger");
		SetSwfVarStr(host.view, p + "ce_notApplicable", "-");
		SetSwfVarStr(host.view, p + "ce_buttonCompareText", "Compare");
		SetSwfVarStr(host.view, p + "ce_keyText", "V");
		SetSwfVarStr(host.view, p + "ce_keyInfo", "");
		SetSwfVarStr(host.view, p + "ce_totalKey", "Total");
		SetSwfVarStr(host.view, p + "ce_averageKey", "Avg");
		SetSwfVarStr(host.view, p + "ce_maxKey", "Max");
		if (st.visualPreset == 0)
		{
			SetSwfVarStr(host.view, p + "ce_betterWrapperStart", "<font size='16' color='#55EE88'><b>&#9650; +");
			SetSwfVarStr(host.view, p + "ce_betterWrapperEnd", "</b></font>");
			SetSwfVarStr(host.view, p + "ce_worseWrapperStart", "<font size='16' color='#FF5555'><b>&#9660; ");
			SetSwfVarStr(host.view, p + "ce_worseWrapperEnd", "</b></font>");
		}
		else
		{
			SetSwfVarStr(host.view, p + "ce_betterWrapperStart", "<font color='#66FF66'><b>&#8593; +");
			SetSwfVarStr(host.view, p + "ce_betterWrapperEnd", "</b></font>");
			SetSwfVarStr(host.view, p + "ce_worseWrapperStart", "<font color='#FF6666'><b>&#8595; ");
			SetSwfVarStr(host.view, p + "ce_worseWrapperEnd", "</b></font>");
		}
		SetSwfVarStr(host.view, p + "ce_normalWrapperStart", "<font color='#FFFFFF'>");
		SetSwfVarStr(host.view, p + "ce_normalWrapperEnd", "</font>");
		SetSwfVarStr(host.view, p + "ce_diffTypeWrapperStart", "<font color='#FFD700'>");
		SetSwfVarStr(host.view, p + "ce_diffTypeWrapperEnd", "</font>");
		SetSwfVarNum(host.view, p + "ce_diffOffset", 6.0);
		SetSwfVarNum(host.view, p + "ce_valueOffset", 4.0);
		SetSwfVarNum(host.view, p + "ce_columnTwoOffset", 140.0);
		SetSwfVarNum(host.view, p + "ce_SPACING_FROM_SELECTED", 5.0);
		SetSwfVarNum(host.view, p + "ce_SPACING_BETWEEN_EQUIPPED_X", 5.0);
		SetSwfVarNum(host.view, p + "ce_SPACING_BETWEEN_EQUIPPED_Y", 5.0);
		SetSwfVarNum(host.view, p + "ce_layout", (double)st.layout);
		SetSwfVarNum(host.view, p + "ce_SCROLL_SPEED", 100.0);
		SetSwfVarNum(host.view, p + "ce_SCROLL_DELAY", 2.5);
		SetSwfVarNum(host.view, p + "ce_alpha", (double)st.bgAlpha);
		SetSwfVarNum(host.view, p + "ce_scale", (double)st.scale);
		SetSwfVarNum(host.view, p + "ce_maxRows", (double)st.maxRows);

		host.view->Invoke((host.holderPath + ".getVariables").c_str(), nullptr, nullptr, 0);
	}

	static bool EnsureHolderLoaded(const HostInfo &host, const PendingState &st)
	{
		static GFxMovieView *s_lastView = nullptr;
		static std::string   s_lastMenu;
		static int           s_pathIdx = 0;
		static bool          s_loaded = false;
		static bool          s_failedAll = false;
		static DWORD         s_loadStartTick = 0;

		if (host.view != s_lastView || host.menuName != s_lastMenu)
		{
			s_lastView = host.view;
			s_lastMenu = host.menuName;
			s_pathIdx = 0;
			s_loaded = false;
			s_failedAll = false;
			s_loadStartTick = 0;
		}

		static const char *kPaths[3] = {
			"CompareEquipment_script.swf",
			"Interface/CompareEquipment_script.swf",
			"../CompareEquipment_script.swf"
		};

		GFxValue holder;
		if (host.view->GetVariable(&holder, host.holderPath.c_str()) && holder.IsObject())
		{
			GFxValue fn;
			if (holder.GetMember("showMenu", &fn) && fn.IsObject())
			{
				if (!s_loaded)
				{
					s_loaded = true;
					_MESSAGE("CEHolder carregado em %s ('%s')", host.menuName.c_str(), kPaths[s_pathIdx < 3 ? s_pathIdx : 0]);
				}
				return true;
			}
			if (s_loadStartTick != 0 && (GetTickCount() - s_loadStartTick) < 1200)
				return false;
			s_pathIdx++;
			if (s_pathIdx >= 3)
			{
				if (!s_failedAll)
				{
					s_failedAll = true;
					_MESSAGE("ERRO: CEHolder nao carregou em %s", host.menuName.c_str());
				}
				return false;
			}
		}

		if (s_failedAll)
			return false;

		PushConfigVarsOnHost(host, st);

		GFxValue createArgs[2];
		createArgs[0] = GFxValue("CEHolder");
		createArgs[1] = GFxValue(3999.0);
		host.view->Invoke((host.parentPath + ".createEmptyMovieClip").c_str(), nullptr, createArgs, 2);

		const char *path = kPaths[s_pathIdx];
		_MESSAGE("CEHolder: a carregar '%s' em %s", path, host.menuName.c_str());
		GFxValue loadArg(path);
		s_loadStartTick = GetTickCount();
		host.view->Invoke((host.holderPath + ".loadMovie").c_str(), nullptr, &loadArg, 1);
		return false;
	}

	static void MakeEntryObj(GFxMovieView *view, GFxValue &obj, const CEItemDetails &d)
	{
		view->CreateObject(&obj);
		obj.SetMember("iconLabel", GFxValue(d.iconLabel.c_str()));
		obj.SetMember("iconSource", GFxValue("skyui/icons_item_psychosteve.swf"));
		obj.SetMember("iconColor", GFxValue((double)0xFFFFFF));
	}

	class CompareUITask : public UIDelegate
	{
	public:
		virtual void Run() override
		{
			static CompareEquipmentMenuLE s_host;
			s_host.UI_Apply();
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
}

CompareEquipmentMenuLE::CompareEquipmentMenuLE()
{
	// Nao registamos menu proprio: o SWF corre dentro do menu ativo (SkyUI ou HUD Menu).
}

CompareEquipmentMenuLE::~CompareEquipmentMenuLE()
{
	CEBridge::SetCompareActive(false);
	if (ms_pSingleton == this)
		ms_pSingleton = nullptr;
}

UInt32 CompareEquipmentMenuLE::ProcessMessage(UIMessage *message)
{
	(void)message;
	return 2;
}

bool CompareEquipmentMenuLE::Install()
{
	_MESSAGE("CompareEquipmentLE: modo host no menu ativo ativado");
	return true;
}

bool CompareEquipmentMenuLE::SendRequestStart()
{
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
	int maxRows,
	int visualPreset)
{
	{
		BSSpinLockGuard guard(ms_lock);
		s_pending.show         = true;
		s_pending.actorName    = actorName;
		s_pending.selected     = selected;
		s_pending.equipped     = equipped;
		s_pending.offsetX      = offsetX;
		s_pending.offsetY      = offsetY;
		s_pending.scale        = scale;
		s_pending.bgAlpha      = bgAlpha;
		s_pending.layout       = layout;
		s_pending.maxRows      = maxRows;
		s_pending.visualPreset = visualPreset;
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
	HostInfo host;
	if (!ResolveActiveHost(host))
		return;

	PendingState st;
	{
		BSSpinLockGuard guard(ms_lock);
		st = s_pending;
	}

	if (!st.show)
	{
		host.view->Invoke((host.holderPath + ".hideAndReset").c_str(), nullptr, nullptr, 0);
		CEBridge::SetCompareActive(false);
		return;
	}

	static int s_loadRetries = 0;
	if (!EnsureHolderLoaded(host, st))
	{
		CEBridge::SetCompareActive(false);
		if (s_loadRetries < 10)
		{
			s_loadRetries++;
			QueueUI();
		}
		return;
	}
	s_loadRetries = 0;

	PushConfigVarsOnHost(host, st);
	host.view->Invoke((host.holderPath + ".reset").c_str(), nullptr, nullptr, 0);

	GFxValue actorArg(st.actorName.c_str());
	host.view->Invoke((host.holderPath + ".setActor").c_str(), nullptr, &actorArg, 1);

	GFxValue xy[2];
	xy[0] = GFxValue((double)st.offsetX);
	xy[1] = GFxValue((double)st.offsetY);
	host.view->Invoke((host.holderPath + ".SetXYOffsets").c_str(), nullptr, xy, 2);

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
		MakeEntryObj(host.view, entryObj, sel);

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
		host.view->Invoke((host.holderPath + ".populateSelectedArmorItemCard").c_str(), nullptr, args, 9);

		for (size_t i = 0; i < st.equipped.size(); ++i)
		{
			const CEItemDetails &eq = st.equipped[i];
			char eqArStr[32];
			sprintf_s(eqArStr, "%.0f", eq.armorRating);
			GFxValue eqEntry;
			MakeEntryObj(host.view, eqEntry, eq);
			GFxValue cArgs[7];
			cArgs[0] = GFxValue(eq.name.c_str());
			cArgs[1] = GFxValue(eq.slotText.c_str());
			cArgs[2] = GFxValue(eq.typeText.c_str());
			cArgs[3] = GFxValue(eqArStr);
			cArgs[4] = GFxValue((double)eq.value);
			cArgs[5] = GFxValue(eq.effects.c_str());
			cArgs[6] = eqEntry;
			host.view->Invoke((host.holderPath + ".createArmorComparisonItemCard").c_str(), nullptr, cArgs, 7);
		}
		GFxValue disp("DISPLAY");
		host.view->Invoke((host.holderPath + ".createArmorComparisonItemCard").c_str(), nullptr, &disp, 1);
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
		MakeEntryObj(host.view, entryObj, sel);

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
		host.view->Invoke((host.holderPath + ".populateSelectedWeaponItemCard").c_str(), nullptr, args, 15);

		for (size_t i = 0; i < st.equipped.size(); ++i)
		{
			const CEItemDetails &eq = st.equipped[i];
			char eqDmg[32], eqVal[32];
			sprintf_s(eqDmg, "%.0f", eq.damage);
			sprintf_s(eqVal, "%d", (int)eq.value);
			GFxValue eqEntry;
			MakeEntryObj(host.view, eqEntry, eq);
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
			host.view->Invoke((host.holderPath + ".createWeaponComparisonItemCard").c_str(), nullptr, cArgs, 10);
		}
		GFxValue disp("DISPLAY");
		host.view->Invoke((host.holderPath + ".createWeaponComparisonItemCard").c_str(), nullptr, &disp, 1);
	}
	else
	{
		CEBridge::SetCompareActive(false);
		return;
	}

	const bool showOk = host.view->Invoke((host.holderPath + ".showMenu").c_str(), nullptr, nullptr, 0);
	_MESSAGE("CompareEquipmentLE: showMenu(%s) item='%s' eq=%u ok=%d",
		host.menuName.c_str(), sel.name.c_str(), (unsigned)st.equipped.size(), showOk ? 1 : 0);
	{
		BSSpinLockGuard guard(ms_lock);
		s_isShowing = showOk;
	}
	CEBridge::SetCompareActive(showOk);
}
