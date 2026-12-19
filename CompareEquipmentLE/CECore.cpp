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

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cstdio>
#include <cstring>
#include <string>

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

	void LoadConfig()
	{
		const char *p = IniPath();
		g_cfg.bEnabled          = GetPrivateProfileIntA("General", "bEnabled", 1, p) != 0;
		g_cfg.bUseBetterLooting = GetPrivateProfileIntA("BetterLooting", "bEnabled", 1, p) != 0;
		g_cfg.bOutOfMenuEnabled = GetPrivateProfileIntA("OutOfMenu", "bEnabled", 1, p) != 0;
		g_cfg.bToggleMode       = GetPrivateProfileIntA("OutOfMenu", "bToggleMode", 1, p) != 0;
		g_cfg.iCompareKeyVK     = GetPrivateProfileIntA("Controls", "iCompareKeyVK", 'V', p);
		g_cfg.iScale            = GetPrivateProfileIntA("General", "iScale", 100, p);
		g_cfg.iBgAlpha          = GetPrivateProfileIntA("General", "iBgAlpha", 88, p);
		if (g_cfg.iScale < 50) g_cfg.iScale = 50;
		if (g_cfg.iScale > 200) g_cfg.iScale = 200;
		if (g_cfg.iBgAlpha < 0) g_cfg.iBgAlpha = 0;
		if (g_cfg.iBgAlpha > 100) g_cfg.iBgAlpha = 100;
		_MESSAGE("CompareEquipmentLE: config carregada de %s (VK=%d, scale=%d, alpha=%d)",
			p, g_cfg.iCompareKeyVK, g_cfg.iScale, g_cfg.iBgAlpha);
	}

	static void FillCard(CEItemCardData &dst, TESForm *form, SInt32 value, double weight, bool isEnchanted, bool isEquipped, const char *overrideName)
	{
		dst = CEItemCardData();
		if (!form)
			return;
		dst.valid       = true;
		dst.value       = value;
		dst.weight      = weight;
		dst.isEnchanted = isEnchanted;
		dst.isEquipped  = isEquipped;

		if (overrideName && overrideName[0])
			dst.name = overrideName;
		else
		{
			TESFullName *fn = DYNAMIC_CAST<TESFullName *>(form);
			dst.name = (fn && fn->GetFullName()) ? fn->GetFullName() : "";
		}

		char buf[128];
		if (form->IsWeapon())
		{
			TESObjectWEAP *w = static_cast<TESObjectWEAP *>(form);
			dst.category = "Weapon";
			sprintf_s(buf, "DMG %d  |  Val %d  |  Wt %.1f", (int)w->attackDamage, (int)value, weight);
			dst.stats = buf;
		}
		else if (form->IsArmor())
		{
			TESObjectARMO *a = static_cast<TESObjectARMO *>(form);
			dst.category = "Armor";
			sprintf_s(buf, "AR %d  |  Val %d  |  Wt %.1f", (int)(a->armorValTimes100 / 100), (int)value, weight);
			dst.stats = buf;
		}
		else
		{
			dst.category = "Item";
			sprintf_s(buf, "Val %d  |  Wt %.1f", (int)value, weight);
			dst.stats = buf;
		}
	}

	static TESForm *FindEquippedMatch(TESForm *selectedForm)
	{
		if (!selectedForm || !g_thePlayer)
			return nullptr;

		if (selectedForm->IsWeapon())
		{
			TESForm *rh = g_thePlayer->GetEquippedObject(false);
			if (rh && rh->IsWeapon())
				return rh;
			TESForm *lh = g_thePlayer->GetEquippedObject(true);
			if (lh && lh->IsWeapon())
				return lh;
			return nullptr;
		}

		if (selectedForm->IsArmor())
		{
			TESObjectARMO *selArmor = static_cast<TESObjectARMO *>(selectedForm);
			static const UInt32 kParts[] = {
				BGSBipedObjectForm::kPart_Body,
				BGSBipedObjectForm::kPart_Head,
				BGSBipedObjectForm::kPart_Hair,
				BGSBipedObjectForm::kPart_Hands,
				BGSBipedObjectForm::kPart_Forearms,
				BGSBipedObjectForm::kPart_Feet,
				BGSBipedObjectForm::kPart_Calves,
				BGSBipedObjectForm::kPart_Shield,
				BGSBipedObjectForm::kPart_Amulet,
				BGSBipedObjectForm::kPart_Ring,
				BGSBipedObjectForm::kPart_Circlet,
				BGSBipedObjectForm::kPart_Ears
			};
			UInt32 targetMask = 0;
			for (size_t i = 0; i < sizeof(kParts) / sizeof(kParts[0]); ++i)
			{
				if (selArmor->HasPartOf(kParts[i]))
					targetMask |= kParts[i];
			}
			if (!targetMask)
				return nullptr;

			ExtraContainerChanges *ex = g_thePlayer->extraData.GetExtraData<ExtraContainerChanges>();
			InventoryChanges *ch = ex ? ex->changes : nullptr;
			if (!ch || !ch->entryList)
				return nullptr;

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
					return eqArmor;
			}
		}

		return nullptr;
	}

	static bool BuildAndShowComparison()
	{
		TESForm *selForm = nullptr;
		SInt32 val = 0;
		double wt = 0.0;
		bool ench = false;
		const char *nm = nullptr;
		CEBridge::SelectedItem blItem;

		// 1) Primeiro tenta o item selecionado no Better Looting (QuickLoot)
		if (g_cfg.bUseBetterLooting && CEBridge::GetSelectedLootItem(blItem))
		{
			selForm = TESForm::LookupByID(blItem.formID);
			val     = blItem.value;
			wt      = blItem.weight;
			ench    = blItem.isEnchanted;
			nm      = blItem.name;
		}
		// 2) Senao, tenta o item sob a mira no mundo
		else if (g_cfg.bOutOfMenuEnabled)
		{
			CrosshairRefHandleHolder *holder = CrosshairRefHandleHolder::GetSingleton();
			if (holder && holder->CrosshairRefHandle() != g_invalidRefHandle)
			{
				TESObjectREFRPtr refPtr;
				if (TESObjectREFR::LookupByHandle(holder->CrosshairRefHandle(), refPtr) && refPtr && refPtr->baseForm)
				{
					selForm = refPtr->baseForm;
					TESValueForm *vf = DYNAMIC_CAST<TESValueForm *>(selForm);
					TESWeightForm *wf = DYNAMIC_CAST<TESWeightForm *>(selForm);
					if (vf) val = (SInt32)vf->value;
					if (wf) wt = (double)wf->weight;
					nm = refPtr->GetReferenceName();
				}
			}
		}

		if (!selForm || (!selForm->IsWeapon() && !selForm->IsArmor()))
			return false;

		TESForm *eqForm = FindEquippedMatch(selForm);

		CEItemCardData selCard, eqCard;
		FillCard(selCard, selForm, val, wt, ench, false, nm);

		if (eqForm)
		{
			SInt32 eqVal = 0;
			double eqWt = 0.0;
			TESValueForm *vf = DYNAMIC_CAST<TESValueForm *>(eqForm);
			TESWeightForm *wf = DYNAMIC_CAST<TESWeightForm *>(eqForm);
			if (vf) eqVal = (SInt32)vf->value;
			if (wf) eqWt = (double)wf->weight;
			FillCard(eqCard, eqForm, eqVal, eqWt, false, true, nullptr);

			char cmp[64];
			if (selForm->IsWeapon() && eqForm->IsWeapon())
			{
				const int diff = (int)static_cast<TESObjectWEAP *>(selForm)->attackDamage
					- (int)static_cast<TESObjectWEAP *>(eqForm)->attackDamage;
				sprintf_s(cmp, "DMG %+d vs equipped", diff);
				selCard.compareLine = cmp;
			}
			else if (selForm->IsArmor() && eqForm->IsArmor())
			{
				const int diff = (int)(static_cast<TESObjectARMO *>(selForm)->armorValTimes100 / 100)
					- (int)(static_cast<TESObjectARMO *>(eqForm)->armorValTimes100 / 100);
				sprintf_s(cmp, "AR %+d vs equipped", diff);
				selCard.compareLine = cmp;
			}
		}

		CompareEquipmentMenuLE::ShowComparison(selCard, eqCard, g_cfg.iScale, g_cfg.iBgAlpha);
		return true;
	}

	static DWORD WINAPI PollThread(LPVOID)
	{
		bool wasDown = false;
		FILETIME lastWrite = { 0, 0 };
		DWORD lastIniCheck = 0;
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
				continue;

			MenuManager *mm = MenuManager::GetSingleton();
			if (!mm || mm->numPauseGame > 0)
			{
				if (CompareEquipmentMenuLE::IsShowing())
					CompareEquipmentMenuLE::Hide();
				wasDown = false;
				continue;
			}

			const bool isDown = (GetAsyncKeyState(g_cfg.iCompareKeyVK) & 0x8000) != 0;
			if (isDown && !wasDown)
			{
				if (CompareEquipmentMenuLE::IsShowing())
					CompareEquipmentMenuLE::Hide();
				else
					BuildAndShowComparison();
			}
			else if (!isDown && wasDown && !g_cfg.bToggleMode && CompareEquipmentMenuLE::IsShowing())
			{
				CompareEquipmentMenuLE::Hide();
			}
			wasDown = isDown;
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
