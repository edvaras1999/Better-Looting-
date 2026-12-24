// Better Looting - ponte com o KHA-OS e pagina de definicoes (edicao KHA-OS, BL_KHAOS).
//
// Como a pagina se mantem segura (segue a pagina do QuickLoot IE LE de Mhacks79, que segue a ponte do Freerun LE):
//   * contexto proprio do Dear ImGui e backend DX9; nada do ImGui passa para o KHA-OS;
//   * um bloqueio recursivo em volta de cada uso desse contexto: o KHA-OS chama o procedimento da janela e o desenho
//     de threads diferentes, e o SetCapture volta a entrar;
//   * o tema do KHA-OS copia-se pelo seu snapshot em C e volta a aplicar-se quando a geracao muda;
//   * sem escrever nos sliders (ImGuiSliderFlags_NoInput): o numero nunca passa pelo locale do processo;
//   * os objetos do dispositivo sao devolvidos no fim de cada quadro;
//   * o quadro corre protegido e a pagina desliga-se depois de tres falhas;
//   * as alteracoes escrevem-se nos INI quando o controlo e solto; o jogo le os valores sem tocar no motor.
//
// Copyright (C) 2026 Mhacks79 (ponte e pagina do QuickLoot IE LE) e autores do Better Looting.
// GPL-3.0-or-later WITH the Modding and Linking exceptions.

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include <SKSE/DebugLog.h>

#include "Khaos.h"
#include "KhaosAPI.h"
#include "KhaosThemeAPI.h"
#include "Settings.h"
#include "AutoLoot.h"
#include "LootMenu.h"

#include "imgui.h"
#include "backends/imgui_impl_dx9.h"
#include "backends/imgui_impl_win32.h"

#ifndef WM_MOUSEHWHEEL
#define WM_MOUSEHWHEEL 0x020E
#endif

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace
{
	// ---------------------------------------------------------------- tabelas (geradas por tools/gen_mcm.py)
	struct ToggleDef { const char *key, *en, *pt; };
	struct SliderDef { const char *key, *en, *pt; int lo, hi; const char *fmt; };
	struct KeyDef { const char *key, *mod, *en, *pt; };
	struct PadDef { const char *key, *mod; };
	struct PadButton { int mask; const char *en, *pt; };
	struct CatDef { const char *name, *en, *pt; int extra; };

#include "KhaosTables.inl"

	const int kToggleCount = sizeof(kToggles) / sizeof(kToggles[0]);
	const int kSliderCount = sizeof(kSliders) / sizeof(kSliders[0]);
	const int kKeyCount = sizeof(kKeys) / sizeof(kKeys[0]);
	const int kPadCount = sizeof(kPads) / sizeof(kPads[0]);
	const int kPadButtonCount = sizeof(kPadButtons) / sizeof(kPadButtons[0]);
	const int kCatCount = sizeof(kCats) / sizeof(kCats[0]);
	const int kTypeCount = 30;		// as primeiras 30 categorias sao os tipos do apanhar automatico

	// ---------------------------------------------------------------- estado
	volatile LONG		s_hosted = 0;
	volatile LONG		s_open = 0;
	CRITICAL_SECTION	s_lock;
	bool				s_lockReady = false;
	ImGuiContext		*s_context = 0;
	void				*s_hwnd = 0;
	void				*s_device = 0;
	bool				s_backends = false;
	bool				s_failed = false;
	unsigned int		s_faults = 0;
	unsigned int		s_themeGeneration = 0xFFFFFFFF;
	KHAOS_UI_ThemeSnapshot s_theme;

	const char			*s_captureKey = 0;		// chave do INI cuja tecla se esta a capturar
	int					s_group = 0;			// grupo de tipos do apanhar automatico

	// ---------------------------------------------------------------- ajudantes
	const char *L(const char *en, const char *pt)
	{
		return (Settings::iLanguage == 1) ? pt : en;
	}

	int GetI(const char *key)
	{
		int v = 0;
		Settings::Get(key, v);
		return v;
	}

	void SetI(const char *key, int value, bool save)
	{
		if (save)
			Settings::SetAndSave(key, value);
		else
			Settings::Set(key, value);
	}

	const ToggleDef *FindToggle(const char *key)
	{
		for (int i = 0; i < kToggleCount; ++i)
			if (strcmp(kToggles[i].key, key) == 0)
				return &kToggles[i];
		return 0;
	}

	const SliderDef *FindSlider(const char *key)
	{
		for (int i = 0; i < kSliderCount; ++i)
			if (strcmp(kSliders[i].key, key) == 0)
				return &kSliders[i];
		return 0;
	}

	void MakeId(char *out, size_t size, const char *label, const char *key)
	{
		sprintf_s(out, size, "%s##%s", label, key);
	}

	void Toggle(const char *key)
	{
		const ToggleDef *d = FindToggle(key);
		if (!d)
			return;

		bool v = GetI(key) != 0;
		char id[192];
		MakeId(id, sizeof(id), L(d->en, d->pt), key);
		if (ImGui::Checkbox(id, &v))
			SetI(key, v ? 1 : 0, true);
	}

	void Toggle(const char *label, const char *key)
	{
		bool v = GetI(key) != 0;
		char id[192];
		MakeId(id, sizeof(id), label, key);
		if (ImGui::Checkbox(id, &v))
			SetI(key, v ? 1 : 0, true);
	}

	void Slider(const char *key)
	{
		const SliderDef *d = FindSlider(key);
		if (!d)
			return;

		int v = GetI(key);
		char id[192];
		MakeId(id, sizeof(id), L(d->en, d->pt), key);
		if (ImGui::SliderInt(id, &v, d->lo, d->hi, d->fmt, ImGuiSliderFlags_NoInput))
			SetI(key, v, false);
		if (ImGui::IsItemDeactivatedAfterEdit())
			SetI(key, GetI(key), true);
	}

	// lista de opcoes ligada a um valor inteiro do INI (valor = indice + deslocamento)
	bool ComboKey(const char *label, const char *key, const char *const *items, int count)
	{
		int v = GetI(key);
		if (v < 0) v = 0;
		if (v >= count) v = count - 1;
		char id[192];
		MakeId(id, sizeof(id), label, key);
		ImGui::SetNextItemWidth(240.0f);
		if (ImGui::Combo(id, &v, items, count))
		{
			SetI(key, v, true);
			return true;
		}
		return false;
	}

	const char *KeyName(int code, char *buf, int size)
	{
		if (code <= 0)
			return L("(none)", "(nenhuma)");

		if (code >= 256)
		{
			static const char *const names[] = { "Mouse left", "Mouse right", "Mouse middle", "Mouse 4", "Mouse 5", "Mouse 6", "Mouse 7", "Mouse 8", "Wheel up", "Wheel down" };
			const int idx = code - 256;
			if (idx >= 0 && idx < 10)
				return names[idx];
			sprintf_s(buf, size, "Mouse %d", idx + 1);
			return buf;
		}

		const LONG lparam = ((code & 0x7F) << 16) | ((code & 0x80) ? (1 << 24) : 0);
		if (GetKeyNameTextA(lparam, buf, size) > 0)
			return buf;

		sprintf_s(buf, size, "Key %d", code);
		return buf;
	}

	void KeyRow(int i)
	{
		const KeyDef &k = kKeys[i];
		ImGui::PushID(i);
		ImGui::TextUnformatted(L(k.en, k.pt));
		ImGui::SameLine(300.0f);

		char name[64];
		const bool capturing = s_captureKey && strcmp(s_captureKey, k.key) == 0;
		char label[96];
		sprintf_s(label, "%s##key", capturing ? L("press a key...", "carrega numa tecla...") : KeyName(GetI(k.key), name, sizeof(name)));
		if (ImGui::Button(label, ImVec2(170.0f, 0.0f)))
			s_captureKey = capturing ? 0 : k.key;

		if (k.mod[0])
		{
			const char *mods[] = { L("None", "Nenhum"), "Shift", "Ctrl", "Alt" };
			ImGui::SameLine();
			ImGui::SetNextItemWidth(100.0f);
			int v = GetI(k.mod);
			if (v < 0 || v > 3) v = 0;
			if (ImGui::Combo("##mod", &v, mods, 4))
				SetI(k.mod, v, true);
		}
		ImGui::PopID();
	}

	int PadIndex(int mask)
	{
		for (int i = 0; i < kPadButtonCount; ++i)
			if (kPadButtons[i].mask == mask)
				return i;
		return 0;
	}

	void PadRow(int i)
	{
		const PadDef &p = kPads[i];
		const KeyDef &k = kKeys[i];				// os textos sao os da tecla correspondente
		ImGui::PushID(1000 + i);
		ImGui::TextUnformatted(L(k.en, k.pt));
		ImGui::SameLine(300.0f);

		const char *buttons[17];
		for (int b = 0; b < kPadButtonCount && b < 17; ++b)
			buttons[b] = L(kPadButtons[b].en, kPadButtons[b].pt);

		int cur = PadIndex(GetI(p.key));
		ImGui::SetNextItemWidth(170.0f);
		if (ImGui::Combo("##button", &cur, buttons, kPadButtonCount))
			SetI(p.key, kPadButtons[cur].mask, true);

		if (p.mod[0])
		{
			const char *mods[] = { L("None", "Nenhum"), "LB", "RB", "LT", "RT" };
			static const int masks[] = { 0, 256, 512, 9, 10 };
			int mv = GetI(p.mod);
			int mi = 0;
			for (int m = 0; m < 5; ++m)
				if (masks[m] == mv)
					mi = m;
			ImGui::SameLine();
			ImGui::SetNextItemWidth(100.0f);
			if (ImGui::Combo("##padmod", &mi, mods, 5))
				SetI(p.mod, masks[mi], true);
		}
		ImGui::PopID();
	}

	void Section(char *out, size_t size, int category)
	{
		sprintf_s(out, size, "%s.%s", category < kTypeCount ? "Type" : "Category", kCats[category].name);
	}

	void GlowOptions(const char **out)
	{
		out[0] = L("Off", "Desligado");
		out[1] = L("Classic (original look)", "Classico (o original)");
		out[2] = L("Gold", "Dourado");
		out[3] = L("White", "Branco");
		out[4] = L("Green", "Verde");
		out[5] = L("Cyan", "Ciano");
		out[6] = L("Red", "Vermelho");
	}

	void RuleSlider(int category, const char *ruleKey, const char *label, int lo, int hi)
	{
		char section[96];
		Section(section, sizeof(section), category);

		int v = 0;
		AutoLoot::GetRule(section, ruleKey, v);

		char id[192];
		sprintf_s(id, "%s##%s%d", label, ruleKey, category);
		if (ImGui::SliderInt(id, &v, lo, hi, "%d", ImGuiSliderFlags_NoInput))
			AutoLoot::SetRule(section, ruleKey, v, false);
		if (ImGui::IsItemDeactivatedAfterEdit())
		{
			AutoLoot::GetRule(section, ruleKey, v);
			AutoLoot::SetRule(section, ruleKey, v, true);
		}
	}

	// ---------------------------------------------------------------- paginas
	void PageGeneral()
	{
		const char *languages[] = { "English", "Portugues" };
		ImGui::SeparatorText(L("Language and look", "Idioma e visual"));
		ComboKey(L("Language", "Idioma"), "iLanguage", languages, 2);

		const char *visuals[] = { "Redesigned", "Original (QuickLootIE)" };
		if (ComboKey(L("Loot window look", "Visual da janela de loot"), "iVisual", visuals, 2))
		{
			Settings::SetCustomSwfAndSave("");
			LootMenu::RequestVisualReload();
		}
		{
			static std::vector<std::string> s_skins;
			static DWORD s_lastScan = 0;
			const DWORD now = GetTickCount();
			if (s_lastScan == 0 || now - s_lastScan > 5000)
			{
				s_lastScan = now;
				s_skins.clear();
				WIN32_FIND_DATAA fd;
				HANDLE h = FindFirstFileA("Data\\Interface\\LootMenu*.swf", &fd);
				if (h != INVALID_HANDLE_VALUE)
				{
					do
					{
						if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
							s_skins.push_back(fd.cFileName);
					} while (FindNextFileA(h, &fd));
					FindClose(h);
				}
			}
			if (!s_skins.empty())
			{
				const char *curLabel = Settings::sCustomSwf[0] ? Settings::sCustomSwf : L("(Auto / preset above)", "(Auto / opcoes acima)");
				if (ImGui::BeginCombo(L("Custom SWF skin", "Skin SWF personalizada"), curLabel))
				{
					if (ImGui::Selectable(L("(Auto / preset above)", "(Auto / opcoes acima)"), Settings::sCustomSwf[0] == 0))
					{
						Settings::SetCustomSwfAndSave("");
						LootMenu::RequestVisualReload();
					}
					for (size_t i = 0; i < s_skins.size(); ++i)
					{
						const bool sel = (_stricmp(Settings::sCustomSwf, s_skins[i].c_str()) == 0);
						if (ImGui::Selectable(s_skins[i].c_str(), sel))
						{
							Settings::SetCustomSwfAndSave(s_skins[i].c_str());
							LootMenu::RequestVisualReload();
						}
					}
					ImGui::EndCombo();
				}
			}
		}

		ImGui::SeparatorText(L("Loot window mode", "Modo da janela de loot"));
		const char *modes[] = { L("Standard", "Padrao"), L("Passive (select the menu to use it)", "Passivo (selecionar o menu para o usar)") };
		ComboKey(L("Mode", "Modo"), "iLootMode", modes, 2);
		Toggle("bKeepOpenNear");
		Slider("iKeepOpenDistance");
		Toggle("bEngageByScroll");
		{
			int ap = GetI("iAlphaPassive");
			if (ImGui::SliderInt(L("Passive mode opacity (%)", "Opacidade no modo passivo (%)"), &ap, 10, 100, "%d%%", ImGuiSliderFlags_NoInput))
				SetI("iAlphaPassive", ap, false);
			if (ImGui::IsItemDeactivatedAfterEdit())
				SetI("iAlphaPassive", GetI("iAlphaPassive"), true);
		}

		ImGui::SeparatorText(L("Behavior", "Comportamento"));
		Toggle("bDisableInCombat");
		Toggle("bDisableTheft");
		Toggle("bDisablePickpocketing");
		Toggle("bDisableIfEmpty");
		Toggle("bCloseIfEmpty");

		ImGui::SeparatorText(L("Sorting", "Ordenacao"));
		Toggle("bSortByCategory");
		const char *sorts[] = { L("Name", "Nome"), L("Value", "Valor"), L("Weight", "Peso"), L("Value per weight", "Valor por peso") };
		ComboKey(L("Sort by", "Ordenar por"), "iSortBy", sorts, 4);
		Toggle("bSortDescending");
		Toggle("bSortWeightlessFirst");

		ImGui::SeparatorText(L("Window size and lines", "Tamanho e linhas da janela"));
		Slider("iScale");
		Slider("iMaxLines");
		Slider("iMinLines");
		Slider("iItemLimit");

		ImGui::SeparatorText(L("Window position", "Posicao da janela"));
		const char *anchorsX[] = { L("Left", "Esquerda"), L("Center", "Centro"), L("Right", "Direita") };
		const char *anchorsY[] = { L("Top", "Topo"), L("Center", "Centro"), L("Bottom", "Base") };
		ComboKey(L("Horizontal anchor", "Ancora horizontal"), "iAnchorX", anchorsX, 3);
		ComboKey(L("Vertical anchor", "Ancora vertical"), "iAnchorY", anchorsY, 3);
		Slider("iOffsetX");
		Slider("iOffsetY");

		ImGui::SeparatorText(L("Window opacity", "Opacidade da janela"));
		Slider("iAlphaNormal");
		Slider("iAlphaEmpty");

		ImGui::SeparatorText(L("Columns and icons", "Colunas e icones"));
		Toggle("bShowValue");
		Toggle("bShowWeight");
		Toggle("bShowValuePerWeight");
		Toggle("bShowItemIcons");

		ImGui::SeparatorText(L("v0.19 Options & Readability", "Opcoes v0.19 e Legibilidade"));
		{
			bool v = GetI("bShowPickpocketChance") != 0;
			if (ImGui::Checkbox(L("Show pickpocket chance (%) and colors", "Mostrar chance de pickpocket (%) e cores"), &v))
				SetI("bShowPickpocketChance", v ? 1 : 0, true);
			v = GetI("bSmartItemColors") != 0;
			if (ImGui::Checkbox(L("Smart item colors (books, enchanted, quest)", "Cores inteligentes (livros, encantados, missao)"), &v))
				SetI("bSmartItemColors", v ? 1 : 0, true);
			v = GetI("bBlockTakeAllOverweight") != 0;
			if (ImGui::Checkbox(L("Block Take All when overweight", "Bloquear Pegar Tudo ao exceder peso"), &v))
				SetI("bBlockTakeAllOverweight", v ? 1 : 0, true);
			int fs = GetI("iKhaosFontScale");
			if (ImGui::SliderInt(L("KHA-OS font scale (%)", "Escala da fonte KHA-OS (%)"), &fs, 100, 250, "%d%%", ImGuiSliderFlags_NoInput))
			{
				SetI("iKhaosFontScale", fs, false);
				s_themeGeneration = 0xFFFFFFFF;
			}
			if (ImGui::IsItemDeactivatedAfterEdit())
				SetI("iKhaosFontScale", GetI("iKhaosFontScale"), true);
			ImGui::TextDisabled("%s", L("Custom SWF skin: edit sCustomSwf in BetterLooting.ini.", "SWF personalizado: edita sCustomSwf em BetterLooting.ini."));
		}
	}

	void PageControls()
	{
		if (ImGui::CollapsingHeader(L("Keyboard and mouse", "Teclado e rato"), ImGuiTreeNodeFlags_DefaultOpen))
		{
			ImGui::TextDisabled("%s", L("Click a key, then press the new key or mouse button (Esc cancels, Backspace clears).",
				"Clica numa tecla e carrega na nova tecla ou botao do rato (Esc cancela, Backspace limpa)."));
			for (int i = 0; i < 7; ++i)
				KeyRow(i);
			ImGui::SeparatorText(L("Passive mode", "Modo passivo"));
			KeyRow(10);
			ImGui::SeparatorText(L("Area scan", "Varrimento"));
			KeyRow(7);
			ImGui::SeparatorText(L("Auto-loot activation", "Ativacao do apanhar automatico"));
			KeyRow(8);
			KeyRow(9);
		}

		if (ImGui::CollapsingHeader(L("Gamepad", "Comando"), ImGuiTreeNodeFlags_DefaultOpen))
		{
			for (int i = 0; i < 7; ++i)
				PadRow(i);
			ImGui::SeparatorText(L("Passive mode", "Modo passivo"));
			PadRow(10);
			ImGui::SeparatorText(L("Area scan", "Varrimento"));
			PadRow(7);
			ImGui::SeparatorText(L("Auto-loot activation", "Ativacao do apanhar automatico"));
			PadRow(8);
			PadRow(9);
		}

		ImGui::SeparatorText(L("Timing", "Tempos"));
		Slider("iSearchHoldMs");
		Slider("iHLScanHoldMs");
		Slider("iALHoldMs");
	}

	void PageHighlight()
	{
		ImGui::SeparatorText(L("Highlight module", "Modulo de realce"));
		Toggle("bHLModule");

		ImGui::SeparatorText(L("Crosshair highlight", "Realce na mira"));
		Toggle("bHLEnabled");
		Toggle("bHLRedStealable");
		Toggle("bHLIgnoreUnnamed");
		Slider("iHLCrosshairMs");
		Slider("iHLFillPercent");
		{
			const char *hlStyles[] = {
				L("Soft improved (subtle fill + smooth rim)", "Suave melhorado (preenchimento minimo + borda suave)"),
				L("Thin outline only (no fill)", "Contorno fino (sem preenchimento)")
			};
			ComboKey(L("Highlight style", "Estilo do realce"), "iHLStyle", hlStyles, 2);
		}

		ImGui::SeparatorText(L("Area scan", "Varrimento por raio"));
		Toggle("bHLScanEnabled");
		Slider("iHLScanRadius");
		Slider("iHLScanMs");
		Slider("iHLScanMax");

		ImGui::SeparatorText(L("Glow color by category (crosshair, area scan)", "Cor do brilho por categoria (mira e varrimento)"));
		const char *glow[7];
		GlowOptions(glow);
		for (int i = 0; i < kCatCount; ++i)
		{
			char section[96];
			Section(section, sizeof(section), i);
			int v = 0;
			AutoLoot::GetRule(section, "GlowColor", v);
			if (v < 0 || v > 6) v = 0;

			char id[160];
			sprintf_s(id, "%s##glow%d", L(kCats[i].en, kCats[i].pt), i);
			ImGui::SetNextItemWidth(240.0f);
			if (ImGui::Combo(id, &v, glow, 7))
				AutoLoot::SetRule(section, "GlowColor", v, true);
		}
	}

	void PageAutoLoot()
	{
		ImGui::SeparatorText(L("Auto-loot (pick up by radius)", "Apanhar automatico (por raio)"));
		ImGui::TextWrapped("%s", L("When you pick something up from the ground, it picks up the rest of its category nearby. It never takes what is owned by someone, corpses or containers, and pauses in combat.",
			"Quando apanhas algo do chao, apanha o resto da categoria que esta perto. Nunca toca no que tem dono, em cadaveres nem em contentores, e fica em pausa em combate."));
		Toggle("bAutoLoot");
		Toggle("bALAlways");
		Slider("iALPickupRadius");
		Slider("iALMaxPerTick");
		Slider("iALTimedMinutes");
		{
			int mh = GetI("iALMassHoldMs");
			if (ImGui::SliderInt(L("Hold loot key for mass auto-loot (ms, 0=off)", "Segurar tecla de loot para auto-loot total (ms, 0=off)"), &mh, 0, 10000, "%d ms", ImGuiSliderFlags_NoInput))
				SetI("iALMassHoldMs", mh, false);
			if (ImGui::IsItemDeactivatedAfterEdit())
				SetI("iALMassHoldMs", GetI("iALMassHoldMs"), true);
			if (ImGui::Button(L("Reload BetterLooting_AutoLoot.ini", "Recarregar BetterLooting_AutoLoot.ini")))
				AutoLoot::Reload();
		}

		ImGui::SeparatorText(L("Rules by group", "Regras por grupo"));
		static const int first[] = { 0, 5, 10, 15, 19, 26 };
		static const int last[] = { 4, 9, 14, 18, 25, 29 };
		const char *groups[] = { L("Weapons and ammo", "Armas e municao"), L("Armor and jewelry", "Armaduras e joias"),
			L("Consumables", "Consumiveis"), L("Books and keys", "Livros e chaves"), L("Valuables", "Valiosos"), L("Other", "Outros") };

		if (ImGui::BeginTabBar("bl_al_groups"))
		{
			for (int g = 0; g < 6; ++g)
			{
				char tab[96];
				sprintf_s(tab, "%s##g%d", groups[g], g);
				if (ImGui::BeginTabItem(tab))
				{
					s_group = g;
					for (int i = first[g]; i <= last[g]; ++i)
					{
						char section[96];
						Section(section, sizeof(section), i);
						ImGui::PushID(i);
						ImGui::SeparatorText(L(kCats[i].en, kCats[i].pt));

						int pick = 0;
						AutoLoot::GetRule(section, "Pick", pick);
						bool b = pick != 0;
						if (ImGui::Checkbox(L("Pick up", "Apanhar"), &b))
							AutoLoot::SetRule(section, "Pick", b ? 1 : 0, true);

						if (i < 28)
						{
							RuleSlider(i, "MinValue", L("Minimum value", "Valor minimo"), 0, 5000);
							RuleSlider(i, "MinValuePerWeight", L("Minimum value per weight", "Valor por peso minimo"), 0, 500);
							if (kCats[i].extra == 1)
								RuleSlider(i, "MinArmor", L("Minimum armor rating", "Armadura minima"), 0, 200);
							else if (kCats[i].extra == 2)
								RuleSlider(i, "MinDamage", L("Minimum damage", "Dano minimo"), 0, 300);
						}
						ImGui::PopID();
					}
					ImGui::EndTabItem();
				}
			}
			ImGui::EndTabBar();
		}
		ImGui::TextDisabled("%s", L("Name filters and forbid lists: BetterLooting_AutoLoot.ini.", "Filtros de nome e listas de proibicao: BetterLooting_AutoLoot.ini."));
	}

	void PageDetails()
	{
		Toggle(L("Enable Details Card", "Ativar Cartao de Detalhes"), "bDetailsEnabled");
		Toggle(L("Show on world items (crosshair)", "Mostrar em itens no mundo (mira)"), "bDetailsWorld");
		const char *sides[] = { L("Left", "Esquerda"), L("Right", "Direita"), L("Below", "Por baixo") };
		ComboKey(L("Card position", "Posicao do cartao"), "iDetailsSide", sides, 3);
		int sc = GetI("iDetailsScale");
		if (ImGui::SliderInt(L("Card scale (%)", "Escala do cartao (%)"), &sc, 50, 200))
			SetI("iDetailsScale", sc, false);
		if (ImGui::IsItemDeactivatedAfterEdit())
			SetI("iDetailsScale", GetI("iDetailsScale"), true);
		int op = GetI("iDetailsBgOpacity");
		if (ImGui::SliderInt(L("Background opacity (%)", "Opacidade do fundo (%)"), &op, 0, 100))
			SetI("iDetailsBgOpacity", op, false);
		if (ImGui::IsItemDeactivatedAfterEdit())
			SetI("iDetailsBgOpacity", GetI("iDetailsBgOpacity"), true);
		Toggle(L("Show category icons", "Mostrar icones de categoria"), "bDetailsIcons");
		Toggle(L("Compare vs equipped weapon", "Comparar com arma equipada"), "bDetailsCompare");
		int rows = GetI("iDetailsMaxRows");
		if (ImGui::SliderInt(L("Max info rows", "Maximo de linhas"), &rows, 1, 8))
			SetI("iDetailsMaxRows", rows, false);
		if (ImGui::IsItemDeactivatedAfterEdit())
			SetI("iDetailsMaxRows", GetI("iDetailsMaxRows"), true);
		Toggle(L("Show plugin mod index (hex)", "Mostrar indice do plugin (hex)"), "bDetailsPluginSource");

		ImGui::SeparatorText(L("CompareEquipmentLE (external plugin)", "CompareEquipmentLE (plugin externo)"));
		{
			const char *ceIni = "Data\\SKSE\\Plugins\\CompareEquipmentLE.ini";
			const bool ceLoaded = (GetModuleHandleA("CompareEquipmentLE.dll") != nullptr);
			ImGui::TextDisabled(ceLoaded
				? L("Status: loaded (DetailsCard auto-hides while comparing)", "Estado: carregado (DetailsCard esconde-se ao comparar)")
				: L("Status: not loaded (settings still saved to CompareEquipmentLE.ini)", "Estado: nao carregado (opcoes guardam-se em CompareEquipmentLE.ini)"));

			auto readInt = [ceIni](const char *sec, const char *key, int def) -> int {
				return (int)GetPrivateProfileIntA(sec, key, def, ceIni);
			};
			auto writeInt = [ceIni](const char *sec, const char *key, int val) {
				char buf[32];
				sprintf_s(buf, "%d", val);
				WritePrivateProfileStringA(sec, key, buf, ceIni);
			};

			bool ceEn = readInt("General", "bEnabled", 1) != 0;
			if (ImGui::Checkbox(L("Enable CompareEquipmentLE", "Ativar CompareEquipmentLE"), &ceEn))
				writeInt("General", "bEnabled", ceEn ? 1 : 0);

			bool ceBL = readInt("BetterLooting", "bEnabled", 1) != 0;
			if (ImGui::Checkbox(L("Use Better Looting selection (QuickLoot)", "Usar selecao do Better Looting (QuickLoot)"), &ceBL))
				writeInt("BetterLooting", "bEnabled", ceBL ? 1 : 0);

			bool ceWorld = readInt("OutOfMenu", "bEnabled", 1) != 0;
			if (ImGui::Checkbox(L("Enable in world (crosshair)", "Ativar no mundo (mira)"), &ceWorld))
				writeInt("OutOfMenu", "bEnabled", ceWorld ? 1 : 0);

			bool ceToggle = readInt("OutOfMenu", "bToggleMode", 1) != 0;
			if (ImGui::Checkbox(L("Toggle mode (off = hold key)", "Modo alternar (desligado = manter tecla)"), &ceToggle))
				writeInt("OutOfMenu", "bToggleMode", ceToggle ? 1 : 0);

			int ceScale = readInt("General", "iScale", 100);
			if (ImGui::SliderInt(L("Compare card scale (%)", "Escala dos cartoes de comparacao (%)"), &ceScale, 50, 200, "%d%%", ImGuiSliderFlags_NoInput))
				writeInt("General", "iScale", ceScale);

			int ceAlpha = readInt("General", "iBgAlpha", 88);
			if (ImGui::SliderInt(L("Compare background opacity (%)", "Opacidade do fundo de comparacao (%)"), &ceAlpha, 0, 100, "%d%%", ImGuiSliderFlags_NoInput))
				writeInt("General", "iBgAlpha", ceAlpha);

			int ceVK = readInt("Controls", "iCompareKeyVK", 86);
			if (ImGui::SliderInt(L("Compare hotkey (VK code, 86 = V)", "Tecla de comparacao (codigo VK, 86 = V)"), &ceVK, 8, 222, "%d", ImGuiSliderFlags_NoInput))
				writeInt("Controls", "iCompareKeyVK", ceVK);
		}
	}

	void PageCorpses()
	{
		ImGui::SeparatorText(L("Lootable corpses", "Cadaveres com loot"));
		Toggle("bHLCorpses");
		const char *glow[7];
		GlowOptions(glow);
		ComboKey(L("Corpse glow", "Brilho dos cadaveres"), "iHLCorpseGlow", glow, 7);
		Slider("iHLCorpseMaxDist");
		Toggle("bHLCorpseHideSearched");
		Toggle("bHLCorpseAlways");

		ImGui::SeparatorText(L("Corpse loot filters", "Filtros do loot dos cadaveres"));
		Toggle("bHLCorpseFilter");
		Toggle("bHLCFQuest");
		Toggle("bHLCFKey");
		Toggle("bHLCFEnchanted");
		Toggle("bHLCFBooks");
		Toggle("bHLCFConsumables");
		Slider("iHLCMinValue");
	}

	void DrawWindow(bool *open)
	{
		ImGui::SetNextWindowSize(ImVec2(820.0f, 640.0f), ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowPos(ImVec2(80.0f, 80.0f), ImGuiCond_FirstUseEver);
		if (ImGui::Begin("Better Looting", open))
		{
			if (ImGui::BeginTabBar("bl_pages"))
			{
				if (ImGui::BeginTabItem(L("General", "Geral")))			{ if (ImGui::BeginChild("bl_scroll_gen", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar)) PageGeneral();	ImGui::EndChild(); ImGui::EndTabItem(); }
				if (ImGui::BeginTabItem(L("Controls", "Controlos")))	{ if (ImGui::BeginChild("bl_scroll_ctl", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar)) PageControls();	ImGui::EndChild(); ImGui::EndTabItem(); }
				if (ImGui::BeginTabItem(L("Highlight", "Realce")))		{ if (ImGui::BeginChild("bl_scroll_hl", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar)) PageHighlight();	ImGui::EndChild(); ImGui::EndTabItem(); }
				if (ImGui::BeginTabItem(L("Details", "Detalhes")))		{ if (ImGui::BeginChild("bl_scroll_det", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar)) PageDetails();	ImGui::EndChild(); ImGui::EndTabItem(); }
				if (ImGui::BeginTabItem(L("Auto-loot", "Apanhar auto")))	{ if (ImGui::BeginChild("bl_scroll_al", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar)) PageAutoLoot();	ImGui::EndChild(); ImGui::EndTabItem(); }
				if (ImGui::BeginTabItem(L("Corpses", "Cadaveres")))		{ if (ImGui::BeginChild("bl_scroll_crp", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar)) PageCorpses();	ImGui::EndChild(); ImGui::EndTabItem(); }
				ImGui::EndTabBar();
			}
			ImGui::Spacing();
			ImGui::Separator();
			ImGui::TextDisabled("%s", L("Saved to Data\\SKSE\\Plugins\\BetterLooting.ini and BetterLooting_AutoLoot.ini as you change it.",
				"Gravado em Data\\SKSE\\Plugins\\BetterLooting.ini e BetterLooting_AutoLoot.ini a medida que mudas."));
		}
		ImGui::End();
	}

	// ---------------------------------------------------------------- tema do KHA-OS
	const int kThemeMap[KHAOS_UI_COLOR_COUNT] =
	{
		ImGuiCol_Text, ImGuiCol_TextDisabled, ImGuiCol_WindowBg, ImGuiCol_ChildBg, ImGuiCol_PopupBg,
		ImGuiCol_Border, ImGuiCol_BorderShadow, ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered,
		ImGuiCol_FrameBgActive, ImGuiCol_TitleBg, ImGuiCol_TitleBgActive, ImGuiCol_TitleBgCollapsed,
		ImGuiCol_MenuBarBg, ImGuiCol_ScrollbarBg, ImGuiCol_ScrollbarGrab, ImGuiCol_ScrollbarGrabHovered,
		ImGuiCol_ScrollbarGrabActive, ImGuiCol_CheckMark, ImGuiCol_SliderGrab, ImGuiCol_SliderGrabActive,
		ImGuiCol_Button, ImGuiCol_ButtonHovered, ImGuiCol_ButtonActive, ImGuiCol_Header,
		ImGuiCol_HeaderHovered, ImGuiCol_HeaderActive, ImGuiCol_Separator, ImGuiCol_SeparatorHovered,
		ImGuiCol_SeparatorActive, ImGuiCol_ResizeGrip, ImGuiCol_ResizeGripHovered,
		ImGuiCol_ResizeGripActive, ImGuiCol_Tab, ImGuiCol_TabHovered, ImGuiCol_TabSelected,
		ImGuiCol_TabDimmed, ImGuiCol_TabDimmedSelected, ImGuiCol_PlotLines, ImGuiCol_PlotLinesHovered,
		ImGuiCol_PlotHistogram, ImGuiCol_PlotHistogramHovered, ImGuiCol_TextSelectedBg,
		ImGuiCol_DragDropTarget, ImGuiCol_NavCursor, ImGuiCol_NavWindowingHighlight,
		ImGuiCol_NavWindowingDimBg, ImGuiCol_ModalWindowDimBg, ImGuiCol_TableHeaderBg,
		ImGuiCol_TableBorderStrong, ImGuiCol_TableBorderLight, ImGuiCol_TableRowBg,
		ImGuiCol_TableRowBgAlt
	};

	void FollowTheHubTheme()
	{
		HMODULE khaos = GetModuleHandleA("KHAOS.dll");
		if (!khaos) return;
		KHAOS_UI_GetThemeGenerationFn generation = (KHAOS_UI_GetThemeGenerationFn)GetProcAddress(khaos, "KHAOS_UI_GetThemeGeneration");
		KHAOS_UI_GetThemeSnapshotFn snapshot = (KHAOS_UI_GetThemeSnapshotFn)GetProcAddress(khaos, "KHAOS_UI_GetThemeSnapshot");
		if (!generation || !snapshot) return;
		const unsigned int now = generation();
		if (now == s_themeGeneration) return;
		KHAOS_UI_ThemeSnapshot &theme = s_theme;
		memset(&theme, 0, sizeof(theme));
		theme.apiVersion = KHAOS_UI_THEME_API_VERSION;
		theme.structSize = sizeof(theme);
		if (!snapshot(&theme)) return;
		if (theme.apiVersion != KHAOS_UI_THEME_API_VERSION || theme.structSize < sizeof(theme)) return;
		ImGuiStyle &style = ImGui::GetStyle();
		style = ImGuiStyle();
		ImGui::StyleColorsDark(&style);
		const unsigned int count = theme.colorCount < KHAOS_UI_COLOR_COUNT ? theme.colorCount : KHAOS_UI_COLOR_COUNT;
		for (unsigned int i = 0; i < count; ++i)
			style.Colors[kThemeMap[i]] = ImVec4(theme.colors[i][0], theme.colors[i][1], theme.colors[i][2], theme.colors[i][3]);
		style.Alpha = theme.alpha > 0.0f ? theme.alpha : 1.0f;
		style.DisabledAlpha = theme.disabledAlpha;
		style.WindowPadding = ImVec2(theme.windowPadding[0], theme.windowPadding[1]);
		style.WindowRounding = theme.windowRounding;
		style.WindowBorderSize = theme.windowBorderSize;
		style.ChildRounding = theme.childRounding;
		style.ChildBorderSize = theme.childBorderSize;
		style.PopupRounding = theme.popupRounding;
		style.PopupBorderSize = theme.popupBorderSize;
		style.FramePadding = ImVec2(theme.framePadding[0], theme.framePadding[1]);
		style.FrameRounding = theme.frameRounding;
		style.FrameBorderSize = theme.frameBorderSize;
		style.ItemSpacing = ImVec2(theme.itemSpacing[0], theme.itemSpacing[1]);
		style.ItemInnerSpacing = ImVec2(theme.itemInnerSpacing[0], theme.itemInnerSpacing[1]);
		style.IndentSpacing = theme.indentSpacing;
		style.ScrollbarSize = (theme.scrollbarSize >= 18.0f) ? theme.scrollbarSize : 18.0f;
		style.ScrollbarRounding = theme.scrollbarRounding;
		style.GrabMinSize = (theme.grabMinSize >= 16.0f) ? theme.grabMinSize : 16.0f;
		style.GrabRounding = theme.grabRounding;
		style.TabRounding = theme.tabRounding;
		const float hubScale = (theme.uiScale >= 0.5f && theme.uiScale <= 4.0f) ? theme.uiScale : 1.0f;
		const float userFontScale = (float)Settings::iKhaosFontScale * 0.01f;
		style.ScaleAllSizes(hubScale);
		style.FontScaleMain = hubScale * (userFontScale >= 1.0f ? userFontScale : 1.0f);
		s_themeGeneration = now;
	}

	// ---------------------------------------------------------------- quadro
	void ShutdownBackends()
	{
		if (s_backends) { ImGui_ImplDX9_Shutdown(); ImGui_ImplWin32_Shutdown(); s_backends = false; }
		s_device = 0;
	}

	bool EnsureContext()
	{
		if (s_context) return true;
		s_context = ImGui::CreateContext();
		if (!s_context) return false;
		ImGui::SetCurrentContext(s_context);
		ImGuiIO &io = ImGui::GetIO();
		io.IniFilename = 0;
		io.LogFilename = 0;
		io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

		// fonte maior e mais nitida para 1080p/1440p (Windows Segoe UI -> Arial -> default ImGui)
		const char *fontPaths[] = {
			"C:\\Windows\\Fonts\\segoeui.ttf",
			"C:\\Windows\\Fonts\\arial.ttf"
		};
		bool loadedTtf = false;
		for (int i = 0; i < 2; ++i)
		{
			if (GetFileAttributesA(fontPaths[i]) != INVALID_FILE_ATTRIBUTES)
			{
				if (io.Fonts->AddFontFromFileTTF(fontPaths[i], 18.0f, nullptr, io.Fonts->GetGlyphRangesDefault()))
				{
					loadedTtf = true;
					break;
				}
			}
		}
		if (!loadedTtf)
			io.Fonts->AddFontDefault();

		ImGui::StyleColorsDark();
		ImGui::GetStyle().FontScaleMain = (float)Settings::iKhaosFontScale * 0.01f;
		return true;
	}

	bool EnsureBackends(void *hwnd, void *device)
	{
		if (s_backends && s_hwnd == hwnd && s_device == device) return true;
		ShutdownBackends();
		if (!ImGui_ImplWin32_Init(hwnd)) return false;
		if (!ImGui_ImplDX9_Init((IDirect3DDevice9 *)device)) { ImGui_ImplWin32_Shutdown(); return false; }
		s_hwnd = hwnd; s_device = device; s_backends = true;
		s_themeGeneration = 0xFFFFFFFF;
		return true;
	}

	// executa uma funcao protegida; depois de tres falhas a pagina desliga-se (sem rebentar o jogo)
	bool RunGuarded(void (*fn)(), const char *what)
	{
		__try
		{
			fn();
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			++s_faults;
			_MESSAGE("KHA-OS: falha em %s (%u)", what, s_faults);
			if (s_faults >= 3)
				s_failed = true;
			return false;
		}
	}

	void *s_frameHwnd = 0;
	void *s_frameDevice = 0;
	int s_frameW = 0, s_frameH = 0;

	void FrameBody()
	{
		if (!EnsureContext() || !EnsureBackends(s_frameHwnd, s_frameDevice)) { s_failed = true; return; }
		ImGui::SetCurrentContext(s_context);
		FollowTheHubTheme();
		ImGui_ImplDX9_NewFrame();
		ImGui_ImplWin32_NewFrame();
		if (s_frameW > 0 && s_frameH > 0) ImGui::GetIO().DisplaySize = ImVec2((float)s_frameW, (float)s_frameH);
		ImGui::NewFrame();
		bool open = true;
		DrawWindow(&open);
		if (!open) { InterlockedExchange(&s_open, 0); s_captureKey = 0; }
		ImGui::EndFrame();
		ImGui::Render();
		ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
		ImGui_ImplDX9_InvalidateDeviceObjects();
	}

	void RenderFrame(void *hwnd, void *device, int width, int height)
	{
		if (s_failed || !hwnd || !device) return;
		s_frameHwnd = hwnd; s_frameDevice = device; s_frameW = width; s_frameH = height;
		if (!RunGuarded(FrameBody, "o quadro do KHA-OS"))
		{
			s_captureKey = 0;
			if (s_failed) InterlockedExchange(&s_open, 0);
		}
	}

	// captura de teclas pelas mensagens da janela: codigo DirectInput = bits 16-23, +0x80 se for tecla estendida
	bool Capture(unsigned int message, std::uintptr_t wParam, std::intptr_t lParam)
	{
		if (!s_captureKey) return false;
		int code = 0;
		if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN)
		{
			if (wParam == VK_ESCAPE) { s_captureKey = 0; return true; }
			if (wParam == VK_BACK) code = -1;
			else
			{
				code = (int)((lParam >> 16) & 0xFF);
				if (lParam & (1 << 24)) code |= 0x80;
				if (!code) return true;
			}
		}
		else if (message == WM_LBUTTONDOWN) code = 256;
		else if (message == WM_RBUTTONDOWN) code = 257;
		else if (message == WM_MBUTTONDOWN) code = 258;
		else if (message == WM_XBUTTONDOWN) code = (HIWORD(wParam) == XBUTTON1) ? 259 : 260;
		else if (message == WM_MOUSEWHEEL) code = ((short)HIWORD(wParam) > 0) ? 264 : 265;
		else return message == WM_KEYUP || message == WM_SYSKEYUP || message == WM_CHAR;

		// Backspace limpa (0 = sem tecla); o limite minimo de cada definicao corrige o resto
		SetI(s_captureKey, code < 0 ? 0 : code, true);
		s_captureKey = 0;
		return true;
	}

	void *s_wpHwnd = 0;
	unsigned int s_wpMessage = 0;
	std::uintptr_t s_wpW = 0;
	std::intptr_t s_wpL = 0;
	bool s_wpResult = false;

	void WndProcBody()
	{
		// Copiado primeiro: o SetCapture pode voltar a entrar neste procedimento e escrever por cima.
		void *const hwnd = s_wpHwnd;
		const unsigned int message = s_wpMessage;
		const std::uintptr_t wParam = s_wpW;
		const std::intptr_t lParam = s_wpL;
		bool result = false;
		if (Capture(message, wParam, lParam)) { s_wpResult = true; return; }
		ImGui::SetCurrentContext(s_context);
		ImGui_ImplWin32_WndProcHandler((HWND)hwnd, message, (WPARAM)wParam, (LPARAM)lParam);
		const ImGuiIO &io = ImGui::GetIO();
		switch (message)
		{
		case WM_MOUSEMOVE:
		case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
		case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
		case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
		case WM_MOUSEWHEEL:  case WM_MOUSEHWHEEL:
			result = io.WantCaptureMouse; break;
		case WM_KEYDOWN: case WM_KEYUP: case WM_SYSKEYDOWN: case WM_SYSKEYUP: case WM_CHAR:
			result = io.WantCaptureKeyboard; break;
		default: break;
		}
		s_wpResult = result;
	}
}

void Khaos::Init()
{
	if (!s_lockReady)
	{
		InitializeCriticalSection(&s_lock);
		s_lockReady = true;
	}
	_MESSAGE("KHA-OS: pagina de definicoes preparada (edicao KHA-OS)");
}

void Khaos::Shutdown()
{
	s_captureKey = 0;
	if (!s_context) return;
	__try
	{
		ImGui::SetCurrentContext(s_context);
		ShutdownBackends();
		ImGui::DestroyContext(s_context);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {}
	s_context = 0;
	s_themeGeneration = 0xFFFFFFFF;
}

// ---------------------------------------------------------------------- exportacoes
KHAOS_ABI bool KHAOS_Query(KHAOS_PluginInfo *info)
{
	if (!info || info->structSize < sizeof(KHAOS_PluginInfo) || info->apiVersion < KHAOS_API_VERSION_MIN) return false;
	info->apiVersion = KHAOS_API_VERSION;
	info->structSize = sizeof(KHAOS_PluginInfo);
	info->flags = 0;
	info->pluginId = "better.looting.le";
	info->displayName = "Better Looting";
	info->category = "Interface";
	info->dllName = "BetterLooting.dll";
	info->originalHotkey = "Opened through the KHA-OS hub";
	info->description = "Loot containers and corpses without opening them: loot window, highlight, auto-loot and controls.";
	return true;
}

KHAOS_ABI void KHAOS_SetHosted(bool hosted)
{
	InterlockedExchange(&s_hosted, hosted ? 1 : 0);
	if (!hosted)
	{
		InterlockedExchange(&s_open, 0);
		if (s_lockReady) EnterCriticalSection(&s_lock);
		Khaos::Shutdown();
		if (s_lockReady) LeaveCriticalSection(&s_lock);
	}
}

KHAOS_ABI void KHAOS_ToggleMenu()
{
	if (!s_hosted) return;
	InterlockedExchange(&s_open, s_open ? 0 : 1);
	if (!s_open) s_captureKey = 0;
}

KHAOS_ABI bool KHAOS_IsMenuOpen() { return s_open != 0; }

KHAOS_ABI void KHAOS_RenderFrame(void *hwnd, void *device, int width, int height)
{
	if (!s_hosted || !s_open || !s_lockReady) return;
	EnterCriticalSection(&s_lock);
	RenderFrame(hwnd, device, width, height);
	LeaveCriticalSection(&s_lock);
}

KHAOS_ABI bool KHAOS_ProcessWndProc(void *hwnd, unsigned int message, std::uintptr_t wParam, std::intptr_t lParam)
{
	if (!s_hosted || !s_open || !s_lockReady || !s_context || s_failed) return false;
	EnterCriticalSection(&s_lock);		// recursivo: o SetCapture volta a entrar na mesma thread
	s_wpHwnd = hwnd; s_wpMessage = message; s_wpW = wParam; s_wpL = lParam;
	bool result = false;
	if (RunGuarded(WndProcBody, "o procedimento da janela do KHA-OS")) result = s_wpResult;
	LeaveCriticalSection(&s_lock);
	return result;
}
