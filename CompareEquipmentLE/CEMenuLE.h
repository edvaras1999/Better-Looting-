#pragma once

#include <SKSE.h>
#include <SKSE/GameMenus.h>
#include <string>

struct CEItemCardData
{
	bool        valid;
	std::string name;
	std::string category;
	std::string stats;
	std::string compareLine;
	std::string effects;
	SInt32      value;
	double      weight;
	bool        isEquipped;
	bool        isEnchanted;

	CEItemCardData() : valid(false), value(0), weight(0.0), isEquipped(false), isEnchanted(false) {}
};

class CompareEquipmentMenuLE : public IMenu
{
public:
	using GRefCountBaseStatImpl::operator new;
	using GRefCountBaseStatImpl::operator delete;

	CompareEquipmentMenuLE();
	virtual ~CompareEquipmentMenuLE();

	virtual UInt32 ProcessMessage(UIMessage *message) override;

	static bool Install();
	static bool SendRequestStart();
	static CompareEquipmentMenuLE *GetSingleton() { return ms_pSingleton; }

	static void ShowComparison(const CEItemCardData &selected, const CEItemCardData &equipped, int scale, int bgAlpha);
	static void Hide();
	static bool IsShowing();

	void UI_Apply();

private:
	static CompareEquipmentMenuLE *ms_pSingleton;
	static BSSpinLock              ms_lock;
};
