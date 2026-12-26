#pragma once

#include <SKSE.h>
#include <SKSE/GameMenus.h>
#include <string>
#include <vector>

struct CEItemDetails
{
	bool        valid;
	bool        isWeapon;
	bool        isArmor;
	std::string name;
	std::string slotText;
	std::string typeText;
	double      armorRating;
	double      damage;
	double      crit;
	SInt32      value;
	double      speed;
	double      stagger;
	double      reach;
	std::string effects;
	std::string iconLabel;
	UInt32      iconColor;

	CEItemDetails() :
		valid(false), isWeapon(false), isArmor(false),
		armorRating(0.0), damage(0.0), crit(0.0),
		value(0), speed(1.0), stagger(0.0), reach(1.0),
		iconLabel("default_misc"), iconColor(0xFFFFFF)
	{}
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

	static void ShowComparison(
		const std::string &actorName,
		const CEItemDetails &selected,
		const std::vector<CEItemDetails> &equipped,
		int offsetX,
		int offsetY,
		int scale,
		int bgAlpha,
		int layout,
		int maxRows,
		int visualPreset = 0);

	static void Hide();
	static bool IsShowing();

	void UI_Apply();

private:
	static CompareEquipmentMenuLE *ms_pSingleton;
	static BSSpinLock              ms_lock;
};
