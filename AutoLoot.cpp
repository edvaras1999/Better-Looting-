#include <SKSE.h>
#include <SKSE/DebugLog.h>
#include <SKSE/GameRTTI.h>
#include <SKSE/GameForms.h>
#include <SKSE/GameObjects.h>
#include <SKSE/GameReferences.h>
#include <SKSE/PapyrusInvoke.h>
#include <SKSE/GameEvents.h>
#include <Skyrim/Events/ScriptEvent.h>
#include <Skyrim/SkyrimVM.h>
#include <Skyrim/FileIO/TES.h>
#include <Skyrim/FileIO/TESDataHandler.h>
#include <Windows.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "AutoLoot.h"
#include "ItemData.h"
#include "Settings.h"
#include "Highlight.h"
#include "LootMenu.h"

namespace
{
	enum AutoType
	{
		kWeapon1H, kWeapon2H, kBow, kStaff, kAmmo,
		kArmorHeavy, kArmorLight, kClothing, kShield, kJewelry,
		kPotion, kPoison, kFood, kIngredient, kScroll,
		kSpellTome, kSkillBook, kBookOther, kKey,
		kSoulGemEmpty, kSoulGemFilled, kGem, kIngot, kOre, kLockpick, kGold,
		kTorch, kMiscOther, kFlora, kOreVein,
		kCount
	};

	// nomes usados nas seccoes [Type.<Nome>] do ficheiro de regras
	const char *kTypeNames[AutoLoot::kTypeCount] = {
		"Weapon1H", "Weapon2H", "Bow", "Staff", "Ammo",
		"ArmorHeavy", "ArmorLight", "Clothing", "Shield", "Jewelry",
		"Potion", "Poison", "Food", "Ingredient", "Scroll",
		"SpellTome", "SkillBook", "BookOther", "Key",
		"SoulGemEmpty", "SoulGemFilled", "Gem", "Ingot", "Ore", "Lockpick", "Gold",
		"Torch", "MiscOther", "Flora", "OreVein"
	};

	struct Rule
	{
		bool	pick;
		int		glowColor;		// cor do brilho da categoria: 0 desligado, 1 classico, 2 dourado, 3 branco, 4 verde, 5 ciano, 6 vermelho
		int		minValue;
		int		minVpw;			// valor por peso
		int		minArmor;
		int		minDamage;
	};

	Rule g_rules[AutoLoot::kTypeCount];
	int g_extraGlow[4] = { 1, 1, 1, 1 };				// ativadores, contentores, portas, mobilia
	bool g_hasGlowColor[AutoLoot::kTypeCount];
	int g_legacyColor[AutoLoot::kTypeCount];			// chave antiga "Color" (0 a 4), convertida no fim da leitura

	const char *kExtraNames[4] = { "Activator", "Container", "Door", "Furniture" };

	int ShaderColorOfGlow(int a_glow)
	{
		if (a_glow <= 0) return -1;
		if (a_glow == 1) return 5;				// classico
		return (a_glow - 2 > 4) ? 4 : (a_glow - 2);
	}

	enum NameMode { kExact, kContains, kStarts, kEnds };

	struct NameFilter
	{
		NameMode		mode;
		std::string		text;		// em minusculas
	};

	std::vector<NameFilter>		g_allowNames;
	std::vector<NameFilter>		g_forbidNames;
	std::vector<NameFilter>		g_forbidActivatorNames;
	std::vector<NameFilter>		g_veinNames;
	std::set<UInt32>			g_allowForms;
	std::set<UInt32>			g_forbidForms;
	std::set<UInt32>			g_forbidActivatorForms;

	bool						g_toggled = false;
	DWORD						g_toggleUntil = 0;			// 0 = ate carregar outra vez
	std::map<UInt32, DWORD>		g_ignoredForms;				// formIDs que nos proprios ativamos ha pouco
	DWORD						g_pendingAt = 0;			// 0 = nada por fazer; senao, momento em que a rajada pode correr
	std::set<int>				g_pendingTypes;				// fila de categorias pendentes (nao perde apanhos rapidos)
	void						RegisterPickupSink();
	std::map<UInt32, int>		g_typeCache;				// tipo de cada formulario base (a classificacao nao se repete)
	double						g_timeSum = 0.0;
	double						g_timeMax = 0.0;
	int							g_timeRuns = 0;
	DWORD						g_timeLogAt = 0;
	bool						g_holdReady[2] = { false, false };
	bool						g_holdDown[2] = { false, false };
	std::map<UInt32, DWORD>		g_attempts;		// ultima tentativa de apanhar cada referencia

	// diagnostico (so se escreve no log com bHLDebug=1)
	struct Stats
	{
		int refs, actors, unusable, harvested, unnamed, notTracked, owned, forbidden, noRule, belowLimit, hits;
	};
	Stats			g_stat;
	DWORD			g_lastLogAt = 0;
	bool			g_activateNativeMissing = false;

	typedef _NativeFunction<TESObjectREFR, bool, TESObjectREFR *, bool> ActivateNative;

	// Ativa o objeto como se o jogador carregasse em E. Primeiro pela funcao nativa ObjectReference.Activate
	// (o caminho que os outros mods usam); se nao existir, pela funcao do motor.
	bool ActivateRef(TESObjectREFR *ref)
	{
		if (!g_activateNativeMissing && g_skyrimVM)
		{
			VMState *state = g_skyrimVM->GetState();
			if (state)
			{
				ActivateNative *fn = (ActivateNative *)SKSEScript::GetFunction(state, TESObjectREFR::kTypeID, "Activate");
				if (fn && fn->Validate(state))
					return (*fn)(state, 0, ref, g_thePlayer, false);

				_MESSAGE("AVISO: nao encontrei ObjectReference.Activate; vou usar a funcao do motor");
				g_activateNativeMissing = true;
			}
		}

		return ref->Activate(g_thePlayer, false);
	}

	bool LogDue(DWORD a_interval)
	{
		const DWORD now = GetTickCount();
		if (now - g_lastLogAt < a_interval)
			return false;
		g_lastLogAt = now;
		return true;
	}

	//-----------------------------------------------------------------
	// texto
	//-----------------------------------------------------------------
	std::string Trim(const std::string &s)
	{
		size_t a = 0, b = s.size();
		while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n'))
			++a;
		while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n'))
			--b;
		return s.substr(a, b - a);
	}

	std::string Lower(const std::string &s)
	{
		std::string out = s;
		for (size_t i = 0; i < out.size(); ++i)
			out[i] = (char)tolower((unsigned char)out[i]);
		return out;
	}

	bool StartsWith(const std::string &s, const char *prefix)
	{
		return s.compare(0, strlen(prefix), prefix) == 0;
	}

	std::string StripInlineComment(const std::string &s)
	{
		size_t p = s.find(';');
		size_t h = s.find('#');
		size_t cut = (p < h) ? p : h;
		return (cut == std::string::npos) ? s : s.substr(0, cut);
	}

	bool ParseNameFilter(const std::string &line, NameFilter &out)
	{
		std::string t = Lower(Trim(line));
		if (t.empty())
			return false;

		out.mode = kExact;
		if (StartsWith(t, "exact:"))			{ out.mode = kExact;	t = t.substr(6); }
		else if (StartsWith(t, "contains:"))	{ out.mode = kContains;	t = t.substr(9); }
		else if (StartsWith(t, "starts:"))		{ out.mode = kStarts;	t = t.substr(7); }
		else if (StartsWith(t, "ends:"))		{ out.mode = kEnds;		t = t.substr(5); }

		out.text = Trim(t);
		return !out.text.empty();
	}

	bool NameMatches(const NameFilter &f, const std::string &name)
	{
		switch (f.mode)
		{
		case kExact:	return name == f.text;
		case kContains:	return name.find(f.text) != std::string::npos;
		case kStarts:	return name.size() >= f.text.size() && name.compare(0, f.text.size(), f.text) == 0;
		case kEnds:		return name.size() >= f.text.size() && name.compare(name.size() - f.text.size(), f.text.size(), f.text) == 0;
		}
		return false;
	}

	bool MatchesAny(const std::vector<NameFilter> &list, const std::string &lowerName)
	{
		for (size_t i = 0; i < list.size(); ++i)
		{
			if (NameMatches(list[i], lowerName))
				return true;
		}
		return false;
	}

	// "Plugin.esp|0x00ABCDEF" (id local ao plugin) ou "0x00ABCDEF" (id completo)
	bool ParseForm(const std::string &line, UInt32 &out)
	{
		std::string t = Trim(line);
		if (t.empty())
			return false;

		size_t bar = t.find('|');
		if (bar != std::string::npos)
		{
			std::string plugin = Trim(t.substr(0, bar));
			UInt32 local = (UInt32)strtoul(Trim(t.substr(bar + 1)).c_str(), nullptr, 16);

			TESDataHandler *dataHandler = TESDataHandler::GetSingleton();
			const UInt8 modIndex = dataHandler ? dataHandler->GetModIndex(plugin.c_str()) : 0xFF;
			if (modIndex == 0xFF)
				return false;

			out = ((UInt32)modIndex << 24) | (local & 0x00FFFFFF);
			return true;
		}

		out = (UInt32)strtoul(t.c_str(), nullptr, 16);
		return out != 0;
	}

	void AddListEntry(const std::string &section, const std::string &rawLine)
	{
		const std::string line = Trim(StripInlineComment(rawLine));
		if (line.empty()) return;
		NameFilter filter;
		UInt32 form = 0;

		if (section == "allownames")				{ if (ParseNameFilter(line, filter)) g_allowNames.push_back(filter); }
		else if (section == "forbidnames")			{ if (ParseNameFilter(line, filter)) g_forbidNames.push_back(filter); }
		else if (section == "orveinnames" || section == "oreveinnames")	{ if (ParseNameFilter(line, filter)) g_veinNames.push_back(filter); }
		else if (section == "allowforms")			{ if (ParseForm(line, form)) g_allowForms.insert(form); }
		else if (section == "forbidforms")			{ if (ParseForm(line, form)) g_forbidForms.insert(form); }
		else if (section == "forbidactivators")
		{
			// formulario (contem | ou comeca por 0x) ou nome
			std::string t = Trim(line);
			if (t.find('|') != std::string::npos || StartsWith(Lower(t), "0x"))
			{
				if (ParseForm(t, form))
					g_forbidActivatorForms.insert(form);
			}
			else if (ParseNameFilter(t, filter))
			{
				g_forbidActivatorNames.push_back(filter);
			}
		}
	}

	int TypeIndexFromName(const std::string &lowerName)
	{
		for (int i = 0; i < AutoLoot::kTypeCount; ++i)
		{
			if (lowerName == Lower(kTypeNames[i]))
				return i;
		}
		return -1;
	}

	bool ApplyRuleKey(Rule &rule, const std::string &key, int value)
	{
		const std::string k = Lower(key);
		if (k == "pick")					rule.pick = (value != 0);
		else if (k == "glowcolor")			rule.glowColor = (value < 0) ? 0 : ((value > 6) ? 6 : value);
		else if (k == "minvalue")			rule.minValue = value < 0 ? 0 : value;
		else if (k == "minvalueperweight")	rule.minVpw = value < 0 ? 0 : value;
		else if (k == "minarmor")			rule.minArmor = value < 0 ? 0 : value;
		else if (k == "mindamage")			rule.minDamage = value < 0 ? 0 : value;
		else return false;
		return true;
	}

	//-----------------------------------------------------------------
	// classificacao
	//-----------------------------------------------------------------
	int MapItemType(int t, TESForm *form)
	{
		using T = ItemData;

		switch (t)
		{
		case T::kType_WeaponGreatSword: case T::kType_WeaponBattleAxe: case T::kType_WeaponHammer:
			return kWeapon2H;
		case T::kType_WeaponStaff:
			return kStaff;
		case T::kType_WeaponBow: case T::kType_WeaponCrossbow:
			return kBow;
		case T::kType_WeaponArrow: case T::kType_WeaponBolt:
			return kAmmo;
		case T::kType_DefaultWeapon: case T::kType_WeaponSword: case T::kType_WeaponDaedra: case T::kType_WeaponDagger:
		case T::kType_WeaponWarAxe: case T::kType_WeaponMace: case T::kType_WeaponPickAxe: case T::kType_WeaponWoodAxe:
			return kWeapon1H;

		case T::kType_LightArmorShield: case T::kType_ArmorShield: case T::kType_ClothingShield:
			return kShield;
		case T::kType_ArmorAmulet: case T::kType_ArmorRing: case T::kType_Circlet:
			return kJewelry;
		case T::kType_LightArmorBody: case T::kType_LightArmorHead: case T::kType_LightArmorHands:
		case T::kType_LightArmorForearms: case T::kType_LightArmorFeet: case T::kType_LightArmorCalves:
		case T::kType_LightArmorMask:
			return kArmorLight;
		case T::kType_DefaultArmor:
		case T::kType_ArmorBody: case T::kType_ArmorHead: case T::kType_ArmorHands: case T::kType_ArmorForearms:
		case T::kType_ArmorFeet: case T::kType_ArmorCalves: case T::kType_ArmorMask: case T::kType_ArmorBracer:
		case T::kType_ArmorDaedra:
			return kArmorHeavy;
		case T::kType_ClothingBody: case T::kType_ClothingRobe: case T::kType_ClothingHead: case T::kType_ClothingPants:
		case T::kType_ClothingHands: case T::kType_ClothingForearms: case T::kType_ClothingFeet:
		case T::kType_ClothingCalves: case T::kType_ClothingShoes: case T::kType_ClothingMask:
			return kClothing;

		case T::kType_PotionPoison:
			return kPoison;
		case T::kType_DefaultPotion: case T::kType_PotionHealth: case T::kType_PotionStam: case T::kType_PotionMagic:
		case T::kType_PotionFrost: case T::kType_PotionFire: case T::kType_PotionShock:
			return kPotion;
		case T::kType_DefaultFood: case T::kType_FoodWine: case T::kType_FoodBeer:
			return kFood;
		case T::kType_DefaultIngredient:
			return kIngredient;
		case T::kType_DefaultScroll:
			return kScroll;

		case T::kType_BookTome: case T::kType_TomeRead:
			return kSpellTome;
		case T::kType_DefaultBook: case T::kType_BookRead:
		{
			TESObjectBOOK *book = static_cast<TESObjectBOOK *>(form);
			if (book && (book->data.flags & TESObjectBOOK::Data::kType_Skill))
				return kSkillBook;
			return kBookOther;
		}
		case T::kType_BookJournal: case T::kType_BookNote: case T::kType_BookMap:
			return kBookOther;

		case T::kType_DefaultKey: case T::kType_KeyHouse:
			return kKey;

		case T::kType_SoulGemEmpty: case T::kType_SoulGemGrandEmpty:
			return kSoulGemEmpty;
		case T::kType_MiscSoulGem: case T::kType_SoulGemPartial: case T::kType_SoulGemFull:
		case T::kType_SoulGemGrandPartial: case T::kType_SoulGemGrandFull: case T::kType_SoulGemAzura:
			return kSoulGemFilled;
		case T::kType_MiscGem:
			return kGem;
		case T::kType_MiscIngot:
			return kIngot;
		case T::kType_MiscOre:
			return kOre;
		case T::kType_MiscLockPick:
			return kLockpick;
		case T::kType_MiscGold: case T::kType_MiscGoldSack:
			return kGold;
		case T::kType_MiscTorch:
			return kTorch;

		case T::kType_None:
			return kMiscOther;
		}

		return kMiscOther;		// restantes tipos diversos
	}

	// -1 = nao e algo que apanhamos
	int ClassifyRef(TESObjectREFR *ref, const std::string &lowerName)
	{
		TESForm *base = ref->baseForm;
		const FormType ft = base->formType;

		if (ft == FormType::Flora || ft == FormType::Tree)
			return kFlora;

		if (ft == FormType::Activator || ft == FormType::Container)
		{
			// filoes de minerio reconhecem-se pelo nome (ver [OreVeinNames])
			return MatchesAny(g_veinNames, lowerName) ? kOreVein : -1;
		}

		if (ft == FormType::Light)
		{
			TESObjectLIGH *light = static_cast<TESObjectLIGH *>(base);
			return light->CanBeCarried() ? kTorch : -1;
		}

		if (ft == FormType::Weapon || ft == FormType::Armor || ft == FormType::Ammo || ft == FormType::Book ||
			ft == FormType::Ingredient || ft == FormType::Key || ft == FormType::Misc || ft == FormType::Potion ||
			ft == FormType::ScrollItem || ft == FormType::SoulGem)
		{
			return MapItemType(ItemTypeOfForm(base), base);
		}

		return -1;
	}

	// a classificacao e a mesma para todas as referencias do mesmo formulario base: guarda-se
	int ClassifyCached(TESObjectREFR *ref)
	{
		const FormType ft = ref->baseForm->formType;
		if (ft == FormType::Activator || ft == FormType::Container)
		{
			const char *raw = ref->GetReferenceName();
			return ClassifyRef(ref, Lower(raw ? raw : ""));
		}

		const UInt32 baseId = ref->baseForm->formID;
		std::map<UInt32, int>::iterator it = g_typeCache.find(baseId);
		if (it != g_typeCache.end())
			return it->second;

		const char *raw = ref->GetReferenceName();
		const int type = ClassifyRef(ref, Lower(raw ? raw : ""));
		g_typeCache[baseId] = type;
		return type;
	}

	bool IsWeaponType(int t) { return t == kWeapon1H || t == kWeapon2H || t == kBow || t == kStaff || t == kAmmo; }
	bool IsArmorType(int t) { return t == kArmorHeavy || t == kArmorLight || t == kShield || t == kJewelry || t == kClothing; }

	bool PassesThresholds(const Rule &r, TESForm *base, int type)
	{
		if (type == kFlora || type == kOreVein)
			return true;

		double value = 0.0;
		double weight = 0.0;

		TESValueForm *valueForm = DYNAMIC_CAST<TESValueForm *>(base);
		if (valueForm)
			value = (double)valueForm->value;

		TESWeightForm *weightForm = DYNAMIC_CAST<TESWeightForm *>(base);
		if (weightForm)
			weight = (double)weightForm->weight;

		if (r.minValue > 0 && value < r.minValue)
			return false;

		if (r.minVpw > 0)
		{
			const double vpw = (weight > 0.0) ? (value / weight) : (value > 0.0 ? 1.0e9 : 0.0);
			if (vpw < r.minVpw)
				return false;
		}

		if (r.minArmor > 0 && IsArmorType(type))
		{
			TESObjectARMO *armor = DYNAMIC_CAST<TESObjectARMO *>(base);
			const double rating = armor ? armor->armorValTimes100 / 100.0 : 0.0;
			if (rating < r.minArmor)
				return false;
		}

		if (r.minDamage > 0 && IsWeaponType(type))
		{
			TESAttackDamageForm *damageForm = DYNAMIC_CAST<TESAttackDamageForm *>(base);
			const double damage = damageForm ? (double)damageForm->GetAttackDamage() : 0.0;
			if (damage < r.minDamage)
				return false;
		}

		return true;
	}

	struct Hit
	{
		TESObjectREFR	*ref;
		float			dist2;
		int				type;
	};

	bool Evaluate(TESObjectREFR *ref, Hit &hit)
	{
		if (!ref || ref == g_thePlayer || !ref->baseForm)
			return false;

		++g_stat.refs;

		if (ref->formType == FormType::Character)
		{
			++g_stat.actors;
			return false;		// nunca atores nem cadaveres
		}

		if (ref->IsDeleted() || ref->IsDisabled() || !ref->Is3DLoaded())
		{
			++g_stat.unusable;
			return false;
		}

		if ((*(const UInt32 *)&ref->flags) & TESObjectREFR::kFlag_Harvested)
		{
			++g_stat.harvested;
			return false;
		}

		const int type = ClassifyCached(ref);
		if (type < 0)
		{
			++g_stat.notTracked;
			return false;
		}

		const char *rawName = ref->GetReferenceName();
		if (!rawName || !rawName[0])
		{
			++g_stat.unnamed;
			return false;
		}

		// o nome so se prepara se alguma lista o usar
		std::string name;
		if (!g_forbidNames.empty() || !g_allowNames.empty() || !g_forbidActivatorNames.empty())
			name = Lower(rawName);

		// nunca apanha o que tem dono (seria roubar)
		if (ref->IsOffLimits())
		{
			++g_stat.owned;
			return false;
		}

		// listas de proibicao
		if (g_forbidForms.count(ref->formID) || g_forbidForms.count(ref->baseForm->formID) || MatchesAny(g_forbidNames, name))
		{
			++g_stat.forbidden;
			return false;
		}

		if ((type == kFlora || type == kOreVein) &&
			(g_forbidActivatorForms.count(ref->formID) || g_forbidActivatorForms.count(ref->baseForm->formID) ||
				MatchesAny(g_forbidActivatorNames, name)))
		{
			++g_stat.forbidden;
			return false;
		}

		const Rule &rule = g_rules[type];
		const bool allowed = g_allowForms.count(ref->formID) || g_allowForms.count(ref->baseForm->formID) ||
			MatchesAny(g_allowNames, name);

		hit.ref = ref;
		hit.type = type;

		// as listas de permissao apanham mesmo com o tipo desligado ou abaixo dos limiares
		if (allowed)
			return true;

		if (!rule.pick)
		{
			++g_stat.noRule;
			return false;
		}

		if (!PassesThresholds(rule, ref->baseForm, type))
		{
			++g_stat.belowLimit;
			return false;
		}

		return true;
	}

	void VisitCell(TESObjectCELL *cell, float px, float py, float pz, int a_type, std::vector<Hit> &out)
	{
		if (!cell)
			return;

		const float radius = (float)Settings::iALPickupRadius;
		const float r2 = radius * radius;

		for (TESObjectREFR *ref : cell->objectList)
		{
			if (!ref)
				continue;

			const float dx = ref->pos.x - px;
			const float dy = ref->pos.y - py;
			const float dz = ref->pos.z - pz;
			const float d2 = dx * dx + dy * dy + dz * dz;
			if (d2 > r2)
				continue;

			Hit hit = { nullptr, d2, -1 };
			if (Evaluate(ref, hit) && (a_type < 0 || hit.type == a_type))
			{
				hit.dist2 = d2;
				out.push_back(hit);
			}
		}
	}

	bool HitCloser(const Hit &a, const Hit &b)
	{
		return a.dist2 < b.dist2;
	}

	// Rajada: o jogador apanhou algo de uma categoria; apanha o resto dessa categoria dentro do raio, do mais perto
	// para o mais longe. Corre uma unica vez por apanhar (nao ha ciclo nem varrimento permanente).
	void RunBurst(int a_type)
	{
		if (!g_thePlayer || !g_thePlayer->parentCell)
			return;

		// nunca em combate nem com a janela de loot a responder
		if (g_thePlayer->IsInCombat())
		{
			if (Settings::bHLDebug)
				_MESSAGE("AutoLoot: em pausa (em combate)");
			return;
		}

		LootMenu *lootMenu = LootMenu::GetSingleton();
		if (lootMenu && lootMenu->IsInteractive())
		{
			if (Settings::bHLDebug)
				_MESSAGE("AutoLoot: em pausa (janela de loot a responder)");
			return;
		}

		memset(&g_stat, 0, sizeof(g_stat));

		const float px = g_thePlayer->pos.x;
		const float py = g_thePlayer->pos.y;
		const float pz = g_thePlayer->pos.z;

		std::vector<Hit> hits;
		hits.reserve(64);

		TESObjectCELL *playerCell = g_thePlayer->parentCell;
		if (playerCell->IsInterior() || !g_TES || !g_TES->gridCellArray)
		{
			VisitCell(playerCell, px, py, pz, a_type, hits);
		}
		else
		{
			GridCellArray *grid = g_TES->gridCellArray;
			for (UInt32 y = 0; y < grid->size; ++y)
			{
				for (UInt32 x = 0; x < grid->size; ++x)
					VisitCell(grid->Get(x, y), px, py, pz, a_type, hits);
			}
		}

		std::sort(hits.begin(), hits.end(), HitCloser);

		const DWORD now = GetTickCount();

		// limpa entradas antigas de referencias ignoradas
		for (std::map<UInt32, DWORD>::iterator it = g_ignoredForms.begin(); it != g_ignoredForms.end();)
		{
			if ((int)(now - it->second) >= 0)
				g_ignoredForms.erase(it++);
			else
				++it;
		}

		int picked = 0;
		for (size_t i = 0; i < hits.size() && picked < Settings::iALMaxPerTick; ++i)
		{
			const Hit &hit = hits[i];

			std::map<UInt32, DWORD>::iterator it = g_attempts.find(hit.ref->formID);
			if (it != g_attempts.end() && now - it->second < 15000)
				continue;		// tentou ha pouco: nao repetir

			g_attempts[hit.ref->formID] = now;
			g_ignoredForms[hit.ref->baseForm->formID] = now + 2000;
			const bool result = ActivateRef(hit.ref);
			if (result)
				++picked;

			if (Settings::bHLDebug)
			{
				const char *pickName = hit.ref->GetReferenceName();
				_MESSAGE("AutoLoot: apanhar %08X '%s' a %.0f unidades: %s", hit.ref->formID, pickName ? pickName : "",
					sqrtf(hit.dist2), result ? "ativado" : "o jogo recusou a ativacao");
			}
		}

		// limpa tentativas antigas
		if (g_attempts.size() > 512)
		{
			for (std::map<UInt32, DWORD>::iterator it = g_attempts.begin(); it != g_attempts.end();)
			{
				if (now - it->second > 15000)
					g_attempts.erase(it++);
				else
					++it;
			}
		}

		g_stat.hits = (int)hits.size();
		if (Settings::bHLDebug)
		{
			_MESSAGE("AutoLoot: %d referencias; ignoradas: %d atores, %d sem 3D/desativadas, %d colhidas, %d sem nome, %d que nao sao itens, %d com dono, %d proibidas, %d sem regra ligada, %d abaixo dos limiares",
				g_stat.refs, g_stat.actors, g_stat.unusable, g_stat.harvested, g_stat.unnamed, g_stat.notTracked,
				g_stat.owned, g_stat.forbidden, g_stat.noRule, g_stat.belowLimit);
			_MESSAGE("AutoLoot: %d da mesma categoria em volta, %d apanhados (raio %d)", g_stat.hits, picked, Settings::iALPickupRadius);
		}
	}

	void Notify(const char *text)
	{
		typedef void(*FnDebug_Notification)(const char *, bool, bool);
		const FnDebug_Notification fnDebug_Notification = (FnDebug_Notification)0x008997A0;
		fnDebug_Notification(text, false, true);
	}

	void ResetRules()
	{
		for (int i = 0; i < AutoLoot::kTypeCount; ++i)
		{
			g_rules[i].pick = false;
			g_rules[i].glowColor = 2;
			g_hasGlowColor[i] = false;
			g_legacyColor[i] = -1;
			g_rules[i].minValue = 0;
			g_rules[i].minVpw = 0;
			g_rules[i].minArmor = 0;
			g_rules[i].minDamage = 0;
		}

		for (int e = 0; e < 4; ++e)
			g_extraGlow[e] = 1;

		g_typeCache.clear();
		g_pendingTypes.clear();
		g_pendingAt = 0;
		g_ignoredForms.clear();
		g_toggled = false;
		g_toggleUntil = 0;

		g_allowNames.clear();
		g_forbidNames.clear();
		g_forbidActivatorNames.clear();
		g_veinNames.clear();
		g_allowForms.clear();
		g_forbidForms.clear();
		g_forbidActivatorForms.clear();
	}
}


void AutoLoot::Load()
{
	ResetRules();

	const char *path = Settings::GetAutoLootIniPath();
	_MESSAGE("AutoLoot::Load() de %s", path);

	FILE *file = nullptr;
	if (fopen_s(&file, path, "r") != 0 || !file)
	{
		_MESSAGE("  AVISO: o ficheiro de regras nao existe; o apanhar automatico fica sem regras");
		return;
	}

	std::string section;
	char buffer[1024];
	while (fgets(buffer, sizeof(buffer), file))
	{
		std::string line = Trim(buffer);
		if (line.empty() || line[0] == ';' || line[0] == '#')
			continue;

		if (line[0] == '[')
		{
			size_t end = line.find(']');
			section = Lower(Trim(line.substr(1, end == std::string::npos ? std::string::npos : end - 1)));
			continue;
		}

		if (StartsWith(section, "type."))
		{
			const int index = TypeIndexFromName(section.substr(5));
			size_t eq = line.find('=');
			if (index >= 0 && eq != std::string::npos)
			{
				const std::string key = Trim(line.substr(0, eq));
				const int value = atoi(Trim(line.substr(eq + 1)).c_str());
				const std::string lowerKey = Lower(key);
				if (lowerKey == "color")
					g_legacyColor[index] = value;			// formato antigo (0 a 4)
				else if (lowerKey == "glowcolor")
				{
					g_hasGlowColor[index] = true;
					ApplyRuleKey(g_rules[index], key, value);
				}
				else
					ApplyRuleKey(g_rules[index], key, value);
			}
			continue;
		}

		if (StartsWith(section, "category."))
		{
			const std::string name = section.substr(9);
			size_t eq = line.find('=');
			if (eq != std::string::npos && Lower(Trim(line.substr(0, eq))) == "glowcolor")
			{
				for (int e = 0; e < 4; ++e)
				{
					if (name == Lower(kExtraNames[e]))
					{
						const int value = atoi(Trim(line.substr(eq + 1)).c_str());
						g_extraGlow[e] = (value < 0) ? 0 : ((value > 6) ? 6 : value);
					}
				}
			}
			continue;
		}

		AddListEntry(section, line);
	}
	fclose(file);

	// ficheiros antigos: Color (0 a 4) passa a GlowColor (2 a 6)
	for (int i = 0; i < kTypeCount; ++i)
	{
		if (!g_hasGlowColor[i] && g_legacyColor[i] >= 0)
			g_rules[i].glowColor = ((g_legacyColor[i] > 4) ? 4 : g_legacyColor[i]) + 2;
	}

	int picking = 0;
	for (int i = 0; i < kTypeCount; ++i)
	{
		if (g_rules[i].pick) ++picking;
	}
	RegisterPickupSink();

	if (picking == 0)
		_MESSAGE("  AVISO: nenhum tipo tem 'Pick=1': o apanhar automatico nao apanha nada ate ligar um tipo (MCM, pagina Auto-loot)");
	_MESSAGE("  %d tipos com apanhar ligado; listas: %u nomes permitidos, %u proibidos, %u formas permitidas, %u proibidas",
		picking, (unsigned)g_allowNames.size(), (unsigned)g_forbidNames.size(),
		(unsigned)g_allowForms.size(), (unsigned)g_forbidForms.size());
}


namespace
{
	double NowMs()
	{
		static LARGE_INTEGER freq = { 0 };
		if (!freq.QuadPart)
			QueryPerformanceFrequency(&freq);
		LARGE_INTEGER t;
		QueryPerformanceCounter(&t);
		return (double)t.QuadPart * 1000.0 / (double)freq.QuadPart;
	}

	// ligado pela tecla de alternar (com ou sem limite de tempo)
	bool ToggleOn(DWORD a_now)
	{
		if (!g_toggled)
			return false;

		if (g_toggleUntil != 0 && (int)(a_now - g_toggleUntil) >= 0)
		{
			g_toggled = false;
			g_toggleUntil = 0;
			Notify((Settings::iLanguage == 1) ? "Apanhar automatico desligado (tempo acabado)." : "Auto-loot off (time is up).");
			return false;
		}
		return true;
	}
}


namespace
{
	// categoria de um item pelo formulario base (os mesmos 30 tipos das regras); -1 = nao e um item que apanhamos
	int ClassifyItemForm(TESForm *a_form)
	{
		if (!a_form)
			return -1;

		const FormType ft = a_form->formType;
		if (ft == FormType::Weapon || ft == FormType::Armor || ft == FormType::Ammo || ft == FormType::Book ||
			ft == FormType::Ingredient || ft == FormType::Key || ft == FormType::Misc || ft == FormType::Potion ||
			ft == FormType::ScrollItem || ft == FormType::SoulGem)
		{
			return MapItemType(ItemTypeOfForm(a_form), a_form);
		}

		return -1;
	}

	// o jogador apanhou um item do chao
	void OnPlayerPickup(UInt32 a_itemFormId)
	{
		if (!Settings::bAutoLoot)
			return;

		const DWORD now = GetTickCount();
		std::map<UInt32, DWORD>::iterator ign = g_ignoredForms.find(a_itemFormId);
		if (ign != g_ignoredForms.end() && (int)(now - ign->second) < 0)
			return;		// foi uma apanha nossa

		const bool armed = Settings::bALAlways || ToggleOn(now) || g_holdReady[0] || g_holdReady[1];
		if (!armed)
			return;

		const int type = ClassifyItemForm(LookupFormByID(a_itemFormId));
		if (type < 0 || !g_rules[type].pick)
			return;

		// a rajada corre mais tarde (no proximo lote de input): nunca dentro do evento de troca de inventario
		g_pendingTypes.insert(type);
		if (g_pendingAt == 0)
			g_pendingAt = now + 40;

		if (Settings::bHLDebug)
			_MESSAGE("AutoLoot: apanhaste o item %08X (categoria %d): vou apanhar o resto dessa categoria em volta", a_itemFormId, type);
	}

	class PickupSink : public BSTEventSink<TESContainerChangedEvent>
	{
	public:
		virtual EventResult ReceiveEvent(TESContainerChangedEvent *evn, BSTEventSource<TESContainerChangedEvent> *) override
		{
			// do chao (contentor 0) para o jogador (0x14)
			if (evn && evn->from == 0 && evn->to == 0x14 && evn->count > 0)
				OnPlayerPickup(evn->item);

			return kEvent_Continue;
		}
	};

	PickupSink g_pickupSink;
	bool g_pickupSinkRegistered = false;

	void RegisterPickupSink()
	{
		if (g_pickupSinkRegistered)
			return;

		g_containerChangedEventSource.AddEventSink(&g_pickupSink);
		g_pickupSinkRegistered = true;
		_MESSAGE("AutoLoot: a escuta os apanhados do jogador (apanhar por raio)");
	}
}


// Chamado a cada lote de input. So trabalha se o jogador apanhou algo: nao ha ciclo de deteccao.
void AutoLoot::Tick()
{
	if (g_pendingAt == 0)
		return;

	const DWORD now = GetTickCount();
	if ((int)(now - g_pendingAt) < 0)
		return;

	if (g_pendingTypes.empty())
	{
		g_pendingAt = 0;
		return;
	}

	std::set<int> batch;
	batch.swap(g_pendingTypes);
	g_pendingAt = 0;

	if (!Settings::bAutoLoot)
		return;

	const double t0 = NowMs();
	for (int type : batch)
		RunBurst(type);
	const double dt = NowMs() - t0;

	if (Settings::bHLDebug)
		_MESSAGE("AutoLoot: rajada em %.3f ms", dt);
}


void AutoLoot::OnToggleKey(bool a_lootMenuVisible)
{
	if (a_lootMenuVisible)
		return;

	if (!Settings::bAutoLoot)
	{
		Notify((Settings::iLanguage == 1) ? "Apanhar automatico esta desligado no MCM." : "Auto-loot is turned off in the MCM.");
		return;
	}

	g_toggled = !g_toggled;
	g_toggleUntil = 0;

	if (!g_toggled)
	{
		Notify((Settings::iLanguage == 1) ? "Apanhar automatico desligado." : "Auto-loot off.");
		return;
	}

	char text[80];
	if (Settings::iALTimedMinutes > 0)
	{
		g_toggleUntil = GetTickCount() + (DWORD)Settings::iALTimedMinutes * 60000;
		sprintf_s(text, (Settings::iLanguage == 1) ? "Apanhar automatico ligado por %d min." : "Auto-loot on for %d min.", Settings::iALTimedMinutes);
	}
	else
	{
		sprintf_s(text, "%s", (Settings::iLanguage == 1) ? "Apanhar automatico ligado." : "Auto-loot on.");
	}
	Notify(text);
}


void AutoLoot::OnHoldKey(bool a_down, bool a_up, float a_heldSeconds, bool a_lootMenuVisible, bool a_pad)
{
	const int idx = a_pad ? 1 : 0;

	if (a_lootMenuVisible || !Settings::bAutoLoot)
	{
		g_holdDown[idx] = false;
		g_holdReady[idx] = false;
		return;
	}

	if (a_down)
		g_holdDown[idx] = true;

	if (a_up)
	{
		g_holdDown[idx] = false;
		g_holdReady[idx] = false;
		return;
	}

	if (g_holdDown[idx] && a_heldSeconds * 1000.0f >= (float)Settings::iALHoldMs)
		g_holdReady[idx] = true;
}


namespace
{
	// -1 = invalida. Tipos: "Type.<Nome>" (0-29); categorias extra: "Category.<Nome>" (30-33)
	int CategoryFromSection(const std::string &lowerSection)
	{
		if (StartsWith(lowerSection, "type."))
			return TypeIndexFromName(lowerSection.substr(5));

		if (StartsWith(lowerSection, "category."))
		{
			const std::string name = lowerSection.substr(9);
			for (int e = 0; e < 4; ++e)
			{
				if (name == Lower(kExtraNames[e]))
					return AutoLoot::kTypeCount + e;
			}
		}
		return -1;
	}

	std::string SectionNameOf(int a_category)
	{
		if (a_category < AutoLoot::kTypeCount)
			return std::string("Type.") + kTypeNames[a_category];
		return std::string("Category.") + kExtraNames[a_category - AutoLoot::kTypeCount];
	}
}


int AutoLoot::GlowColorOf(int a_category)
{
	if (a_category >= 0 && a_category < kTypeCount)
		return g_rules[a_category].glowColor;
	if (a_category >= kTypeCount && a_category < kCategoryCount)
		return g_extraGlow[a_category - kTypeCount];
	return 0;
}


int AutoLoot::CategoryOf(TESObjectREFR *a_ref)
{
	if (!a_ref || !a_ref->baseForm)
		return -1;

	const int type = ClassifyCached(a_ref);
	if (type >= 0)
		return type;

	const FormType ft = a_ref->baseForm->formType;
	if (ft == FormType::Activator || ft == FormType::TalkingActivator)	return kTypeCount + 0;
	if (ft == FormType::Container)										return kTypeCount + 1;
	if (ft == FormType::Door)											return kTypeCount + 2;
	if (ft == FormType::Furniture)										return kTypeCount + 3;
	return -1;
}


bool AutoLoot::GetRule(const char *a_section, const char *a_key, int &a_out)
{
	if (!a_section || !a_key)
		return false;

	const int category = CategoryFromSection(Lower(a_section));
	if (category < 0)
		return false;

	const std::string key = Lower(a_key);
	if (key == "glowcolor")
	{
		a_out = GlowColorOf(category);
		return true;
	}

	if (category >= kTypeCount)
		return false;

	const Rule &r = g_rules[category];
	if (key == "pick")						a_out = r.pick ? 1 : 0;
	else if (key == "minvalue")				a_out = r.minValue;
	else if (key == "minvalueperweight")	a_out = r.minVpw;
	else if (key == "minarmor")				a_out = r.minArmor;
	else if (key == "mindamage")			a_out = r.minDamage;
	else return false;
	return true;
}


bool AutoLoot::SetRule(const char *a_section, const char *a_key, int a_value, bool a_save)
{
	if (!a_section || !a_key)
		return false;

	const int category = CategoryFromSection(Lower(a_section));
	if (category < 0)
		return false;

	const std::string key = Lower(a_key);
	if (category >= kTypeCount)
	{
		if (key != "glowcolor")
			return false;
		g_extraGlow[category - kTypeCount] = (a_value < 0) ? 0 : ((a_value > 6) ? 6 : a_value);
	}
	else if (!ApplyRuleKey(g_rules[category], a_key, a_value))
	{
		return false;
	}

	if (!a_save)
		return true;

	// grava o valor ja limitado
	int stored = 0;
	GetRule(a_section, a_key, stored);

	char buf[16];
	sprintf_s(buf, "%d", stored);
	const std::string sectionName = SectionNameOf(category);
	if (!WritePrivateProfileStringA(sectionName.c_str(), a_key, buf, Settings::GetAutoLootIniPath()))
		_MESSAGE("AVISO: nao consegui gravar %s/%s no ficheiro de regras (erro %lu)", sectionName.c_str(), a_key, GetLastError());

	return true;
}


void AutoLoot::Reload()
{
	Load();
	Notify((Settings::iLanguage == 1) ? "Regras de auto-loot recarregadas." : "Auto-loot rules reloaded.");
}


void AutoLoot::RunAllInRadius()
{
	if (!Settings::bAutoLoot)
		return;

	const double t0 = NowMs();
	RunBurst(-1);
	const double dt = NowMs() - t0;

	if (Settings::bHLDebug)
		_MESSAGE("AutoLoot: rajada total (manter tecla) em %.3f ms", dt);
}


bool AutoLoot::MatchesRules(TESObjectREFR *a_ref)
{
	Hit hit = { nullptr, 0.0f, -1 };
	return Evaluate(a_ref, hit);
}
