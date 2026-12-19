#pragma once

#include <SKSE.h>

// Ponte C exportada pelo Better Looting para integracao com o CompareEquipmentLE.dll
// Permite ler o item selecionado no QuickLoot e suprimir o DetailsCard quando
// os cartoes do CompareEquipmentLE estiverem ativos (sem poluir o ecra).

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
	void PublishSelection(const struct ItemData *item, bool visible);
	bool IsExternalCompareActive();
}
