#pragma once

#include <SKSE.h>

struct ItemData;

// Ponte C exportada pelo Better Looting para integracao com o CompareEquipmentLE.dll
// Permite ler o item selecionado no QuickLoot.

#ifdef __cplusplus
extern "C" {
#endif

__declspec(dllexport) int __cdecl BL_GetSelectedItem(
	UInt32 *outFormID,
	SInt32 *outCount,
	SInt32 *outValue,
	double *outWeight,
	SInt32 *outIsStolen,
	SInt32 *outIsEnchanted,
	SInt32 *outIsQuest,
	char   *outName,
	SInt32  nameCap);

__declspec(dllexport) void __cdecl BL_SetCompareActive(int active);

#ifdef __cplusplus
}
#endif

namespace CompareBridge
{
	void PublishSelection(const ::ItemData *item, bool visible);
	bool IsExternalCompareActive();
}
