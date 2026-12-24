#include "DetailsCard.h"
#include "CompareBridge.h"
#include "LootMenu.h"
#include "Settings.h"

#include <SKSE/PluginAPI.h>
#include <SKSE/DebugLog.h>
#include <SKSE/GameForms.h>
#include <SKSE/GameObjects.h>
#include <SKSE/GameExtraData.h>
#include <SKSE/GameRTTI.h>
#include <SKSE/Scaleform.h>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include <cmath>

bool IsUTF8(const char *str);	// UTF8.cpp

DetailsCardMenu *DetailsCardMenu::ms_pSingleton = nullptr;
BSSpinLock       DetailsCardMenu::ms_lock;

namespace
{
	const char kDetailsMenuName[] = "QuickLootDetails";
	const char kDetailsSwfName[]  = "QuickLootDetails";

	// Estado do ultimo cartao pedido para renderizar na thread de UI
	struct CardSnapshot
	{
		bool			show;
		bool			isWorld;
		bool			passiveInactive;
		UInt32			formID;
		UInt32			count;
		SInt32			value;
		double			weight;
		int				itemType;		// ItemData::Type
		int				panelType;		// 0=other, 1=armor, 2=weapon, 3=alchemy, 4=book, 8=ingredient
		bool			isStolen;
		bool			isEnchanted;
		bool			isQuest;
		bool			isBookRead;
		bool			isSkillBook;
		bool			isSpellTome;
		bool			isGold;
		SInt32			weaponDamage;
		SInt32			weaponDiff;
		bool			hasWeaponDiff;
		SInt32			armorRating;
		std::string		name;
		std::string		categoryText;
		std::string		iconLabel;
		UInt32			iconColor;
		std::string		detailText;
		std::string		compareText;
		std::string		effectsPlain;
		std::string		description;
		std::string		bookReadText;
		int				numIngredients;
		std::string		ingEffects[4];
		int				side;
		int				scale;
		int				bgOpacity;
		bool			showIcons;
		bool			showCompare;
		int				maxRows;
		bool			showPluginSource;
		bool			english;

		CardSnapshot() :
			show(false), isWorld(false), passiveInactive(false),
			formID(0), count(1), value(0), weight(0.0),
			itemType(0), panelType(0),
			isStolen(false), isEnchanted(false), isQuest(false),
			isBookRead(false), isSkillBook(false), isSpellTome(false), isGold(false),
			weaponDamage(0), weaponDiff(0), hasWeaponDiff(false), armorRating(0),
			iconColor(0xFFFFFF), numIngredients(0),
			side(2), scale(100), bgOpacity(70),
			showIcons(true), showCompare(true), maxRows(4), showPluginSource(false), english(true)
		{}
	};

	CardSnapshot s_pending;
	UInt32       s_lastWorldFormID = 0;
	UInt32       s_lastWorldRefID  = 0;
	bool         s_worldShowing    = false;
	bool         s_lootShowing     = false;
	volatile LONG s_externalCompareActive = 0;
	struct BridgeSelection
	{
		bool   valid;
		UInt32 formID;
		SInt32 count;
		SInt32 value;
		double weight;
		SInt32 isStolen;
		SInt32 isEnchanted;
		SInt32 isQuest;
		char   name[256];
	};
	BridgeSelection s_bridgeSel = { false, 0, 0, 0, 0.0, 0, 0, 0, { 0 } };
	BSSpinLock      s_bridgeLock;

	static int ClampInt(int v, int lo, int hi)
	{
		if (v < lo) return lo;
		if (v > hi) return hi;
		return v;
	}

	static void SetGFxStr(GFxMovieView *view, GFxValue &value, const char *str)
	{
		if (!str)
			str = "";

		UInt32 codePage = (Settings::bForceAnsi || !IsUTF8(str)) ? CP_ACP : CP_UTF8;
		if (codePage == CP_UTF8)
		{
			value.SetString(str);
			return;
		}

		const int bufSize = 128;
		int sizeUnicode = MultiByteToWideChar(codePage, 0, str, -1, nullptr, 0);
		if (sizeUnicode <= 0)
		{
			value.SetString(str);
			return;
		}

		if (sizeUnicode >= bufSize)
		{
			wchar_t *strUnicode = static_cast<wchar_t *>(FormHeap_Allocate(sizeof(wchar_t) * sizeUnicode));
			MultiByteToWideChar(codePage, 0, str, -1, strUnicode, sizeUnicode);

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
			char    strUTF8[bufSize * 6];
			MultiByteToWideChar(codePage, 0, str, -1, strUnicode, bufSize);
			WideCharToMultiByte(CP_UTF8, 0, strUnicode, sizeUnicode, strUTF8, sizeof(strUTF8), nullptr, nullptr);
			view->CreateString(&value, strUTF8);
		}
	}

	static const char *CategoryLabel(int itemType, bool english)
	{
		typedef ItemData T;
		if (itemType >= T::kType_DefaultWeapon && itemType <= T::kType_WeaponBolt)
		{
			if (itemType == T::kType_WeaponArrow || itemType == T::kType_WeaponBolt)
				return english ? "Ammo" : "Municao";
			return english ? "Weapon" : "Arma";
		}
		if (itemType >= T::kType_DefaultArmor && itemType <= T::kType_Circlet)
		{
			if (itemType == T::kType_ArmorAmulet || itemType == T::kType_ArmorRing || itemType == T::kType_Circlet)
				return english ? "Jewelry" : "Joalharia";
			if (itemType >= T::kType_ClothingBody && itemType <= T::kType_ClothingMask)
				return english ? "Clothing" : "Vestuario";
			return english ? "Armor" : "Armadura";
		}
		if (itemType == T::kType_DefaultScroll)
			return english ? "Scroll" : "Pergaminho";
		if (itemType >= T::kType_DefaultBook && itemType <= T::kType_BookMap)
			return english ? "Book" : "Livro";
		if (itemType >= T::kType_DefaultFood && itemType <= T::kType_FoodBeer)
			return english ? "Food" : "Comida";
		if (itemType == T::kType_DefaultIngredient)
			return english ? "Ingredient" : "Ingrediente";
		if (itemType == T::kType_DefaultKey || itemType == T::kType_KeyHouse)
			return english ? "Key" : "Chave";
		if (itemType >= T::kType_DefaultPotion && itemType <= T::kType_PotionShock)
			return (itemType == T::kType_PotionPoison) ? (english ? "Poison" : "Veneno") : (english ? "Potion" : "Pocao");
		if (itemType == T::kType_MiscSoulGem || (itemType >= T::kType_SoulGemEmpty && itemType <= T::kType_SoulGemAzura))
			return english ? "Soul Gem" : "Gema de Alma";
		if (itemType == T::kType_MiscGold || itemType == T::kType_MiscGoldSack)
			return english ? "Gold" : "Ouro";
		return english ? "Misc" : "Diversos";
	}

	static UInt32 ItemColorForCard(const CardSnapshot &c)
	{
		if (!Settings::bSmartItemColors)
			return 0xFFFFFF;

		typedef ItemData T;
		const double vpw = (c.weight > 0.0) ? ((double)c.value / c.weight) : ((c.value > 0) ? 1000.0 : 0.0);
		if (c.isQuest || c.itemType == T::kType_MiscArtifact || c.itemType == T::kType_MiscDragonClaw ||
			c.itemType == T::kType_SoulGemAzura || c.value >= 1000)
			return 0xFFD700;
		if (c.panelType == 4 && !c.isBookRead)
			return c.isSkillBook ? 0x66CCFF : 0x88CCFF;
		if ((c.panelType == 1 || c.panelType == 2) && c.isEnchanted)
			return 0xC59BFF;
		if (c.value >= 150 || (c.weight > 0.0 && vpw >= 10.0))
			return 0x98E698;
		if (c.value < 10 && c.weight > 0.0)
			return 0xA0A0A0;
		return 0xFFFFFF;
	}

	static std::string LimitLines(const std::string &text, int maxLines)
	{
		if (maxLines <= 0 || text.empty())
			return "";
		int lines = 1;
		for (size_t i = 0; i < text.size(); ++i)
		{
			if (text[i] == '\n')
			{
				if (lines >= maxLines)
					return text.substr(0, i);
				++lines;
			}
		}
		return text;
	}

	static void AppendFlag(std::string &out, const char *flag)
	{
		if (!flag || !flag[0])
			return;
		if (!out.empty())
			out += " | ";
		out += flag;
	}

	static void FillSnapshotFromForm(
		CardSnapshot &c,
		TESForm *form,
		UInt32 count,
		SInt32 value,
		double weight,
		int itemType,
		bool isStolen,
		bool isEnchanted,
		bool isQuest,
		const char *displayName,
		const char *iconLabel,
		bool isWorld)
	{
		c = CardSnapshot();
		c.show             = true;
		c.isWorld          = isWorld;
		c.formID           = form ? form->formID : 0;
		c.count            = (count > 0) ? count : 1;
		c.value            = value;
		c.weight           = weight;
		c.itemType         = itemType;
		c.isStolen         = isStolen;
		c.isEnchanted      = isEnchanted;
		c.isQuest          = isQuest;
		c.isGold           = (form && form->formID == 0x0000000F);
		c.name             = displayName ? displayName : "";
		c.iconLabel        = (iconLabel && iconLabel[0]) ? iconLabel : "default_misc";
		c.side             = Settings::iDetailsSide;
		c.scale            = ClampInt(Settings::iDetailsScale, 50, 200);
		c.bgOpacity        = ClampInt(Settings::iDetailsBgOpacity, 0, 100);
		c.showIcons        = Settings::bDetailsIcons;
		c.showCompare      = Settings::bDetailsCompare;
		c.maxRows          = ClampInt(Settings::iDetailsMaxRows, 1, 8);
		c.showPluginSource = Settings::bDetailsPluginSource;
		c.english          = (Settings::iLanguage == 0);
		c.categoryText     = CategoryLabel(itemType, c.english);

		if (form)
		{
			if (form->IsArmor())
			{
				c.panelType = 1;
				TESObjectARMO *armor = static_cast<TESObjectARMO *>(form);
				c.armorRating = (SInt32)(armor->armorValTimes100 / 100);
			}
			else if (form->IsWeapon())
			{
				c.panelType = 2;
				TESObjectWEAP *weap = static_cast<TESObjectWEAP *>(form);
				c.weaponDamage = (SInt32)weap->attackDamage;

				if (c.showCompare && g_thePlayer)
				{
					TESForm *eq = g_thePlayer->GetEquippedObject(false);
					if (eq && eq->IsWeapon())
					{
						TESObjectWEAP *eqW = static_cast<TESObjectWEAP *>(eq);
						c.weaponDiff = c.weaponDamage - (SInt32)eqW->attackDamage;
						c.hasWeaponDiff = true;
					}
				}
			}
			else if (form->Is(FormType::Potion))
			{
				c.panelType = 3;
				AlchemyItem *alch = static_cast<AlchemyItem *>(form);
				MagicItem::EffectItem *eff = alch->GetCostliestEffectItem(5, false);
				if (eff && eff->mgef)
				{
					TESFullName *fn = DYNAMIC_CAST<TESFullName *>(eff->mgef);
					if (fn && fn->GetFullName() && fn->GetFullName()[0])
					{
						char buf[256];
						if (eff->magnitude > 0.0f && eff->duration > 0)
							sprintf_s(buf, "%s (%.0f, %us)", fn->GetFullName(), eff->magnitude, (unsigned)eff->duration);
						else if (eff->magnitude > 0.0f)
							sprintf_s(buf, "%s (%.0f)", fn->GetFullName(), eff->magnitude);
						else
							sprintf_s(buf, "%s", fn->GetFullName());
						c.effectsPlain = buf;
					}
				}
			}
			else if (form->Is(FormType::Book))
			{
				c.panelType = 4;
				TESObjectBOOK *book = static_cast<TESObjectBOOK *>(form);
				c.isBookRead  = book->IsRead();
				c.isSkillBook = (book->data.flags & TESObjectBOOK::Data::kType_Skill) != 0;
				c.isSpellTome = (book->data.flags & TESObjectBOOK::Data::kType_Spell) != 0;

				if (c.isBookRead)
					c.bookReadText = c.english ? "Already read" : "Ja lido";
				else if (c.isSkillBook)
					c.bookReadText = c.english ? "Unread Skill Book" : "Livro de Pericia (nao lido)";
				else if (c.isSpellTome)
					c.bookReadText = c.english ? "Spell Tome" : "Tomo de Feitico";
				else
					c.bookReadText = c.english ? "Unread" : "Nao lido";
			}
			else if (form->Is(FormType::Ingredient))
			{
				c.panelType = 8;
				IngredientItem *ing = static_cast<IngredientItem *>(form);
				c.numIngredients = 4;
				for (int i = 0; i < 4; ++i)
				{
					MagicItem::EffectItem *eff = nullptr;
					if (ing->effectItemList.GetAt((UInt32)i, eff) && eff && eff->mgef)
					{
						TESFullName *fn = DYNAMIC_CAST<TESFullName *>(eff->mgef);
						if (fn && fn->GetFullName() && fn->GetFullName()[0])
						{
							if (ing->knownEffects & (1U << i))
								c.ingEffects[i] = fn->GetFullName();
						}
					}
				}
			}
		}

		c.iconColor = ItemColorForCard(c);

		// flags + comparacao + plugin
		std::string details;
		if (c.isQuest)     AppendFlag(details, c.english ? "Quest" : "Missao");
		if (c.isStolen)    AppendFlag(details, c.english ? "Stolen" : "Roubado");
		if (c.isEnchanted) AppendFlag(details, c.english ? "Enchanted" : "Encantado");

		if (c.hasWeaponDiff)
		{
			char cmp[32];
			if (c.weaponDiff > 0)
				sprintf_s(cmp, "(+%d)", (int)c.weaponDiff);
			else if (c.weaponDiff < 0)
				sprintf_s(cmp, "(%d)", (int)c.weaponDiff);
			else
				sprintf_s(cmp, "(=)");
			c.compareText = cmp;
			AppendFlag(details, c.english ? "vs Equipped" : "vs Equipado");
		}

		if (c.showPluginSource && form)
		{
			char modBuf[24];
			sprintf_s(modBuf, "Mod %02X", (unsigned)((form->formID >> 24) & 0xFF));
			AppendFlag(details, modBuf);
		}

		c.detailText = details;
		if (!c.effectsPlain.empty())
			c.effectsPlain = LimitLines(c.effectsPlain, c.maxRows);
		if (!c.description.empty())
			c.description = LimitLines(c.description, c.maxRows);
	}

	class DetailsUITask : public UIDelegate
	{
	public:
		virtual void Run() override
		{
			static DetailsCardMenu s_host;
			s_host.UI_Render();
		}
		virtual void Dispose() override
		{
			delete this;
		}
	};

	static void QueueDetailsRender()
	{
		const SKSEPlugin *plugin = SKSEPlugin::GetSingleton();
		if (!plugin)
			return;
		const SKSETaskInterface *task = plugin->GetInterface(SKSETaskInterface::Version_2);
		if (task)
			task->AddUITask(new DetailsUITask());
	}

	class AutoOpenDetailsSink : public BSTEventSink<MenuOpenCloseEvent>
	{
	public:
		EventResult ReceiveEvent(MenuOpenCloseEvent *evn, BSTEventSource<MenuOpenCloseEvent> *src) override
		{
			MenuManager *mm = MenuManager::GetSingleton();
			UIStringHolder *holder = UIStringHolder::GetSingleton();
			if (evn && holder && evn->menuName == holder->loadingMenu && !evn->opening)
			{
				if (DetailsCardMenu::GetSingleton() || DetailsCardMenu::SendRequestStart())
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
				AutoOpenDetailsSink *sink = new AutoOpenDetailsSink();
				if (sink)
					mm->BSTEventSource<MenuOpenCloseEvent>::AddEventSink(sink);
			}
		}
	};

	static bool IsWorldInspectableForm(TESForm *form)
	{
		if (!form)
			return false;
		return form->Is(FormType::Weapon) ||
			form->Is(FormType::Armor) ||
			form->Is(FormType::Book) ||
			form->Is(FormType::Potion) ||
			form->Is(FormType::Ingredient) ||
			form->Is(FormType::ScrollItem) ||
			form->Is(FormType::SoulGem) ||
			form->Is(FormType::Ammo) ||
			form->Is(FormType::Key) ||
			form->Is(FormType::Misc);
	}
}

// =====================================================================
// Host dentro do HUD Menu (mesma ideia dos widgets SkyUI / moreHUD)
// =====================================================================
static GFxMovieView *GetHUDView()
{
	MenuManager *mm = MenuManager::GetSingleton();
	if (!mm)
		return nullptr;
	UIStringHolder *h = UIStringHolder::GetSingleton();
	if (!h || !mm->IsMenuOpen(h->hudMenu))
		return nullptr;
	IMenu *hud = mm->GetMenu(h->hudMenu);
	return (hud && hud->view) ? hud->view : nullptr;
}

static bool EnsureDetailsHolderInHUD(GFxMovieView *hudView)
{
	static int s_pathIdx = 0;
	static bool s_loaded = false;
	static bool s_failedAll = false;
	static DWORD s_loadStartTick = 0;
	static GFxMovieView *s_lastHudView = nullptr;

	if (!hudView)
		return false;

	if (hudView != s_lastHudView)
	{
		s_lastHudView = hudView;
		s_loaded = false;
		s_failedAll = false;
		s_pathIdx = 0;
		s_loadStartTick = 0;
	}

	static const char *kPaths[3] = {
		"QuickLootDetails.swf",
		"Interface/QuickLootDetails.swf",
		"../QuickLootDetails.swf"
	};

	GFxValue holder;
	if (hudView->GetVariable(&holder, "_root.BLDetailsHolder") && holder.IsObject())
	{
		GFxValue fn;
		if (holder.GetMember("qldRender", &fn) && fn.IsObject())
		{
			if (!s_loaded)
			{
				s_loaded = true;
				_MESSAGE("BLDetailsHolder carregado no HUD ('%s')", kPaths[s_pathIdx < 3 ? s_pathIdx : 0]);
			}
			return true;
		}
		// Esperar ate 1200ms pelo loadMovie assincrono antes de tentar o proximo caminho
		if (s_loadStartTick != 0 && (GetTickCount() - s_loadStartTick) < 1200)
			return false;
		s_pathIdx++;
		if (s_pathIdx >= 3)
		{
			if (!s_failedAll)
			{
				s_failedAll = true;
				_MESSAGE("ERRO: BLDetailsHolder nao carregou no HUD");
			}
			return false;
		}
	}

	if (s_failedAll)
		return false;

	GFxValue createArgs[2];
	createArgs[0] = GFxValue("BLDetailsHolder");
	createArgs[1] = GFxValue(3900.0);
	hudView->Invoke("_root.createEmptyMovieClip", nullptr, createArgs, 2);

	const char *path = kPaths[s_pathIdx];
	_MESSAGE("BLDetailsHolder: a carregar '%s' no HUD", path);
	GFxValue loadArg(path);
	s_loadStartTick = GetTickCount();
	hudView->Invoke("_root.BLDetailsHolder.loadMovie", nullptr, &loadArg, 1);
	return false;
}

DetailsCardMenu::DetailsCardMenu()
{
	// Nao registamos mais menu proprio: o widget corre dentro do HUD Menu.
}

DetailsCardMenu::~DetailsCardMenu()
{
	if (ms_pSingleton == this)
		ms_pSingleton = nullptr;
}

UInt32 DetailsCardMenu::ProcessMessage(UIMessage *message)
{
	(void)message;
	return 2;
}

bool DetailsCardMenu::Install()
{
	// Nada a registar no MenuManager: host direto no HUD Menu
	_MESSAGE("DetailsCard: modo host no HUD Menu ativado");
	return true;
}

bool DetailsCardMenu::SendRequestStart()
{
	return true;
}

void DetailsCardMenu::UpdateFromLootMenu(
	const ItemData *item,
	TESObjectREFR *containerRef,
	bool isVisible,
	bool passiveInactive)
{
	CompareBridge::PublishSelection(item, isVisible);
	if (!Settings::bDetailsEnabled || CompareBridge::IsExternalCompareActive() || !isVisible || !item || !item->pEntry || !item->pEntry->baseForm)
	{
		if (s_lootShowing)
			Clear();
		return;
	}

	(void)containerRef;

	CardSnapshot snap;
	FillSnapshotFromForm(
		snap,
		item->pEntry->baseForm,
		item->GetCount(),
		item->GetValue(),
		item->GetWeight(),
		(int)item->GetType(),
		item->IsStolen(),
		item->IsEnchanted(),
		item->IsQuestItem(),
		item->GetName(),
		item->GetIcon(),
		false);
	snap.passiveInactive = passiveInactive;

	{
		BSSpinLockGuard guard(ms_lock);
		s_pending = snap;
		s_lootShowing = true;
		s_worldShowing = false;
	}

	QueueDetailsRender();
}

void DetailsCardMenu::HideOverlayOnly()
{
	{
		BSSpinLockGuard guard(ms_lock);
		s_pending.show = false;
		s_lootShowing = false;
		s_worldShowing = false;
		s_lastWorldFormID = 0;
		s_lastWorldRefID = 0;
	}

	QueueDetailsRender();
}

void DetailsCardMenu::Clear()
{
	CompareBridge::PublishSelection(nullptr, false);
	HideOverlayOnly();
}

void DetailsCardMenu::Tick()
{
	if (!Settings::bDetailsEnabled || !Settings::bDetailsWorld || CompareBridge::IsExternalCompareActive())
	{
		if (s_worldShowing)
			Clear();
		return;
	}

	LootMenu *loot = LootMenu::GetSingleton();
	if (loot && loot->IsVisible())
		return;

	MenuManager *mm = MenuManager::GetSingleton();
	if (!mm || mm->numPauseGame > 0 || mm->numStopCrosshairUpdate > 0)
	{
		if (s_worldShowing)
			Clear();
		return;
	}

	CrosshairRefHandleHolder *holder = CrosshairRefHandleHolder::GetSingleton();
	if (!holder)
	{
		if (s_worldShowing)
			Clear();
		return;
	}

	const RefHandle handle = holder->CrosshairRefHandle();
	if (handle == g_invalidRefHandle)
	{
		if (s_worldShowing)
			Clear();
		return;
	}

	TESObjectREFRPtr refPtr;
	if (!TESObjectREFR::LookupByHandle(handle, refPtr) || !refPtr || !refPtr->baseForm)
	{
		if (s_worldShowing)
			Clear();
		return;
	}

	TESObjectREFR *ref = refPtr;
	TESForm *base = ref->baseForm;
	if (!IsWorldInspectableForm(base))
	{
		if (s_worldShowing)
			Clear();
		return;
	}

	if (s_worldShowing && s_lastWorldRefID == ref->formID && s_lastWorldFormID == base->formID)
		return;

	s_lastWorldRefID  = ref->formID;
	s_lastWorldFormID = base->formID;

	TESFullName *fn = DYNAMIC_CAST<TESFullName *>(base);
	const char *name = (fn && fn->GetFullName() && fn->GetFullName()[0]) ? fn->GetFullName() : ref->GetReferenceName();
	if (!name || !name[0])
	{
		if (s_worldShowing)
			Clear();
		return;
	}

	SInt32 val = 0;
	TESValueForm *valForm = DYNAMIC_CAST<TESValueForm *>(base);
	if (valForm)
		val = (SInt32)valForm->value;

	double wt = 0.0;
	TESWeightForm *wtForm = DYNAMIC_CAST<TESWeightForm *>(base);
	if (wtForm)
		wt = (double)wtForm->weight;

	UInt32 count = 1;
	ExtraCount *exCount = ref->extraData.GetExtraData<ExtraCount>();
	if (exCount && exCount->count > 0)
		count = (UInt32)exCount->count;

	bool isStolen = ref->IsOffLimits();
	bool isEnchanted = false;
	if (base->IsWeapon() || base->IsArmor())
	{
		ExtraEnchantment *exEnch = ref->extraData.GetExtraData<ExtraEnchantment>();
		TESEnchantableForm *ef = DYNAMIC_CAST<TESEnchantableForm *>(base);
		isEnchanted = (exEnch && exEnch->enchant) || (ef && ef->enchantment);
	}

	const int itemType = ItemTypeOfForm(base);

	CardSnapshot snap;
	FillSnapshotFromForm(
		snap,
		base,
		count,
		val,
		wt,
		itemType,
		isStolen,
		isEnchanted,
		false,
		name,
		"default_misc",
		true);

	{
		BSSpinLockGuard guard(ms_lock);
		s_pending = snap;
		s_worldShowing = true;
		s_lootShowing = false;
	}

	QueueDetailsRender();
}

void DetailsCardMenu::UI_Render()
{
	GFxMovieView *hudView = GetHUDView();
	if (!hudView)
		return;

	if (!EnsureDetailsHolderInHUD(hudView))
		return;

	CardSnapshot c;
	{
		BSSpinLockGuard guard(ms_lock);
		c = s_pending;
	}

	// No QuickLoot, esconder cartao quando o item nao tiver detalhes extra
	// alem do que o QuickLoot ja mostra (evita ruido em Bucket, Septim, etc.)
	const bool hasExtra =
		(c.panelType == 1 || c.panelType == 2 || c.panelType == 3 || c.panelType == 4 || c.panelType == 8) ||
		c.hasWeaponDiff || c.isQuest || c.isStolen || c.isEnchanted ||
		!c.effectsPlain.empty() || !c.bookReadText.empty() || !c.detailText.empty();

	if (!c.show || !Settings::bDetailsEnabled || CompareBridge::IsExternalCompareActive() || (!c.isWorld && !hasExtra))
	{
		hudView->Invoke("_root.BLDetailsHolder.qldClear", nullptr, nullptr, 0);
		hudView->SetVariable("_root.BLDetailsHolder._visible", GFxValue(false));
		return;
	}

	GFxValue card;
	hudView->CreateObject(&card);

	GFxValue vName, vCat, vIcon, vDetail, vCmp, vEff, vDesc, vRead;
	SetGFxStr(hudView, vName, c.name.c_str());
	SetGFxStr(hudView, vCat, c.categoryText.c_str());
	SetGFxStr(hudView, vIcon, c.iconLabel.c_str());
	SetGFxStr(hudView, vDetail, c.detailText.c_str());
	SetGFxStr(hudView, vCmp, c.compareText.c_str());
	SetGFxStr(hudView, vEff, c.effectsPlain.c_str());
	SetGFxStr(hudView, vDesc, c.description.c_str());
	SetGFxStr(hudView, vRead, c.bookReadText.c_str());

	card.SetMember("name", vName);
	card.SetMember("count", GFxValue((double)c.count));
	card.SetMember("upperCaseName", GFxValue(false));
	card.SetMember("type", GFxValue((double)c.panelType));
	card.SetMember("weight", GFxValue(c.weight));
	card.SetMember("value", GFxValue((double)c.value));
	card.SetMember("gold001", GFxValue(c.isGold));
	card.SetMember("languageEnglish", GFxValue(c.english));
	card.SetMember("categoryText", vCat);
	card.SetMember("showCategory", GFxValue(true));
	card.SetMember("showIcons", GFxValue(c.showIcons));
	card.SetMember("iconLabel", vIcon);
	card.SetMember("iconColor", GFxValue((double)c.iconColor));
	card.SetMember("showEquipmentDetails", GFxValue(true));
	card.SetMember("showValueWeight", GFxValue(c.isWorld));
	card.SetMember("showPotionDetails", GFxValue(true));
	card.SetMember("showIngredientEffects", GFxValue(true));
	card.SetMember("detailText", vDetail);
	card.SetMember("equipmentCompareEn", vCmp);
	card.SetMember("effectsPlain", vEff);
	card.SetMember("description", vDesc);
	card.SetMember("bookReadText", vRead);

	if (c.panelType == 1)
		card.SetMember("armor", GFxValue((double)c.armorRating));
	if (c.panelType == 2)
		card.SetMember("damage", GFxValue((double)c.weaponDamage));
	if (c.panelType == 3)
	{
		GFxValue dk;
		SetGFxStr(hudView, dk, "alchemy");
		card.SetMember("displayKind", dk);
	}
	if (c.panelType == 8)
	{
		card.SetMember("numItemEffects", GFxValue((double)c.numIngredients));
		for (int i = 0; i < 4; ++i)
		{
			char key[16];
			sprintf_s(key, "itemEffect%d", i);
			GFxValue ie;
			SetGFxStr(hudView, ie, c.ingEffects[i].c_str());
			card.SetMember(key, ie);
		}
	}

	const double scale = (double)c.scale / 100.0;
	const double cardW = 290.0;
	double cardH = 128.0;
	if (c.panelType == 8)
		cardH = 175.0;
	else if (!c.effectsPlain.empty() || !c.bookReadText.empty())
		cardH = 152.0;

	const double bgOpacity = (double)c.bgOpacity / 100.0;
	const double textOpacity = c.passiveInactive
		? ((double)Settings::iAlphaPassive / 100.0)
		: ((double)Settings::iAlphaNormal / 100.0);

	double x = 495.0;
	double y = 515.0;

	if (!c.isWorld)
	{
		const double baseOffsetX = (double)Settings::iOffsetX;
		const double baseOffsetY = (double)Settings::iOffsetY;
		if (c.side == 0)
		{
			x = 640.0 + baseOffsetX - (cardW * scale) - 24.0;
			y = 360.0 + baseOffsetY;
		}
		else if (c.side == 1)
		{
			x = 640.0 + baseOffsetX + 330.0;
			y = 360.0 + baseOffsetY;
		}
		else
		{
			x = 640.0 + baseOffsetX;
			y = 360.0 + baseOffsetY + 265.0;
		}
	}
	else
	{
		x = 640.0 - (cardW * scale) * 0.5;
		y = 515.0;
	}

	if (x < 12.0) x = 12.0;
	if (y < 12.0) y = 12.0;
	if (x + cardW * scale > 1268.0) x = 1268.0 - cardW * scale;
	if (y + cardH * scale > 708.0)  y = 708.0  - cardH * scale;

	GFxValue args[10];
	args[0] = GFxValue(true);
	args[1] = card;
	args[2] = GFxValue(x);
	args[3] = GFxValue(y);
	args[4] = GFxValue(cardW);
	args[5] = GFxValue(scale);
	args[6] = GFxValue(18.0);
	args[7] = GFxValue(bgOpacity);
	args[8] = GFxValue(textOpacity);
	args[9] = GFxValue(cardH);

	hudView->SetVariable("_root.BLDetailsHolder._visible", GFxValue(true));
	GFxValue ret;
	const bool invokeOk = hudView->Invoke("_root.BLDetailsHolder.qldRender", &ret, args, 10);
	static bool s_loggedFirst = false;
	if (!s_loggedFirst || !invokeOk)
	{
		s_loggedFirst = true;
		_MESSAGE("DetailsCard(HUD): item=%s x=%.0f y=%.0f scale=%.2f ok=%d",
			c.name.c_str(), x, y, scale, invokeOk ? 1 : 0);
	}
}

// =====================================================================
// Ponte exportada para CompareEquipmentLE.dll
// =====================================================================
namespace CompareBridge
{
	void PublishSelection(const ItemData *item, bool visible)
	{
		BSSpinLockGuard guard(s_bridgeLock);
		if (!visible || !item || !item->pEntry || !item->pEntry->baseForm)
		{
			s_bridgeSel.valid = false;
			s_bridgeSel.formID = 0;
			s_bridgeSel.name[0] = '\0';
			return;
		}
		s_bridgeSel.valid       = true;
		s_bridgeSel.formID      = item->pEntry->baseForm->formID;
		s_bridgeSel.count       = (SInt32)item->GetCount();
		s_bridgeSel.value       = (SInt32)item->GetValue();
		s_bridgeSel.weight      = item->GetWeight();
		s_bridgeSel.isStolen    = item->IsStolen() ? 1 : 0;
		s_bridgeSel.isEnchanted = item->IsEnchanted() ? 1 : 0;
		s_bridgeSel.isQuest     = item->IsQuestItem() ? 1 : 0;
		const char *nm = item->GetName();
		strncpy_s(s_bridgeSel.name, nm ? nm : "", _TRUNCATE);
	}

	bool IsExternalCompareActive()
	{
		return InterlockedCompareExchange(&s_externalCompareActive, 0, 0) != 0;
	}
}

extern "C" __declspec(dllexport) int __cdecl BL_GetSelectedItem(
	UInt32 *outFormID,
	SInt32 *outCount,
	SInt32 *outValue,
	double *outWeight,
	SInt32 *outIsStolen,
	SInt32 *outIsEnchanted,
	SInt32 *outIsQuest,
	char   *outName,
	SInt32  nameCap)
{
	BSSpinLockGuard guard(s_bridgeLock);
	if (!s_bridgeSel.valid || s_bridgeSel.formID == 0)
		return 0;

	if (outFormID)      *outFormID      = s_bridgeSel.formID;
	if (outCount)       *outCount       = s_bridgeSel.count;
	if (outValue)       *outValue       = s_bridgeSel.value;
	if (outWeight)      *outWeight      = s_bridgeSel.weight;
	if (outIsStolen)    *outIsStolen    = s_bridgeSel.isStolen;
	if (outIsEnchanted) *outIsEnchanted = s_bridgeSel.isEnchanted;
	if (outIsQuest)     *outIsQuest     = s_bridgeSel.isQuest;
	if (outName && nameCap > 0)
		strncpy_s(outName, (size_t)nameCap, s_bridgeSel.name, _TRUNCATE);
	return 1;
}

extern "C" __declspec(dllexport) void __cdecl BL_SetCompareActive(int active)
{
	const LONG val = active ? 1 : 0;
	const LONG prev = InterlockedExchange(&s_externalCompareActive, val);
	if (prev != val)
	{
		_MESSAGE("DetailsCard: BL_SetCompareActive(%d)", (int)val);
		if (val)
			DetailsCardMenu::HideOverlayOnly();
	}
}
