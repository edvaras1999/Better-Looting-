#include <SKSE.h>
#include <SKSE/GameMenus.h>
#include <SKSE/GameReferences.h>
#include <SKSE/DebugLog.h>
#include <SKSE/GameExtraData.h>
#include "ItemData.h"
#include "CompareBridge.h"
#include <Windows.h>
#include <cstring>

namespace
{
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

		BridgeSelection() :
			valid(false), formID(0), count(0), value(0),
			weight(0.0), isStolen(0), isEnchanted(0), isQuest(0)
		{
			name[0] = '\0';
		}
	};

	BSSpinLock      s_bridgeLock;
	BridgeSelection s_bridgeSel;
	LONG            s_externalCompareActive = 0;
}

namespace CompareBridge
{
	void PublishSelection(const ::ItemData *item, bool visible)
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
	InterlockedExchange(&s_externalCompareActive, val);
}
