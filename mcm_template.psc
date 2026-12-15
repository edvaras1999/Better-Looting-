Scriptname BetterLootingMCM extends SKI_ConfigBase
{ Menu MCM do Better Looting (SkyUI). Gerado por tools/gen_mcm.py - nao editar a mao.
  Ingles por omissao, portugues opcional (sem acentos, por causa das fontes do jogo): nunca as duas linguas ao mesmo tempo.
  Todas as opcoes gravam nos ficheiros .ini atraves da DLL; nada fica guardado no save. }

int lang = 0
int alGroup = 0

string[] pgEN
string[] pgPT

; ---------------- interruptores e sliders ----------------
string[] tKey
string[] tEN
string[] tPT
int[] tOpt

string[] sKey
string[] sEN
string[] sPT
float[] sMin
float[] sMax
float[] sStep
string[] sFmt
int[] sOpt

; ---------------- teclado/rato e comando ----------------
string[] aKey
string[] aMod
string[] aEN
string[] aPT
int[] aOptKey
int[] aOptMod
string[] pKey
string[] pMod
int[] pOptKey
int[] pOptMod
int[] padMask
string[] padName

; ---------------- categorias (cores) e regras do apanhar automatico ----------------
string[] cName
string[] cEN
string[] cPT
int[] cExtra
int[] oCat
int[] oPick
int[] oGlow
int[] oMinVal
int[] oMinVpw
int[] oMinX

; ---------------- menus ----------------
int oLang
int oView
int oVisual
int oMode
int oAnchorX
int oAnchorY
int oSortBy
int oCorpseGlow
int oGroup

int Function GetVersion()
	return 3
EndFunction

Event OnConfigInit()
	ModName = "Better Looting"
	BuildTables()
	BuildPages()
EndEvent

Event OnVersionUpdate(int a_version)
	BuildTables()
	BuildPages()
EndEvent

; o SkyUI le a lista de paginas quando o menu abre: e aqui que os nomes seguem o idioma
Event OnConfigOpen()
	BuildPages()
EndEvent

string Function L(string en, string pt)
	if lang == 1
		return pt
	endif
	return en
EndFunction

Function BuildPages()
	lang = BetterLootingNative.GetInt("iLanguage", 0)
	pgEN = new string[5]
	pgPT = new string[5]
	pgEN[0] = "General"
	pgPT[0] = "Geral"
	pgEN[1] = "Controls"
	pgPT[1] = "Controlos"
	pgEN[2] = "Highlight"
	pgPT[2] = "Realce"
	pgEN[3] = "Auto-loot"
	pgPT[3] = "Apanhar auto"
	pgEN[4] = "Corpses"
	pgPT[4] = "Cadaveres"
	Pages = new string[5]
	int i = 0
	while i < 5
		Pages[i] = L(pgEN[i], pgPT[i])
		i += 1
	endwhile
EndFunction

; a pagina aberta pode ter o nome na outra lingua (depois de mudar o idioma)
int Function PageIndex(string a_page)
	int i = 0
	while i < 5
		if a_page == pgEN[i] || a_page == pgPT[i]
			return i
		endif
		i += 1
	endwhile
	return -1
EndFunction

Function BuildTables()
	lang = BetterLootingNative.GetInt("iLanguage", 0)
@@INIT_TABLES@@

	; ids de opcoes por preencher: -1 (o id 0 e valido, por isso nao serve de "vazio")
	int n = 0
	while n < tOpt.Length
		tOpt[n] = -1
		n += 1
	endwhile
	n = 0
	while n < sOpt.Length
		sOpt[n] = -1
		n += 1
	endwhile
	n = 0
	while n < aOptKey.Length
		aOptKey[n] = -1
		aOptMod[n] = -1
		pOptKey[n] = -1
		pOptMod[n] = -1
		n += 1
	endwhile
	n = 0
	while n < oCat.Length
		oCat[n] = -1
		oPick[n] = -1
		oGlow[n] = -1
		oMinVal[n] = -1
		oMinVpw[n] = -1
		oMinX[n] = -1
		n += 1
	endwhile
	oLang = -1
	oView = -1
	oVisual = -1
	oMode = -1
	oAnchorX = -1
	oAnchorY = -1
	oSortBy = -1
	oCorpseGlow = -1
	oGroup = -1
EndFunction

; ---------------- nomes ----------------
string Function VisualName(int v)
	if v == 1
		return "Original (QuickLootIE)"
	endif
	return "Redesigned"
EndFunction

string Function LootModeName(int v)
	if v == 1
		return L("Passive (select the menu to use it)", "Passivo (selecionar o menu para o usar)")
	endif
	return L("Standard", "Padrao")
EndFunction

string Function LangName(int v)
	if v == 1
		return "Portugues"
	endif
	return "English"
EndFunction

string Function ViewName(int v)
	if v == 1
		return L("Keyboard and mouse", "Teclado e rato")
	elseif v == 2
		return L("Gamepad", "Comando")
	endif
	return L("Automatic (last device used)", "Automatico (ultimo dispositivo usado)")
EndFunction

string Function ModName2(int v)
	if v == 1
		return "Shift"
	elseif v == 2
		return "Ctrl"
	elseif v == 3
		return "Alt"
	endif
	return L("None", "Nenhum")
EndFunction

string Function GlowName(int v)
	if v == 1
		return L("Classic (original look)", "Classico (o original)")
	elseif v == 2
		return L("Gold", "Dourado")
	elseif v == 3
		return L("White", "Branco")
	elseif v == 4
		return L("Green", "Verde")
	elseif v == 5
		return L("Cyan", "Ciano")
	elseif v == 6
		return L("Red", "Vermelho")
	endif
	return L("Off", "Desligado")
EndFunction

string Function SortByName(int v)
	if v == 1
		return L("Value", "Valor")
	elseif v == 2
		return L("Weight", "Peso")
	elseif v == 3
		return L("Value per weight", "Valor por peso")
	endif
	return L("Name", "Nome")
EndFunction

string Function AnchorXName(int v)
	if v == 1
		return L("Center", "Centro")
	elseif v == 2
		return L("Right", "Direita")
	endif
	return L("Left", "Esquerda")
EndFunction

string Function AnchorYName(int v)
	if v == 1
		return L("Center", "Centro")
	elseif v == 2
		return L("Bottom", "Base")
	endif
	return L("Top", "Topo")
EndFunction

string Function GroupName(int g)
	if g == 1
		return L("Armor and jewelry", "Armaduras e joias")
	elseif g == 2
		return L("Consumables", "Consumiveis")
	elseif g == 3
		return L("Books and keys", "Livros e chaves")
	elseif g == 4
		return L("Valuables", "Valiosos")
	elseif g == 5
		return L("Other", "Outros")
	endif
	return L("Weapons and ammo", "Armas e municao")
EndFunction

int Function GroupFirst(int g)
	if g == 1
		return 5
	elseif g == 2
		return 10
	elseif g == 3
		return 15
	elseif g == 4
		return 19
	elseif g == 5
		return 26
	endif
	return 0
EndFunction

int Function GroupLast(int g)
	if g == 1
		return 9
	elseif g == 2
		return 14
	elseif g == 3
		return 18
	elseif g == 4
		return 25
	elseif g == 5
		return 29
	endif
	return 4
EndFunction

string Function CatSection(int c)
	if c < @@NTYPES@@
		return "Type." + cName[c]
	endif
	return "Category." + cName[c]
EndFunction

int Function ColorDefault(int c)
	if c < @@NTYPES@@
		return 2
	endif
	return 1
EndFunction

string Function ExtraKey(int i)
	if cExtra[i] == 1
		return "MinArmor"
	endif
	return "MinDamage"
EndFunction

string Function ExtraLabel(int i)
	if cExtra[i] == 1
		return L("Minimum armor rating", "Armadura minima")
	endif
	return L("Minimum damage", "Dano minimo")
EndFunction

int Function PadIndex(int mask)
	int i = 0
	while i < padMask.Length
		if padMask[i] == mask
			return i
		endif
		i += 1
	endwhile
	return 0
EndFunction

string Function PadModName(int mask)
	if mask == 256
		return "LB"
	elseif mask == 512
		return "RB"
	elseif mask == 9
		return "LT"
	elseif mask == 10
		return "RT"
	endif
	return L("None", "Nenhum")
EndFunction

int Function PadModMask(int index)
	if index == 1
		return 256
	elseif index == 2
		return 512
	elseif index == 3
		return 9
	elseif index == 4
		return 10
	endif
	return 0
EndFunction

int Function PadModIndex(int mask)
	if mask == 256
		return 1
	elseif mask == 512
		return 2
	elseif mask == 9
		return 3
	elseif mask == 10
		return 4
	endif
	return 0
EndFunction

; ---------------- linhas ----------------
Function AddToggleRange(int first, int last)
	int i = first
	while i <= last
		tOpt[i] = AddToggleOption(L(tEN[i], tPT[i]), BetterLootingNative.GetInt(tKey[i], 0) != 0)
		i += 1
	endwhile
EndFunction

Function AddSliderRange(int first, int last)
	int i = first
	while i <= last
		sOpt[i] = AddSliderOption(L(sEN[i], sPT[i]), BetterLootingNative.GetInt(sKey[i], 0) as float, sFmt[i])
		i += 1
	endwhile
EndFunction

Function AddKeyRow(int i)
	aOptKey[i] = AddKeyMapOption(L(aEN[i], aPT[i]), BetterLootingNative.GetInt(aKey[i], 0))
	if aMod[i] != ""
		aOptMod[i] = AddMenuOption(L(aEN[i], aPT[i]) + " - " + L("modifier", "modificador"), ModName2(BetterLootingNative.GetInt(aMod[i], 0)))
	else
		AddEmptyOption()
	endif
EndFunction

Function AddPadRow(int i)
	pOptKey[i] = AddMenuOption(L(aEN[i], aPT[i]), padName[PadIndex(BetterLootingNative.GetInt(pKey[i], 0))])
	if pMod[i] != ""
		pOptMod[i] = AddMenuOption(L(aEN[i], aPT[i]) + " - " + L("modifier", "modificador"), PadModName(BetterLootingNative.GetInt(pMod[i], 0)))
	else
		AddEmptyOption()
	endif
EndFunction

; ---------------- paginas ----------------
Event OnPageReset(string a_page)
	BuildTables()
	SetCursorFillMode(TOP_TO_BOTTOM)

	int pg = PageIndex(a_page)
	if pg == 0
		DrawGeneral()
	elseif pg == 1
		DrawControls()
	elseif pg == 2
		DrawHighlight()
	elseif pg == 3
		DrawAutoLoot()
	elseif pg == 4
		DrawCorpses()
	endif
EndEvent

Function DrawGeneral()
	AddHeaderOption(L("Language and look", "Idioma e visual"))
	oLang = AddMenuOption(L("Language", "Idioma"), LangName(lang))
	oView = AddMenuOption(L("Controls shown in the menu", "Controlos mostrados no menu"), ViewName(BetterLootingNative.GetInt("iControlsView", 0)))
	oVisual = AddMenuOption(L("Loot window look", "Visual da janela de loot"), VisualName(BetterLootingNative.GetInt("iVisual", 0)))
	AddHeaderOption(L("Loot window mode", "Modo da janela de loot"))
	oMode = AddMenuOption(L("Mode", "Modo"), LootModeName(BetterLootingNative.GetInt("iLootMode", 0)))
	AddToggleRange(@@T_bKeepOpenNear@@, @@T_bKeepOpenNear@@)
	AddSliderRange(@@S_iKeepOpenDistance@@, @@S_iKeepOpenDistance@@)
	AddToggleRange(@@T_bEngageByScroll@@, @@T_bEngageByScroll@@)
	AddHeaderOption(L("Behavior", "Comportamento"))
	AddToggleRange(0, @@T_LAST_BEHAVIOR@@)
	AddHeaderOption(L("Sorting", "Ordenacao"))
	AddToggleRange(@@T_bSortByCategory@@, @@T_bSortByCategory@@)
	oSortBy = AddMenuOption(L("Sort by", "Ordenar por"), SortByName(BetterLootingNative.GetInt("iSortBy", 0)))
	AddToggleRange(@@T_bSortByCategory@@ + 1, @@T_bSortWeightlessFirst@@)
	AddHeaderOption(L("Window size and lines", "Tamanho e linhas da janela"))
	AddSliderRange(@@S_iScale@@, @@S_iItemLimit@@)
	AddHeaderOption(L("Window position", "Posicao da janela"))
	oAnchorX = AddMenuOption(L("Horizontal anchor", "Ancora horizontal"), AnchorXName(BetterLootingNative.GetInt("iAnchorX", 0)))
	oAnchorY = AddMenuOption(L("Vertical anchor", "Ancora vertical"), AnchorYName(BetterLootingNative.GetInt("iAnchorY", 0)))
	AddSliderRange(@@S_iOffsetX@@, @@S_iOffsetY@@)
	AddHeaderOption(L("Window opacity", "Opacidade da janela"))
	AddSliderRange(@@S_iAlphaNormal@@, @@S_iAlphaEmpty@@)
	AddHeaderOption(L("Columns and icons", "Colunas e icones"))
	AddToggleRange(@@T_bShowValue@@, @@T_bShowItemIcons@@)
EndFunction

Function DrawControls()
	int view = BetterLootingNative.GetInt("iControlsView", 0)
	if view == 0
		view = 1
		if BetterLootingNative.UsingGamepad() == 1
			view = 2
		endif
	endif

	SetCursorFillMode(LEFT_TO_RIGHT)
	if view == 2
		AddHeaderOption(L("Gamepad: loot window", "Comando: janela de loot"))
		AddHeaderOption(L("Modifiers", "Modificadores"))
		int p = 0
		while p < 7
			AddPadRow(p)
			p += 1
		endwhile
		AddHeaderOption(L("Passive mode", "Modo passivo"))
		AddHeaderOption("")
		AddPadRow(10)
		AddHeaderOption(L("Area scan", "Varrimento"))
		AddHeaderOption("")
		AddPadRow(7)
		AddHeaderOption(L("Auto-loot activation", "Ativacao do apanhar automatico"))
		AddHeaderOption("")
		AddPadRow(8)
		AddPadRow(9)
	else
		AddHeaderOption(L("Keyboard and mouse: loot window", "Teclado e rato: janela de loot"))
		AddHeaderOption(L("Modifiers", "Modificadores"))
		int k = 0
		while k < 7
			AddKeyRow(k)
			k += 1
		endwhile
		AddHeaderOption(L("Passive mode", "Modo passivo"))
		AddHeaderOption("")
		AddKeyRow(10)
		AddHeaderOption(L("Area scan", "Varrimento"))
		AddHeaderOption("")
		AddKeyRow(7)
		AddHeaderOption(L("Auto-loot activation", "Ativacao do apanhar automatico"))
		AddHeaderOption("")
		AddKeyRow(8)
		AddKeyRow(9)
	endif
	AddHeaderOption(L("Timing", "Tempos"))
	AddHeaderOption("")
	AddSliderRange(@@S_iSearchHoldMs@@, @@S_iSearchHoldMs@@)
	AddSliderRange(@@S_iHLScanHoldMs@@, @@S_iHLScanHoldMs@@)
	AddSliderRange(@@S_iALHoldMs@@, @@S_iALHoldMs@@)
	AddEmptyOption()
EndFunction

Function DrawHighlight()
	AddHeaderOption(L("Highlight module", "Modulo de realce"))
	AddToggleRange(@@T_bHLModule@@, @@T_bHLModule@@)
	AddHeaderOption(L("Crosshair highlight", "Realce na mira"))
	AddToggleRange(@@T_bHLEnabled@@, @@T_bHLIgnoreUnnamed@@)
	AddSliderRange(@@S_iHLCrosshairMs@@, @@S_iHLCrosshairMs@@)
	AddSliderRange(@@S_iHLFillPercent@@, @@S_iHLFillPercent@@)
	AddHeaderOption(L("Area scan", "Varrimento por raio"))
	AddToggleRange(@@T_bHLScanEnabled@@, @@T_bHLScanEnabled@@)
	AddSliderRange(@@S_iHLScanRadius@@, @@S_iHLScanMax@@)
	AddHeaderOption(L("Glow color by category (crosshair, area scan and auto-loot)", "Cor do brilho por categoria (mira, varrimento e apanhar automatico)"))
	int c = 0
	while c < @@NCAT@@
		oCat[c] = AddMenuOption(L(cEN[c], cPT[c]), GlowName(BetterLootingNative.GetRule(CatSection(c), "GlowColor", 0)))
		c += 1
	endwhile
EndFunction

Function DrawAutoLoot()
	SetCursorFillMode(LEFT_TO_RIGHT)
	AddHeaderOption(L("Auto-loot", "Apanhar automatico"))
	AddHeaderOption("")
	AddToggleRange(@@T_bAutoLoot@@, @@T_bALAlways@@)
	AddSliderRange(@@S_iALPickupRadius@@, @@S_iALPickupRadius@@)
	AddSliderRange(@@S_iALMaxPerTick@@, @@S_iALMaxPerTick@@)
	AddSliderRange(@@S_iALTimedMinutes@@, @@S_iALTimedMinutes@@)
	AddEmptyOption()
	AddTextOption(L("When you pick something up, it picks up the rest of its category nearby.", "Quando apanhas algo, apanha o resto da categoria que esta perto."), "")
	AddTextOption(L("Keys: Controls page. Glow colors: Highlight page.", "Teclas: pagina Controlos. Cores: pagina Realce."), "")
	AddHeaderOption(L("Rules by group", "Regras por grupo"))
	AddHeaderOption("")
	oGroup = AddMenuOption(L("Group", "Grupo"), GroupName(alGroup))
	AddEmptyOption()

	int i = GroupFirst(alGroup)
	int last = GroupLast(alGroup)
	while i <= last
		AddHeaderOption(L(cEN[i], cPT[i]))
		AddHeaderOption("")
		oPick[i] = AddToggleOption(L("Pick up", "Apanhar"), BetterLootingNative.GetRule(CatSection(i), "Pick", 0) != 0)
		AddEmptyOption()
		if i < 28
			oMinVal[i] = AddSliderOption(L("Minimum value", "Valor minimo"), BetterLootingNative.GetRule(CatSection(i), "MinValue", 0) as float, "{0}")
			oMinVpw[i] = AddSliderOption(L("Minimum value per weight", "Valor por peso minimo"), BetterLootingNative.GetRule(CatSection(i), "MinValuePerWeight", 0) as float, "{0}")
			if cExtra[i] != 0
				oMinX[i] = AddSliderOption(ExtraLabel(i), BetterLootingNative.GetRule(CatSection(i), ExtraKey(i), 0) as float, "{0}")
				AddEmptyOption()
			endif
		endif
		i += 1
	endwhile
EndFunction

Function DrawCorpses()
	AddHeaderOption(L("Lootable corpses", "Cadaveres com loot"))
	AddToggleRange(@@T_bHLCorpses@@, @@T_bHLCorpses@@)
	oCorpseGlow = AddMenuOption(L("Corpse glow", "Brilho dos cadaveres"), GlowName(BetterLootingNative.GetInt("iHLCorpseGlow", 4)))
	AddSliderRange(@@S_iHLCorpseMaxDist@@, @@S_iHLCorpseMaxDist@@)
	AddToggleRange(@@T_bHLCorpseHideSearched@@, @@T_bHLCorpseAlways@@)
	AddHeaderOption(L("Corpse loot filters", "Filtros do loot dos cadaveres"))
	AddToggleRange(@@T_bHLCorpseFilter@@, @@T_bHLCFConsumables@@)
	AddSliderRange(@@S_iHLCMinValue@@, @@S_iHLCMinValue@@)
EndFunction

; ---------------- procura de opcoes ----------------
int Function FindIn(int[] arr, int a_option)
	int i = 0
	while i < arr.Length
		if arr[i] == a_option
			return i
		endif
		i += 1
	endwhile
	return -1
EndFunction

Function SetKey(string a_key, int a_option, int a_code)
	int code = a_code
	if code < 1
		code = BetterLootingNative.GetDefault(a_key, 0)
	endif
	BetterLootingNative.SetInt(a_key, code)
	SetKeyMapOptionValue(a_option, code)
EndFunction

Function ToggleRule(int i, string key, int a_option)
	int v = 1
	if BetterLootingNative.GetRule(CatSection(i), key, 0) != 0
		v = 0
	endif
	BetterLootingNative.SetRule(CatSection(i), key, v)
	SetToggleOptionValue(a_option, v != 0)
EndFunction

; ---------------- eventos ----------------
Event OnOptionSelect(int a_option)
	int i = FindIn(tOpt, a_option)
	if i >= 0
		int v = 1
		if BetterLootingNative.GetInt(tKey[i], 0) != 0
			v = 0
		endif
		BetterLootingNative.SetInt(tKey[i], v)
		SetToggleOptionValue(a_option, v != 0)
		return
	endif
	i = FindIn(oPick, a_option)
	if i >= 0
		ToggleRule(i, "Pick", a_option)
		return
	endif
	i = FindIn(oGlow, a_option)
	if i >= 0
		ToggleRule(i, "Glow", a_option)
	endif
EndEvent

Event OnOptionDefault(int a_option)
	int i = FindIn(tOpt, a_option)
	if i >= 0
		int d = BetterLootingNative.GetDefault(tKey[i], 0)
		BetterLootingNative.SetInt(tKey[i], d)
		SetToggleOptionValue(a_option, d != 0)
		return
	endif
	i = FindIn(sOpt, a_option)
	if i >= 0
		int ds = BetterLootingNative.GetDefault(sKey[i], 0)
		BetterLootingNative.SetInt(sKey[i], ds)
		SetSliderOptionValue(a_option, ds as float, sFmt[i])
		return
	endif
	i = FindIn(aOptKey, a_option)
	if i >= 0
		SetKey(aKey[i], a_option, 0)
		return
	endif
	i = FindIn(aOptMod, a_option)
	if i >= 0
		int dm = BetterLootingNative.GetDefault(aMod[i], 0)
		BetterLootingNative.SetInt(aMod[i], dm)
		SetMenuOptionValue(a_option, ModName2(dm))
		return
	endif
	i = FindIn(pOptKey, a_option)
	if i >= 0
		int dpk = BetterLootingNative.GetDefault(pKey[i], 0)
		BetterLootingNative.SetInt(pKey[i], dpk)
		SetMenuOptionValue(a_option, padName[PadIndex(dpk)])
		return
	endif
	i = FindIn(pOptMod, a_option)
	if i >= 0
		int dpm = BetterLootingNative.GetDefault(pMod[i], 0)
		BetterLootingNative.SetInt(pMod[i], dpm)
		SetMenuOptionValue(a_option, PadModName(dpm))
		return
	endif
	i = FindIn(oCat, a_option)
	if i >= 0
		BetterLootingNative.SetRule(CatSection(i), "GlowColor", ColorDefault(i))
		SetMenuOptionValue(a_option, GlowName(ColorDefault(i)))
		return
	endif
	i = FindIn(oPick, a_option)
	if i >= 0
		BetterLootingNative.SetRule(CatSection(i), "Pick", 0)
		SetToggleOptionValue(a_option, false)
		return
	endif
	i = FindIn(oGlow, a_option)
	if i >= 0
		BetterLootingNative.SetRule(CatSection(i), "Glow", 0)
		SetToggleOptionValue(a_option, false)
		return
	endif
	i = FindIn(oMinVal, a_option)
	if i >= 0
		BetterLootingNative.SetRule(CatSection(i), "MinValue", 0)
		SetSliderOptionValue(a_option, 0.0, "{0}")
		return
	endif
	i = FindIn(oMinVpw, a_option)
	if i >= 0
		BetterLootingNative.SetRule(CatSection(i), "MinValuePerWeight", 0)
		SetSliderOptionValue(a_option, 0.0, "{0}")
		return
	endif
	i = FindIn(oMinX, a_option)
	if i >= 0
		BetterLootingNative.SetRule(CatSection(i), ExtraKey(i), 0)
		SetSliderOptionValue(a_option, 0.0, "{0}")
		return
	endif
	if a_option == oAnchorX
		BetterLootingNative.SetInt("iAnchorX", 0)
		SetMenuOptionValue(a_option, AnchorXName(0))
	elseif a_option == oAnchorY
		BetterLootingNative.SetInt("iAnchorY", 0)
		SetMenuOptionValue(a_option, AnchorYName(0))
	elseif a_option == oSortBy
		BetterLootingNative.SetInt("iSortBy", 0)
		SetMenuOptionValue(a_option, SortByName(0))
	elseif a_option == oCorpseGlow
		BetterLootingNative.SetInt("iHLCorpseGlow", 4)
		SetMenuOptionValue(a_option, GlowName(4))
	elseif a_option == oVisual
		BetterLootingNative.SetInt("iVisual", 0)
		BetterLootingNative.ApplyVisual()
		SetMenuOptionValue(a_option, VisualName(0))
	elseif a_option == oMode
		BetterLootingNative.SetInt("iLootMode", 0)
		SetMenuOptionValue(a_option, LootModeName(0))
	elseif a_option == oView
		BetterLootingNative.SetInt("iControlsView", 0)
		ForcePageReset()
	elseif a_option == oGroup
		alGroup = 0
		ForcePageReset()
	elseif a_option == oLang
		BetterLootingNative.SetInt("iLanguage", 0)
		lang = 0
		BuildPages()
		ForcePageReset()
	endif
EndEvent

Event OnOptionSliderOpen(int a_option)
	int i = FindIn(sOpt, a_option)
	if i >= 0
		SetSliderDialogStartValue(BetterLootingNative.GetInt(sKey[i], 0) as float)
		SetSliderDialogDefaultValue(BetterLootingNative.GetDefault(sKey[i], 0) as float)
		SetSliderDialogRange(sMin[i], sMax[i])
		SetSliderDialogInterval(sStep[i])
		return
	endif
	i = FindIn(oMinVal, a_option)
	if i >= 0
		SetSliderDialogStartValue(BetterLootingNative.GetRule(CatSection(i), "MinValue", 0) as float)
		SetSliderDialogDefaultValue(0.0)
		SetSliderDialogRange(0.0, 5000.0)
		SetSliderDialogInterval(10.0)
		return
	endif
	i = FindIn(oMinVpw, a_option)
	if i >= 0
		SetSliderDialogStartValue(BetterLootingNative.GetRule(CatSection(i), "MinValuePerWeight", 0) as float)
		SetSliderDialogDefaultValue(0.0)
		SetSliderDialogRange(0.0, 500.0)
		SetSliderDialogInterval(5.0)
		return
	endif
	i = FindIn(oMinX, a_option)
	if i >= 0
		SetSliderDialogStartValue(BetterLootingNative.GetRule(CatSection(i), ExtraKey(i), 0) as float)
		SetSliderDialogDefaultValue(0.0)
		if cExtra[i] == 1
			SetSliderDialogRange(0.0, 200.0)
		else
			SetSliderDialogRange(0.0, 300.0)
		endif
		SetSliderDialogInterval(5.0)
	endif
EndEvent

Event OnOptionSliderAccept(int a_option, float a_value)
	int i = FindIn(sOpt, a_option)
	if i >= 0
		BetterLootingNative.SetInt(sKey[i], a_value as int)
		SetSliderOptionValue(a_option, a_value, sFmt[i])
		return
	endif
	i = FindIn(oMinVal, a_option)
	if i >= 0
		BetterLootingNative.SetRule(CatSection(i), "MinValue", a_value as int)
		SetSliderOptionValue(a_option, a_value, "{0}")
		return
	endif
	i = FindIn(oMinVpw, a_option)
	if i >= 0
		BetterLootingNative.SetRule(CatSection(i), "MinValuePerWeight", a_value as int)
		SetSliderOptionValue(a_option, a_value, "{0}")
		return
	endif
	i = FindIn(oMinX, a_option)
	if i >= 0
		BetterLootingNative.SetRule(CatSection(i), ExtraKey(i), a_value as int)
		SetSliderOptionValue(a_option, a_value, "{0}")
	endif
EndEvent

Event OnOptionMenuOpen(int a_option)
	string[] opts
	int cur = 0
	int dflt = 0
	int j = 0
	int k = FindIn(aOptMod, a_option)
	int pk = FindIn(pOptKey, a_option)
	int pm = FindIn(pOptMod, a_option)
	int c = FindIn(oCat, a_option)
	if k >= 0
		opts = new string[4]
		opts[0] = ModName2(0)
		opts[1] = ModName2(1)
		opts[2] = ModName2(2)
		opts[3] = ModName2(3)
		cur = BetterLootingNative.GetInt(aMod[k], 0)
		dflt = BetterLootingNative.GetDefault(aMod[k], 0)
	elseif pk >= 0
		opts = new string[17]
		while j < 17
			opts[j] = padName[j]
			j += 1
		endwhile
		cur = PadIndex(BetterLootingNative.GetInt(pKey[pk], 0))
		dflt = PadIndex(BetterLootingNative.GetDefault(pKey[pk], 0))
	elseif pm >= 0
		opts = new string[5]
		opts[0] = PadModName(0)
		opts[1] = PadModName(256)
		opts[2] = PadModName(512)
		opts[3] = PadModName(9)
		opts[4] = PadModName(10)
		cur = PadModIndex(BetterLootingNative.GetInt(pMod[pm], 0))
		dflt = PadModIndex(BetterLootingNative.GetDefault(pMod[pm], 0))
	elseif c >= 0 || a_option == oCorpseGlow
		opts = new string[7]
		while j < 7
			opts[j] = GlowName(j)
			j += 1
		endwhile
		if c >= 0
			cur = BetterLootingNative.GetRule(CatSection(c), "GlowColor", 0)
			dflt = ColorDefault(c)
		else
			cur = BetterLootingNative.GetInt("iHLCorpseGlow", 4)
			dflt = 4
		endif
	elseif a_option == oLang
		opts = new string[2]
		opts[0] = "English"
		opts[1] = "Portugues"
		cur = lang
	elseif a_option == oView
		opts = new string[3]
		opts[0] = ViewName(0)
		opts[1] = ViewName(1)
		opts[2] = ViewName(2)
		cur = BetterLootingNative.GetInt("iControlsView", 0)
	elseif a_option == oVisual
		opts = new string[2]
		opts[0] = VisualName(0)
		opts[1] = VisualName(1)
		cur = BetterLootingNative.GetInt("iVisual", 0)
	elseif a_option == oMode
		opts = new string[2]
		opts[0] = LootModeName(0)
		opts[1] = LootModeName(1)
		cur = BetterLootingNative.GetInt("iLootMode", 0)
	elseif a_option == oAnchorX
		opts = new string[3]
		opts[0] = AnchorXName(0)
		opts[1] = AnchorXName(1)
		opts[2] = AnchorXName(2)
		cur = BetterLootingNative.GetInt("iAnchorX", 0)
	elseif a_option == oAnchorY
		opts = new string[3]
		opts[0] = AnchorYName(0)
		opts[1] = AnchorYName(1)
		opts[2] = AnchorYName(2)
		cur = BetterLootingNative.GetInt("iAnchorY", 0)
	elseif a_option == oSortBy
		opts = new string[4]
		opts[0] = SortByName(0)
		opts[1] = SortByName(1)
		opts[2] = SortByName(2)
		opts[3] = SortByName(3)
		cur = BetterLootingNative.GetInt("iSortBy", 0)
	elseif a_option == oGroup
		opts = new string[6]
		while j < 6
			opts[j] = GroupName(j)
			j += 1
		endwhile
		cur = alGroup
	else
		return
	endif
	SetMenuDialogOptions(opts)
	SetMenuDialogStartIndex(cur)
	SetMenuDialogDefaultIndex(dflt)
EndEvent

Event OnOptionMenuAccept(int a_option, int a_index)
	if a_index < 0
		return
	endif
	int k = FindIn(aOptMod, a_option)
	int pk = FindIn(pOptKey, a_option)
	int pm = FindIn(pOptMod, a_option)
	int c = FindIn(oCat, a_option)
	if k >= 0
		BetterLootingNative.SetInt(aMod[k], a_index)
		SetMenuOptionValue(a_option, ModName2(a_index))
	elseif pk >= 0
		BetterLootingNative.SetInt(pKey[pk], padMask[a_index])
		SetMenuOptionValue(a_option, padName[a_index])
	elseif pm >= 0
		BetterLootingNative.SetInt(pMod[pm], PadModMask(a_index))
		SetMenuOptionValue(a_option, PadModName(PadModMask(a_index)))
	elseif c >= 0
		BetterLootingNative.SetRule(CatSection(c), "GlowColor", a_index)
		SetMenuOptionValue(a_option, GlowName(a_index))
	elseif a_option == oCorpseGlow
		BetterLootingNative.SetInt("iHLCorpseGlow", a_index)
		SetMenuOptionValue(a_option, GlowName(a_index))
	elseif a_option == oLang
		BetterLootingNative.SetInt("iLanguage", a_index)
		lang = a_index
		BuildPages()
		ForcePageReset()
	elseif a_option == oView
		BetterLootingNative.SetInt("iControlsView", a_index)
		ForcePageReset()
	elseif a_option == oVisual
		BetterLootingNative.SetInt("iVisual", a_index)
		BetterLootingNative.ApplyVisual()
		SetMenuOptionValue(a_option, VisualName(a_index))
	elseif a_option == oMode
		BetterLootingNative.SetInt("iLootMode", a_index)
		SetMenuOptionValue(a_option, LootModeName(a_index))
	elseif a_option == oAnchorX
		BetterLootingNative.SetInt("iAnchorX", a_index)
		SetMenuOptionValue(a_option, AnchorXName(a_index))
	elseif a_option == oAnchorY
		BetterLootingNative.SetInt("iAnchorY", a_index)
		SetMenuOptionValue(a_option, AnchorYName(a_index))
	elseif a_option == oSortBy
		BetterLootingNative.SetInt("iSortBy", a_index)
		SetMenuOptionValue(a_option, SortByName(a_index))
	elseif a_option == oGroup
		alGroup = a_index
		ForcePageReset()
	endif
EndEvent

Event OnOptionKeyMapChange(int a_option, int a_keyCode, string a_conflictControl, string a_conflictName)
	int i = FindIn(aOptKey, a_option)
	if i >= 0
		SetKey(aKey[i], a_option, a_keyCode)
	endif
EndEvent

Event OnOptionHighlight(int a_option)
	int i = FindIn(aOptKey, a_option)
	if i >= 0
		if i == 7
			SetInfoText(L("Hold this key to light up nearby objects and lootable corpses. Holding longer keeps refreshing the glow. A short tap still does its normal action.", "Mantenha esta tecla premida para realcar objetos e cadaveres com loot por perto. Manter mais tempo continua a refrescar o brilho. Um toque curto faz a acao normal."))
		elseif i == 8
			SetInfoText(L("One press turns auto-loot on or off. It only matters when Always on is off. 0 or no key = none.", "Um toque liga ou desliga o apanhar automatico. So conta com Sempre ligado desligado. 0 ou sem tecla = nenhuma."))
		elseif i == 9
			SetInfoText(L("With Always on off, auto-loot works only while you hold this key (it can be the same as the area scan key). 0 or no key = none.", "Com Sempre ligado desligado, o apanhar automatico so funciona enquanto manteres esta tecla (pode ser a mesma do varrimento). 0 ou sem tecla = nenhuma."))
		elseif i == 10
			SetInfoText(L("Passive mode: this key with its modifier selects the loot menu. Before that, the keys do what the game does.", "Modo passivo: esta tecla com o modificador seleciona o menu de loot. Antes disso, as teclas fazem o que o jogo faz."))
		else
			SetInfoText(L("Key of this action while the loot window is open. Keyboard keys and mouse buttons work. The game does nothing else with this key while the window is open.", "Tecla desta acao com a janela de loot aberta. Funcionam teclas do teclado e botoes do rato. O jogo nao faz mais nada com esta tecla enquanto a janela esta aberta."))
		endif
		return
	endif
	i = FindIn(aOptMod, a_option)
	if i >= 0
		SetInfoText(L("Modifier that must be held together with the key (None, Shift, Ctrl or Alt).", "Modificador que tem de estar premido junto com a tecla (Nenhum, Shift, Ctrl ou Alt)."))
		return
	endif
	i = FindIn(pOptKey, a_option)
	if i >= 0
		SetInfoText(L("Gamepad button of this action. None turns it off on the gamepad.", "Botao do comando desta acao. Nenhum desativa-a no comando."))
		return
	endif
	i = FindIn(pOptMod, a_option)
	if i >= 0
		SetInfoText(L("Button that must be held together with the gamepad button (None, LB, RB, LT or RT).", "Botao que tem de estar premido junto com o botao do comando (Nenhum, LB, RB, LT ou RT)."))
		return
	endif
	i = FindIn(oCat, a_option)
	if i >= 0
		SetInfoText(L("Glow color of this kind of object, used by the crosshair highlight, the area scan and auto-loot. Off = no glow. Classic = the original look, without color.", "Cor do brilho deste tipo de objeto, usada pelo realce na mira, pelo varrimento e pelo apanhar automatico. Desligado = sem brilho. Classico = o aspeto original, sem cor."))
		return
	endif
	i = FindIn(oPick, a_option)
	if i >= 0
		SetInfoText(L("When you pick one of this type up, the others of it nearby are picked up too. Never touches anything owned by someone, corpses or containers. Books open when picked up.", "Quando apanhas um deste tipo, apanha tambem os outros perto. Nunca toca no que tem dono, em cadaveres nem em contentores. Os livros abrem ao serem apanhados."))
		return
	endif
	i = FindIn(oMinVal, a_option)
	if i < 0
		i = FindIn(oMinVpw, a_option)
	endif
	if i < 0
		i = FindIn(oMinX, a_option)
	endif
	if i >= 0
		SetInfoText(L("0 = off. All the limits of the type must be met. Name filters and forbid lists are in BetterLooting_AutoLoot.ini.", "0 = desligado. Todos os limiares do tipo tem de ser cumpridos. Os filtros de nome e as listas de proibicao estao no BetterLooting_AutoLoot.ini."))
		return
	endif
	if a_option == oLang
		SetInfoText(L("Language of this menu. The page names on the left change when you close and reopen the menu.", "Idioma deste menu. Os nomes das paginas a esquerda mudam quando fechares e voltares a abrir o menu."))
	elseif a_option == oView
		SetInfoText(L("Which controls the Controls page shows: keyboard and mouse, gamepad, or the device you used last.", "Que controlos a pagina Controlos mostra: teclado e rato, comando, ou o dispositivo que usaste por ultimo."))
	elseif a_option == oMode
		SetInfoText(L("Standard: the window answers as soon as it shows. Passive: it only shows; E, C and R keep doing what the game does (skinning, harvesting...) until you select the menu with the key chord (Controls page) or the mouse wheel.", "Padrao: a janela responde logo que aparece. Passivo: so mostra; E, C e R continuam a fazer o que o jogo faz (esfolar, colher...) ate selecionares o menu com a combinacao de teclas (pagina Controlos) ou a roda do rato."))
	elseif a_option == oVisual
		SetInfoText(L("Look of the loot window. The change applies the next time the loot menu opens.", "Visual da janela de loot. A mudanca aplica-se na proxima vez que o menu de loot abrir."))
	elseif a_option == oAnchorX
		SetInfoText(L("Where on the screen the window is anchored, horizontally.", "Ponto do ecra onde a janela fica ancorada, na horizontal."))
	elseif a_option == oAnchorY
		SetInfoText(L("Where on the screen the window is anchored, vertically.", "Ponto do ecra onde a janela fica ancorada, na vertical."))
	elseif a_option == oSortBy
		SetInfoText(L("Order of the items inside each category (or of the whole list if grouping is off). Quest items always come first.", "Ordem dos itens dentro de cada categoria (ou de toda a lista, se o agrupamento estiver desligado). Itens de missao ficam sempre primeiro."))
	elseif a_option == oCorpseGlow
		SetInfoText(L("Glow of lootable corpses. Off = no glow. Classic = the original look.", "Brilho dos cadaveres com loot. Desligado = sem brilho. Classico = o aspeto original."))
	elseif a_option == oGroup
		SetInfoText(L("Choose which group of item types to edit.", "Escolhe o grupo de tipos de itens a editar."))
	elseif a_option == sOpt[@@S_iItemLimit@@]
		SetInfoText(L("Stops the list after this many items. 0 means all items are listed.", "Para a lista neste numero de itens. 0 lista todos os itens."))
	elseif a_option == sOpt[@@S_iHLFillPercent@@]
		SetInfoText(L("How strong the colored glow is, in 5 steps (100, 60, 35, 18 and 8%). The Classic look does not change with this.", "Define quanto forte e o brilho colorido, em 5 niveis (100, 60, 35, 18 e 8%). O aspeto Classico nao muda com isto."))
	endif
EndEvent
