#include "CECore.h"
#include "CEBridge.h"
#include "CEMenuLE.h"

#include <SKSE/DebugLog.h>
#include <SKSE/GameForms.h>
#include <SKSE/GameObjects.h>
#include <SKSE/GameMenus.h>
#include <SKSE/GameReferences.h>
#include <SKSE/GameExtraData.h>
#include <SKSE/GameRTTI.h>
#include <SKSE/Scaleform.h>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <Xinput.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace CECore
{
	Config g_cfg;

	static const char *IniPath()
	{
		static char path[MAX_PATH] = "";
		if (!path[0])
		{
			HMODULE hm = nullptr;
			if (GetModuleHandleExA(
				GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				(LPCSTR)&IniPath, &hm) && hm && GetModuleFileNameA(hm, path, MAX_PATH))
			{
				char *dot = strrchr(path, '.');
				if (dot)
					strcpy_s(dot, (size_t)(path + MAX_PATH - dot), ".ini");
				else
					strcat_s(path, MAX_PATH, ".ini");
			}
			else
			{
				strcpy_s(path, MAX_PATH, "Data\\SKSE\\Plugins\\CompareEquipmentLE.ini");
			}
		}
		return path;
	}

	static void WriteInt(const char *sec, const char *key, int val, const char *path)
	{
		char buf[32];
		sprintf_s(buf, "%d", val);
		WritePrivateProfileStringA(sec, key, buf, path);
	}

	void LoadConfig()
	{
		const char *p = IniPath();
		g_cfg.bEnabled          = GetPrivateProfileIntA("General", "bEnabled", 1, p) != 0;
		g_cfg.bUseIcons         = GetPrivateProfileIntA("General", "bUseIcons", 1, p) != 0;
		g_cfg.iMaxRows          = GetPrivateProfileIntA("General", "iMaxRows", 4, p);
		g_cfg.iLayout           = GetPrivateProfileIntA("General", "iLayout", 0, p);
		g_cfg.iScale            = GetPrivateProfileIntA("General", "iScale", 100, p);
		g_cfg.iBgAlpha          = GetPrivateProfileIntA("General", "iBgAlpha", 88, p);
		g_cfg.iVisualPreset     = GetPrivateProfileIntA("General", "iVisualPreset", 0, p);
		g_cfg.bDynamicUpdate    = GetPrivateProfileIntA("General", "bDynamicUpdate", 1, p) != 0;

		g_cfg.bInMenuEnabled    = GetPrivateProfileIntA("InMenu", "bEnabled", 1, p) != 0;
		g_cfg.iInMenuOffsetX    = GetPrivateProfileIntA("InMenu", "iOffsetX", 590, p);
		g_cfg.iInMenuOffsetY    = GetPrivateProfileIntA("InMenu", "iOffsetY", 250, p);

		g_cfg.bOutOfMenuEnabled = GetPrivateProfileIntA("OutOfMenu", "bEnabled", 1, p) != 0;
		g_cfg.bToggleMode       = GetPrivateProfileIntA("OutOfMenu", "bToggleMode", 1, p) != 0;
		g_cfg.iOutMenuOffsetX   = GetPrivateProfileIntA("OutOfMenu", "iOffsetX", 450, p);
		g_cfg.iOutMenuOffsetY   = GetPrivateProfileIntA("OutOfMenu", "iOffsetY", 250, p);

		g_cfg.bUseBetterLooting = GetPrivateProfileIntA("BetterLooting", "bEnabled", 1, p) != 0;
		g_cfg.iBLOffsetX        = GetPrivateProfileIntA("BetterLooting", "iOffsetX", 120, p);
		g_cfg.iBLOffsetY        = GetPrivateProfileIntA("BetterLooting", "iOffsetY", 320, p);

		g_cfg.iCompareKeyVK     = GetPrivateProfileIntA("Controls", "iCompareKeyVK", 'V', p);
		g_cfg.iHoldDurationMs   = GetPrivateProfileIntA("Controls", "iHoldDurationMs", 500, p);
		g_cfg.iReloadHoldMs     = GetPrivateProfileIntA("Controls", "iReloadHoldMs", 3000, p);
		g_cfg.iPadMask          = GetPrivateProfileIntA("Controls", "iPadMask", 0x0004, p);

		if (g_cfg.iScale < 50) g_cfg.iScale = 50;
		if (g_cfg.iScale > 200) g_cfg.iScale = 200;
		if (g_cfg.iBgAlpha < 0) g_cfg.iBgAlpha = 0;
		if (g_cfg.iBgAlpha > 100) g_cfg.iBgAlpha = 100;
		if (g_cfg.iMaxRows < 1) g_cfg.iMaxRows = 1;
		if (g_cfg.iMaxRows > 4) g_cfg.iMaxRows = 4;
		if (g_cfg.iLayout < 0 || g_cfg.iLayout > 2) g_cfg.iLayout = 0;

		_MESSAGE("CompareEquipmentLE: config carregada (VK=%d, scale=%d, alpha=%d, inMenu=%d, world=%d, BL=%d)",
			g_cfg.iCompareKeyVK, g_cfg.iScale, g_cfg.iBgAlpha,
			g_cfg.bInMenuEnabled ? 1 : 0, g_cfg.bOutOfMenuEnabled ? 1 : 0, g_cfg.bUseBetterLooting ? 1 : 0);
	}

	void SaveConfig()
	{
		const char *p = IniPath();
		WriteInt("General", "bEnabled", g_cfg.bEnabled ? 1 : 0, p);
		WriteInt("General", "bUseIcons", g_cfg.bUseIcons ? 1 : 0, p);
		WriteInt("General", "iMaxRows", g_cfg.iMaxRows, p);
		WriteInt("General", "iLayout", g_cfg.iLayout, p);
		WriteInt("General", "iScale", g_cfg.iScale, p);
		WriteInt("General", "iBgAlpha", g_cfg.iBgAlpha, p);
		WriteInt("General", "iVisualPreset", g_cfg.iVisualPreset, p);
		WriteInt("General", "bDynamicUpdate", g_cfg.bDynamicUpdate ? 1 : 0, p);

		WriteInt("InMenu", "bEnabled", g_cfg.bInMenuEnabled ? 1 : 0, p);
		WriteInt("InMenu", "iOffsetX", g_cfg.iInMenuOffsetX, p);
		WriteInt("InMenu", "iOffsetY", g_cfg.iInMenuOffsetY, p);

		WriteInt("OutOfMenu", "bEnabled", g_cfg.bOutOfMenuEnabled ? 1 : 0, p);
		WriteInt("OutOfMenu", "bToggleMode", g_cfg.bToggleMode ? 1 : 0, p);
		WriteInt("OutOfMenu", "iOffsetX", g_cfg.iOutMenuOffsetX, p);
		WriteInt("OutOfMenu", "iOffsetY", g_cfg.iOutMenuOffsetY, p);

		WriteInt("BetterLooting", "bEnabled", g_cfg.bUseBetterLooting ? 1 : 0, p);
		WriteInt("BetterLooting", "iOffsetX", g_cfg.iBLOffsetX, p);
		WriteInt("BetterLooting", "iOffsetY", g_cfg.iBLOffsetY, p);

		WriteInt("Controls", "iCompareKeyVK", g_cfg.iCompareKeyVK, p);
		WriteInt("Controls", "iHoldDurationMs", g_cfg.iHoldDurationMs, p);
		WriteInt("Controls", "iReloadHoldMs", g_cfg.iReloadHoldMs, p);
		WriteInt("Controls", "iPadMask", g_cfg.iPadMask, p);
	}

	static const char *SlotNames(TESObjectARMO *armor, std::string &out)
	{
		out.clear();
		struct PartPair { UInt32 mask; const char *name; };
		static const PartPair kParts[] = {
			{ BGSBipedObjectForm::kPart_Head,     "Head" },
			{ BGSBipedObjectForm::kPart_Hair,     "Hair" },
			{ BGSBipedObjectForm::kPart_Body,     "Body" },
			{ BGSBipedObjectForm::kPart_Hands,    "Hands" },
			{ BGSBipedObjectForm::kPart_Forearms, "Forearms" },
			{ BGSBipedObjectForm::kPart_Amulet,   "Amulet" },
			{ BGSBipedObjectForm::kPart_Ring,     "Ring" },
			{ BGSBipedObjectForm::kPart_Feet,     "Feet" },
			{ BGSBipedObjectForm::kPart_Calves,   "Calves" },
			{ BGSBipedObjectForm::kPart_Shield,   "Shield" },
			{ BGSBipedObjectForm::kPart_Circlet,  "Circlet" },
			{ BGSBipedObjectForm::kPart_Ears,     "Ears" },
		};
		for (size_t i = 0; i < sizeof(kParts) / sizeof(kParts[0]); ++i)
		{
			if (armor->HasPartOf(kParts[i].mask))
			{
				if (!out.empty()) out += ", ";
				out += kParts[i].name;
			}
		}
		if (out.empty()) out = "Armor";
		return out.c_str();
	}

	static const char *GetWeaponIconLabel(TESObjectWEAP *weap, const char *&outTypeText)
	{
		outTypeText = "Weapon";
		if (!weap)
			return "default_weapon";
		switch (weap->type())
		{
		case TESObjectWEAP::GameData::kType_OneHandSword:
			outTypeText = "Sword";
			return "weapon_sword";
		case TESObjectWEAP::GameData::kType_OneHandDagger:
			outTypeText = "Dagger";
			return "weapon_dagger";
		case TESObjectWEAP::GameData::kType_OneHandAxe:
			outTypeText = "War Axe";
			return "weapon_waraxe";
		case TESObjectWEAP::GameData::kType_OneHandMace:
			outTypeText = "Mace";
			return "weapon_mace";
		case TESObjectWEAP::GameData::kType_TwoHandSword:
			outTypeText = "Greatsword";
			return "weapon_greatsword";
		case TESObjectWEAP::GameData::kType_TwoHandAxe:
		{
			static BGSKeyword *kwWarhammer = (BGSKeyword *)TESForm::LookupByID(0x06D930);
			if (kwWarhammer && static_cast<BGSKeywordForm *>(weap)->HasKeyword(kwWarhammer))
			{
				outTypeText = "Warhammer";
				return "weapon_hammer";
			}
			outTypeText = "Battleaxe";
			return "weapon_battleaxe";
		}
		case TESObjectWEAP::GameData::kType_Bow:
			outTypeText = "Bow";
			return "weapon_bow";
		case TESObjectWEAP::GameData::kType_Staff:
			outTypeText = "Staff";
			return "weapon_staff";
		case TESObjectWEAP::GameData::kType_CrossBow:
			outTypeText = "Crossbow";
			return "weapon_crossbow";
		default:
			return "default_weapon";
		}
	}

	static const char *GetArmorIconLabel(TESObjectARMO *armor)
	{
		if (!armor)
			return "default_armor";

		static const char *kLight[8] = {
			"lightarmor_body", "lightarmor_head", "lightarmor_hands", "lightarmor_forearms",
			"lightarmor_feet", "lightarmor_calves", "lightarmor_shield", "lightarmor_mask"
		};
		static const char *kHeavy[8] = {
			"armor_body", "armor_head", "armor_hands", "armor_forearms",
			"armor_feet", "armor_calves", "armor_shield", "armor_mask"
		};
		static const char *kCloth[8] = {
			"clothing_body", "clothing_head", "clothing_hands", "clothing_forearms",
			"clothing_feet", "clothing_calves", "clothing_shield", "clothing_mask"
		};

		const char **table = nullptr;
		if (armor->IsLightArmor())
			table = kLight;
		else if (armor->IsHeavyArmor())
			table = kHeavy;
		else
		{
			static BGSKeyword *kwJewelry = (BGSKeyword *)TESForm::LookupByID(0x08F95A);
			if (kwJewelry && static_cast<BGSKeywordForm *>(armor)->HasKeyword(kwJewelry))
			{
				if (armor->HasPartOf(BGSBipedObjectForm::kPart_Amulet)) return "armor_amulet";
				if (armor->HasPartOf(BGSBipedObjectForm::kPart_Ring)) return "armor_ring";
				if (armor->HasPartOf(BGSBipedObjectForm::kPart_Circlet)) return "armor_circlet";
				return "default_armor";
			}
			table = kCloth;
		}

		if (armor->HasPartOf(BGSBipedObjectForm::kPart_Body | BGSBipedObjectForm::kPart_Tail)) return table[0];
		if (armor->HasPartOf(BGSBipedObjectForm::kPart_Head | BGSBipedObjectForm::kPart_Hair | BGSBipedObjectForm::kPart_LongHair))
		{
			if (armor->formID >= 0x061C8B && armor->formID < 0x061CD7)
				return table[7];
			return table[1];
		}
		if (armor->HasPartOf(BGSBipedObjectForm::kPart_Hands)) return table[2];
		if (armor->HasPartOf(BGSBipedObjectForm::kPart_Forearms)) return table[3];
		if (armor->HasPartOf(BGSBipedObjectForm::kPart_Feet)) return table[4];
		if (armor->HasPartOf(BGSBipedObjectForm::kPart_Calves)) return table[5];
		if (armor->HasPartOf(BGSBipedObjectForm::kPart_Shield)) return table[6];
		return "default_armor";
	}

	static bool ExtractEffects(TESForm *form, std::string &out)
	{
		out.clear();
		if (!form)
			return false;
		TESEnchantableForm *ef = DYNAMIC_CAST<TESEnchantableForm *>(form);
		if (!ef || !ef->enchantment)
			return false;

		EnchantmentItem *ench = ef->enchantment;
		const UInt32 count = ench->effectItemList.size();
		const int maxRows = (g_cfg.iMaxRows > 0) ? g_cfg.iMaxRows : 4;
		int added = 0;
		for (UInt32 i = 0; i < count && added < maxRows; ++i)
		{
			MagicItem::EffectItem *eff = nullptr;
			if (!ench->effectItemList.GetAt(i, eff) || !eff || !eff->mgef)
				continue;
			TESFullName *fn = DYNAMIC_CAST<TESFullName *>(eff->mgef);
			if (!fn || !fn->GetFullName() || !fn->GetFullName()[0])
				continue;

			char buf[160];
			if (eff->magnitude > 0.0f && eff->duration > 0)
				sprintf_s(buf, "%s %.0f (%us)", fn->GetFullName(), eff->magnitude, (unsigned)eff->duration);
			else if (eff->magnitude > 0.0f)
				sprintf_s(buf, "%s %.0f", fn->GetFullName(), eff->magnitude);
			else
				sprintf_s(buf, "%s", fn->GetFullName());

			if (!out.empty())
				out += "\n";
			out += buf;
			added++;
		}
		return !out.empty();
	}

	static UInt32 GetQualityColor(SInt32 value, bool isEnchanted)
	{
		if (value >= 1000) return 0xFFAA33;                // Legendary (amber)
		if (value >= 400 || (isEnchanted && value >= 250))
			return 0xCC77FF;                               // Epic (purple)
		if (isEnchanted || value >= 150) return 0x55AAFF;  // Rare (blue)
		if (value >= 50) return 0x55EE88;                  // Uncommon (green)
		return 0xFFFFFF;                                   // Common (white)
	}

	static void FillDetails(CEItemDetails &d, TESForm *form, SInt32 value, const char *overrideName, const char *slotOverride)
	{
		d = CEItemDetails();
		if (!form)
			return;

		d.valid = true;
		d.value = value;
		const bool isEnchanted = ExtractEffects(form, d.effects);
		d.iconColor = GetQualityColor(value, isEnchanted);
		if (overrideName && overrideName[0])
			d.name = overrideName;
		else
		{
			TESFullName *fn = DYNAMIC_CAST<TESFullName *>(form);
			d.name = (fn && fn->GetFullName()) ? fn->GetFullName() : "";
		}

		if (form->IsWeapon())
		{
			TESObjectWEAP *w = static_cast<TESObjectWEAP *>(form);
			const char *typeText = "Weapon";
			d.isWeapon  = true;
			d.damage    = (double)w->attackDamage;
			d.crit      = (double)w->critDamage();
			d.speed     = (double)w->speed();
			d.stagger   = (double)w->stagger();
			d.reach     = (double)w->reach();
			d.slotText  = (slotOverride && slotOverride[0]) ? slotOverride : "Weapon";
			d.iconLabel = GetWeaponIconLabel(w, typeText);
			d.typeText  = typeText;
		}
		else if (form->IsArmor())
		{
			TESObjectARMO *a = static_cast<TESObjectARMO *>(form);
			d.isArmor     = true;
			d.armorRating = (double)(a->armorValTimes100 / 100);
			SlotNames(a, d.slotText);
			if (a->IsLightArmor())
				d.typeText = "Light Armor";
			else if (a->IsHeavyArmor())
				d.typeText = "Heavy Armor";
			else
				d.typeText = "Clothing";
			d.iconLabel = GetArmorIconLabel(a);
		}
	}

	static void GatherEquipped(Actor *actor, TESForm *selectedForm, std::vector<CEItemDetails> &outEq)
	{
		outEq.clear();
		if (!actor || !selectedForm)
			return;

		if (selectedForm->IsWeapon())
		{
			TESForm *rh = actor->GetEquippedObject(false);
			if (rh && rh->IsWeapon())
			{
				TESValueForm *vf = DYNAMIC_CAST<TESValueForm *>(rh);
				CEItemDetails d;
				FillDetails(d, rh, vf ? (SInt32)vf->value : 0, nullptr, "Right Hand");
				outEq.push_back(d);
			}
			TESForm *lh = actor->GetEquippedObject(true);
			if (lh && lh->IsWeapon() && lh != rh)
			{
				TESValueForm *vf = DYNAMIC_CAST<TESValueForm *>(lh);
				CEItemDetails d;
				FillDetails(d, lh, vf ? (SInt32)vf->value : 0, nullptr, "Left Hand");
				outEq.push_back(d);
			}
			return;
		}

		if (selectedForm->IsArmor())
		{
			TESObjectARMO *selArmor = static_cast<TESObjectARMO *>(selectedForm);
			static const UInt32 kParts[] = {
				BGSBipedObjectForm::kPart_Body, BGSBipedObjectForm::kPart_Head,
				BGSBipedObjectForm::kPart_Hair, BGSBipedObjectForm::kPart_Hands,
				BGSBipedObjectForm::kPart_Forearms, BGSBipedObjectForm::kPart_Feet,
				BGSBipedObjectForm::kPart_Calves, BGSBipedObjectForm::kPart_Shield,
				BGSBipedObjectForm::kPart_Amulet, BGSBipedObjectForm::kPart_Ring,
				BGSBipedObjectForm::kPart_Circlet, BGSBipedObjectForm::kPart_Ears
			};
			UInt32 targetMask = 0;
			for (size_t i = 0; i < sizeof(kParts) / sizeof(kParts[0]); ++i)
			{
				if (selArmor->HasPartOf(kParts[i]))
					targetMask |= kParts[i];
			}
			if (!targetMask)
				return;

			ExtraContainerChanges *ex = actor->extraData.GetExtraData<ExtraContainerChanges>();
			InventoryChanges *ch = ex ? ex->changes : nullptr;
			if (!ch || !ch->entryList)
				return;

			for (InventoryEntryData *entry : *ch->entryList)
			{
				if (!entry || !entry->baseForm || !entry->baseForm->IsArmor() || !entry->extraList)
					continue;
				bool worn = false;
				for (BaseExtraList *xl : *entry->extraList)
				{
					if (xl && (xl->HasType<ExtraWorn>() || xl->HasType<ExtraWornLeft>()))
					{
						worn = true;
						break;
					}
				}
				if (!worn)
					continue;
				TESObjectARMO *eqArmor = static_cast<TESObjectARMO *>(entry->baseForm);
				if (eqArmor->HasPartOf(targetMask))
				{
					TESValueForm *vf = DYNAMIC_CAST<TESValueForm *>(eqArmor);
					CEItemDetails d;
					FillDetails(d, eqArmor, vf ? (SInt32)vf->value : 0, nullptr, nullptr);
					outEq.push_back(d);
				}
			}
		}
	}

	static bool TryReadSelectedFromItemMenu(const char *menuName, TESForm *&outForm, SInt32 &outVal)
	{
		MenuManager *mm = MenuManager::GetSingleton();
		if (!mm || !mm->IsMenuOpen(menuName))
			return false;

		IMenu *menu = mm->GetMenu(menuName);
		if (!menu || !menu->view)
			return false;

		GFxValue entry;
		if (!menu->view->GetVariable(&entry, "_root.Menu_mc.inventoryLists.itemList.selectedEntry"))
			return false;
		if (!entry.IsObject())
			return false;

		GFxValue fidVal;
		if (!entry.GetMember("formId", &fidVal) || !fidVal.IsNumber())
			return false;

		const UInt32 fid = (UInt32)fidVal.GetNumber();
		TESForm *f = TESForm::LookupByID(fid);
		if (!f)
			return false;

		outForm = f;
		TESValueForm *vf = DYNAMIC_CAST<TESValueForm *>(f);
		outVal = vf ? (SInt32)vf->value : 0;
		return true;
	}

	static bool IsBlockingMenuOpen(MenuManager *mm)
	{
		if (!mm)
			return true;
		UIStringHolder *h = UIStringHolder::GetSingleton();
		if (!h)
			return false;
		return mm->IsMenuOpen(h->mainMenu) ||
			mm->IsMenuOpen(h->loadingMenu) ||
			mm->IsMenuOpen(h->console) ||
			mm->IsMenuOpen(h->journalMenu) ||
			mm->IsMenuOpen(h->mapMenu) ||
			mm->IsMenuOpen(h->tweenMenu);
	}

	static UInt32 s_lastShownFormID = 0;

	static bool ResolveCurrentTarget(TESForm *&outForm, SInt32 &outVal, const char *&outName, int &outX, int &outY)
	{
		outForm = nullptr;
		outVal = 0;
		outName = nullptr;
		outX = g_cfg.iOutMenuOffsetX;
		outY = g_cfg.iOutMenuOffsetY;

		MenuManager *mm = MenuManager::GetSingleton();
		if (!mm || IsBlockingMenuOpen(mm))
			return false;

		if (g_cfg.bInMenuEnabled)
		{
			static const char *kMenus[4] = { "InventoryMenu", "ContainerMenu", "BarterMenu", "GiftMenu" };
			for (int i = 0; i < 4; ++i)
			{
				if (TryReadSelectedFromItemMenu(kMenus[i], outForm, outVal))
				{
					outX = g_cfg.iInMenuOffsetX;
					outY = g_cfg.iInMenuOffsetY;
					break;
				}
			}
		}

		CEBridge::SelectedItem blItem;
		if (!outForm && g_cfg.bUseBetterLooting && CEBridge::GetSelectedLootItem(blItem))
		{
			outForm = TESForm::LookupByID(blItem.formID);
			outVal = blItem.value;
			outName = blItem.name;
			outX = g_cfg.iBLOffsetX;
			outY = g_cfg.iBLOffsetY;
		}

		if (!outForm && g_cfg.bOutOfMenuEnabled && mm->numPauseGame == 0)
		{
			CrosshairRefHandleHolder *holder = CrosshairRefHandleHolder::GetSingleton();
			if (holder && holder->CrosshairRefHandle() != g_invalidRefHandle)
			{
				TESObjectREFRPtr refPtr;
				if (TESObjectREFR::LookupByHandle(holder->CrosshairRefHandle(), refPtr) && refPtr && refPtr->baseForm)
				{
					outForm = refPtr->baseForm;
					TESValueForm *vf = DYNAMIC_CAST<TESValueForm *>(outForm);
					outVal = vf ? (SInt32)vf->value : 0;
					outName = refPtr->GetReferenceName();
				}
			}
		}

		return (outForm && (outForm->IsWeapon() || outForm->IsArmor()));
	}

	static bool BuildAndShowComparison()
	{
		MenuManager *mm = MenuManager::GetSingleton();
		if (!mm || IsBlockingMenuOpen(mm))
			return false;

		TESForm *selForm = nullptr;
		SInt32 val = 0;
		const char *nm = nullptr;
		int ox = g_cfg.iOutMenuOffsetX;
		int oy = g_cfg.iOutMenuOffsetY;

		// 1) Em menus do SkyUI / jogo (Inventory, Container, Barter, Gift)
		if (g_cfg.bInMenuEnabled)
		{
			static const char *kMenus[4] = { "InventoryMenu", "ContainerMenu", "BarterMenu", "GiftMenu" };
			for (int i = 0; i < 4; ++i)
			{
				if (TryReadSelectedFromItemMenu(kMenus[i], selForm, val))
				{
					ox = g_cfg.iInMenuOffsetX;
					oy = g_cfg.iInMenuOffsetY;
					break;
				}
			}
		}

		// 2) QuickLoot (Better Looting)
		CEBridge::SelectedItem blItem;
		if (!selForm && g_cfg.bUseBetterLooting && CEBridge::GetSelectedLootItem(blItem))
		{
			selForm = TESForm::LookupByID(blItem.formID);
			val = blItem.value;
			nm = blItem.name;
			ox = g_cfg.iBLOffsetX;
			oy = g_cfg.iBLOffsetY;
		}

		// 3) Fora de menus (mira no mundo)
		if (!selForm && g_cfg.bOutOfMenuEnabled && mm->numPauseGame == 0)
		{
			CrosshairRefHandleHolder *holder = CrosshairRefHandleHolder::GetSingleton();
			if (holder && holder->CrosshairRefHandle() != g_invalidRefHandle)
			{
				TESObjectREFRPtr refPtr;
				if (TESObjectREFR::LookupByHandle(holder->CrosshairRefHandle(), refPtr) && refPtr && refPtr->baseForm)
				{
					selForm = refPtr->baseForm;
					TESValueForm *vf = DYNAMIC_CAST<TESValueForm *>(selForm);
					val = vf ? (SInt32)vf->value : 0;
					nm = refPtr->GetReferenceName();
				}
			}
		}

		if (!selForm || (!selForm->IsWeapon() && !selForm->IsArmor()))
			return false;

		Actor *actor = g_thePlayer;
		if (!actor)
			return false;

		CEItemDetails sel;
		FillDetails(sel, selForm, val, nm, nullptr);

		std::vector<CEItemDetails> equipped;
		GatherEquipped(actor, selForm, equipped);

		if (!CompareEquipmentMenuLE::GetSingleton())
		{
			_MESSAGE("CompareEquipmentLE: menu ainda nao aberto, a pedir abertura...");
			CompareEquipmentMenuLE::SendRequestStart();
		}

		const char *actorName = actor->GetReferenceName();
		_MESSAGE("CompareEquipmentLE: comparar '%s' vs %u equipado(s) (offset=%d,%d)",
			sel.name.c_str(), (unsigned)equipped.size(), ox, oy);
		s_lastShownFormID = selForm->formID;
		CompareEquipmentMenuLE::ShowComparison(
			(actorName && actorName[0]) ? actorName : "Player",
			sel, equipped, ox, oy, g_cfg.iScale, g_cfg.iBgAlpha, g_cfg.iLayout, g_cfg.iMaxRows, g_cfg.iVisualPreset);
		return true;
	}

	static bool IsPadButtonDown(int mask)
	{
		if (mask == 0)
			return false;
		XINPUT_STATE st;
		if (XInputGetState(0, &st) != ERROR_SUCCESS)
			return false;
		return (st.Gamepad.wButtons & (WORD)mask) != 0;
	}

	// =====================================================================
	// Acesso ao Scaleform (GFxMovieView) APENAS na thread de UI via UIDelegate!
	// Chamar GetVariable/CreateObject/Invoke a partir de PollThread causa CDT.
	// =====================================================================
	static LONG s_promptTaskPending = 0;
	static LONG s_compareTaskPending = 0;

	static void UpdateSkyUIButtonPrompt_UI()
	{
		static std::string s_lastMenu;
		static bool s_buttonShown = false;

		MenuManager *mm = MenuManager::GetSingleton();
		if (!g_cfg.bEnabled || !g_cfg.bInMenuEnabled || !mm)
		{
			s_lastMenu.clear();
			s_buttonShown = false;
			return;
		}

		static const char *kMenus[4] = { "InventoryMenu", "ContainerMenu", "BarterMenu", "GiftMenu" };
		const char *activeName = nullptr;
		for (int i = 0; i < 4; ++i)
		{
			if (mm->IsMenuOpen(kMenus[i]))
			{
				activeName = kMenus[i];
				break;
			}
		}

		if (!activeName)
		{
			s_lastMenu.clear();
			s_buttonShown = false;
			return;
		}

		IMenu *menu = mm->GetMenu(activeName);
		if (!menu || !menu->view)
			return;

		if (s_lastMenu != activeName)
		{
			s_lastMenu = activeName;
			s_buttonShown = false;
		}

		if (s_buttonShown)
			return;

		GFxValue bp;
		const char *bpPath = "_root.Menu_mc.bottomBar.buttonPanel";
		if (!menu->view->GetVariable(&bp, bpPath) || !bp.IsObject())
		{
			bpPath = "_root.Menu_mc.bottomBar_mc.buttonPanel";
			if (!menu->view->GetVariable(&bp, bpPath) || !bp.IsObject())
				return;
		}

		// Evitar duplicacao: verificar se ja existe botao "Compare"
		GFxValue btnArr;
		std::string arrPath = std::string(bpPath) + ".buttons";
		if (menu->view->GetVariable(&btnArr, arrPath.c_str()) && btnArr.IsArray())
		{
			const UInt32 len = btnArr.GetArraySize();
			for (UInt32 bi = 0; bi < len; ++bi)
			{
				GFxValue existing, txt;
				if (btnArr.GetElement(bi, &existing) && existing.IsObject() &&
					existing.GetMember("text", &txt) && txt.IsString() &&
					strcmp(txt.GetString(), "Compare") == 0)
				{
					s_buttonShown = true;
					return;
				}
			}
		}

		const UINT sc = MapVirtualKeyA((UINT)g_cfg.iCompareKeyVK, MAPVK_VK_TO_VSC);
		TESForm *selForm = nullptr;
		SInt32 dummyVal = 0;
		const bool isComp = TryReadSelectedFromItemMenu(activeName, selForm, dummyVal) &&
			selForm && (selForm->IsWeapon() || selForm->IsArmor());

		GFxValue ctrlObj;
		menu->view->CreateObject(&ctrlObj);
		ctrlObj.SetMember("keyCode", GFxValue((double)(sc ? sc : 47)));

		GFxValue ctrlArr;
		menu->view->CreateArray(&ctrlArr);
		ctrlArr.PushBack(ctrlObj);

		GFxValue btn;
		menu->view->CreateObject(&btn);
		btn.SetMember("text", GFxValue("Compare"));
		btn.SetMember("controls", ctrlArr);
		btn.SetMember("disabled", GFxValue(!isComp));
		btn.SetMember("alpha", GFxValue(isComp ? 100.0 : 40.0));

		std::string addPath = std::string(bpPath) + ".addButton";
		std::string updPath = std::string(bpPath) + ".updateButtons";
		if (menu->view->Invoke(addPath.c_str(), nullptr, &btn, 1))
		{
			GFxValue forceRedraw(true);
			menu->view->Invoke(updPath.c_str(), nullptr, &forceRedraw, 1);
			s_buttonShown = true;
			static std::string s_loggedMenu;
			if (s_loggedMenu != activeName)
			{
				s_loggedMenu = activeName;
				_MESSAGE("CompareEquipmentLE: botao [Compare] adicionado a %s", activeName);
			}
		}
	}

	class PromptUITask : public UIDelegate
	{
	public:
		virtual void Run() override
		{
			InterlockedExchange(&s_promptTaskPending, 0);
			UpdateSkyUIButtonPrompt_UI();
		}
		virtual void Dispose() override { delete this; }
	};

	static LONG s_dynTaskPending = 0;

	class CompareActionUITask : public UIDelegate
	{
	public:
		virtual void Run() override
		{
			InterlockedExchange(&s_compareTaskPending, 0);
			if (CompareEquipmentMenuLE::IsShowing())
			{
				s_lastShownFormID = 0;
				CompareEquipmentMenuLE::Hide();
			}
			else if (!BuildAndShowComparison())
				_MESSAGE("CompareEquipmentLE: tecla %d premida, mas nenhum item arma/armadura selecionado", g_cfg.iCompareKeyVK);
		}
		virtual void Dispose() override { delete this; }
	};

	class DynamicUpdateUITask : public UIDelegate
	{
	public:
		virtual void Run() override
		{
			InterlockedExchange(&s_dynTaskPending, 0);
			if (!g_cfg.bDynamicUpdate || !CompareEquipmentMenuLE::IsShowing())
				return;
			TESForm *f = nullptr;
			SInt32 v = 0;
			const char *nm = nullptr;
			int ox = 0, oy = 0;
			if (!ResolveCurrentTarget(f, v, nm, ox, oy))
			{
				s_lastShownFormID = 0;
				CompareEquipmentMenuLE::Hide();
				return;
			}
			if (f->formID != s_lastShownFormID)
				BuildAndShowComparison();
		}
		virtual void Dispose() override { delete this; }
	};

	static void QueueUITaskSafe(UIDelegate *taskObj)
	{
		const SKSEPlugin *plugin = SKSEPlugin::GetSingleton();
		if (!plugin)
		{
			delete taskObj;
			return;
		}
		const SKSETaskInterface *task = plugin->GetInterface(SKSETaskInterface::Version_2);
		if (task)
			task->AddUITask(taskObj);
		else
			delete taskObj;
	}

	static DWORD WINAPI PollThread(LPVOID)
	{
		bool wasDown = false;
		DWORD downTime = 0;
		bool reloadDone = false;
		FILETIME lastWrite = { 0, 0 };
		DWORD lastIniCheck = 0;
		DWORD lastPromptCheck = 0;
		DWORD lastPromptQueue = 0;
		DWORD lastCompareQueue = 0;
		_MESSAGE("CompareEquipmentLE: PollThread iniciada (VK=%d)", g_cfg.iCompareKeyVK);

		while (true)
		{
			Sleep(40);
			const DWORD now = GetTickCount();

			if (now - lastIniCheck > 1000)
			{
				lastIniCheck = now;
				WIN32_FILE_ATTRIBUTE_DATA fad;
				if (GetFileAttributesExA(IniPath(), GetFileExInfoStandard, &fad))
				{
					if (CompareFileTime(&lastWrite, &fad.ftLastWriteTime) != 0)
					{
						const bool first = (lastWrite.dwLowDateTime == 0 && lastWrite.dwHighDateTime == 0);
						lastWrite = fad.ftLastWriteTime;
						if (!first)
							LoadConfig();
					}
				}
			}

			if (!g_cfg.bEnabled)
			{
				if (CompareEquipmentMenuLE::IsShowing())
					CompareEquipmentMenuLE::Hide();
				continue;
			}

			MenuManager *mm = MenuManager::GetSingleton();
			if (IsBlockingMenuOpen(mm))
			{
				if (CompareEquipmentMenuLE::IsShowing())
					CompareEquipmentMenuLE::Hide();
				wasDown = false;
				continue;
			}

			// Agendar atualizacao do botao SkyUI na thread de UI (sem tocar em GFxMovieView aqui!)
			if (now - lastPromptCheck > 300)
			{
				lastPromptCheck = now;
				if (s_promptTaskPending && (now - lastPromptQueue) > 1500)
					InterlockedExchange(&s_promptTaskPending, 0);
				if (InterlockedCompareExchange(&s_promptTaskPending, 1, 0) == 0)
				{
					lastPromptQueue = now;
					QueueUITaskSafe(new PromptUITask());
				}
			}

			const bool isDown = ((GetAsyncKeyState(g_cfg.iCompareKeyVK) & 0x8000) != 0) || IsPadButtonDown(g_cfg.iPadMask);
			if (isDown && !wasDown)
			{
				downTime = now;
				reloadDone = false;
				_MESSAGE("CompareEquipmentLE: tecla %d detetada", g_cfg.iCompareKeyVK);
				if (s_compareTaskPending && (now - lastCompareQueue) > 1500)
					InterlockedExchange(&s_compareTaskPending, 0);
				if (InterlockedCompareExchange(&s_compareTaskPending, 1, 0) == 0)
				{
					lastCompareQueue = now;
					QueueUITaskSafe(new CompareActionUITask());
				}
			}
			else if (isDown && wasDown && !reloadDone && g_cfg.iReloadHoldMs > 0 && (now - downTime) >= (DWORD)g_cfg.iReloadHoldMs)
			{
				reloadDone = true;
				LoadConfig();
			}
			else if (!isDown && wasDown && !g_cfg.bToggleMode && CompareEquipmentMenuLE::IsShowing())
			{
				s_lastShownFormID = 0;
				CompareEquipmentMenuLE::Hide();
			}
			wasDown = isDown;

			static DWORD s_lastDynCheck = 0;
			static DWORD s_lastDynQueue = 0;
			if (g_cfg.bDynamicUpdate && CompareEquipmentMenuLE::IsShowing() && (now - s_lastDynCheck > 180))
			{
				s_lastDynCheck = now;
				if (s_dynTaskPending && (now - s_lastDynQueue) > 1500)
					InterlockedExchange(&s_dynTaskPending, 0);
				if (InterlockedCompareExchange(&s_dynTaskPending, 1, 0) == 0)
				{
					s_lastDynQueue = now;
					QueueUITaskSafe(new DynamicUpdateUITask());
				}
			}
		}
		return 0;
	}

	void StartTicker()
	{
		HANDLE th = CreateThread(nullptr, 0, &PollThread, nullptr, 0, nullptr);
		if (th)
			CloseHandle(th);
	}
}

extern "C" __declspec(dllexport) int __cdecl CE_GetCompareKey(int *outKeyDIK)
{
	if (!CECore::g_cfg.bEnabled || !CECore::g_cfg.bUseBetterLooting)
		return 0;
	if (outKeyDIK)
	{
		const UINT sc = MapVirtualKeyA((UINT)CECore::g_cfg.iCompareKeyVK, MAPVK_VK_TO_VSC);
		*outKeyDIK = sc ? (int)sc : 47;
	}
	return 1;
}
