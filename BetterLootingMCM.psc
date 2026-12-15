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
	tKey = new string[30]
	tEN = new string[30]
	tPT = new string[30]
	tOpt = new int[30]
	tKey[0] = "bDisableInCombat"
	tEN[0] = "Disable in combat"
	tPT[0] = "Desativar em combate"
	tKey[1] = "bDisableTheft"
	tEN[1] = "Disable when stealing"
	tPT[1] = "Desativar em roubo"
	tKey[2] = "bDisablePickpocketing"
	tEN[2] = "Disable when pickpocketing"
	tPT[2] = "Desativar em pickpocket"
	tKey[3] = "bDisableIfEmpty"
	tEN[3] = "Disable if the container is empty"
	tPT[3] = "Desativar se o contentor estiver vazio"
	tKey[4] = "bCloseIfEmpty"
	tEN[4] = "Close when it becomes empty"
	tPT[4] = "Fechar quando ficar vazio"
	tKey[5] = "bShowValue"
	tEN[5] = "Show value column"
	tPT[5] = "Mostrar coluna de valor"
	tKey[6] = "bShowWeight"
	tEN[6] = "Show weight column"
	tPT[6] = "Mostrar coluna de peso"
	tKey[7] = "bShowValuePerWeight"
	tEN[7] = "Show value per weight column"
	tPT[7] = "Mostrar coluna de valor por peso"
	tKey[8] = "bShowItemIcons"
	tEN[8] = "Show item icons"
	tPT[8] = "Mostrar icones dos itens"
	tKey[9] = "bSortByCategory"
	tEN[9] = "Group by category (gold, gems, potions, weapons...)"
	tPT[9] = "Agrupar por categoria (ouro, gemas, pocoes, armas...)"
	tKey[10] = "bSortDescending"
	tEN[10] = "Descending order"
	tPT[10] = "Ordem descendente"
	tKey[11] = "bSortWeightlessFirst"
	tEN[11] = "Weightless items first"
	tPT[11] = "Itens sem peso primeiro"
	tKey[12] = "bHLEnabled"
	tEN[12] = "Highlight the object under the crosshair"
	tPT[12] = "Realcar o objeto na mira"
	tKey[13] = "bHLRedStealable"
	tEN[13] = "Red glow for what would be stealing"
	tPT[13] = "Brilho vermelho para o que seria roubo"
	tKey[14] = "bHLIgnoreUnnamed"
	tEN[14] = "Ignore objects without a name"
	tPT[14] = "Ignorar objetos sem nome"
	tKey[15] = "bHLScanEnabled"
	tEN[15] = "Area scan (hold the key)"
	tPT[15] = "Varrimento por raio (manter a tecla)"
	tKey[16] = "bAutoLoot"
	tEN[16] = "Auto-loot (picks up and lights what your rules allow)"
	tPT[16] = "Apanhar automatico (apanha e da brilho ao que as regras permitem)"
	tKey[17] = "bALAlways"
	tEN[17] = "Always on (no key needed)"
	tPT[17] = "Sempre ligado (sem tecla)"
	tKey[18] = "bHLCorpses"
	tEN[18] = "Highlight lootable corpses (crosshair and scan)"
	tPT[18] = "Realcar cadaveres com loot (mira e varrimento)"
	tKey[19] = "bHLCorpseHideSearched"
	tEN[19] = "Hide corpses already searched"
	tPT[19] = "Esconder cadaveres ja revistados"
	tKey[20] = "bHLCorpseAlways"
	tEN[20] = "Always highlight lootable corpses (no key needed)"
	tPT[20] = "Realcar sempre os cadaveres com loot (sem tecla)"
	tKey[21] = "bHLCorpseFilter"
	tEN[21] = "Only highlight corpses with interesting loot"
	tPT[21] = "Realcar so cadaveres com loot interessante"
	tKey[22] = "bHLCFQuest"
	tEN[22] = "Interesting: quest items"
	tPT[22] = "Interessante: itens de missao"
	tKey[23] = "bHLCFKey"
	tEN[23] = "Interesting: keys"
	tPT[23] = "Interessante: chaves"
	tKey[24] = "bHLCFEnchanted"
	tEN[24] = "Interesting: enchanted weapons and armor"
	tPT[24] = "Interessante: armas e armaduras encantadas"
	tKey[25] = "bHLCFBooks"
	tEN[25] = "Interesting: books"
	tPT[25] = "Interessante: livros"
	tKey[26] = "bHLCFConsumables"
	tEN[26] = "Interesting: potions, food, ingredients and scrolls"
	tPT[26] = "Interessante: pocoes, comida, ingredientes e pergaminhos"
	tKey[27] = "bHLModule"
	tEN[27] = "Highlight module (turn off to disable every glow)"
	tPT[27] = "Modulo de realce (desligue para desativar todos os brilhos)"
	tKey[28] = "bKeepOpenNear"
	tEN[28] = "Keep the window open while I am near the target"
	tPT[28] = "Manter a janela aberta enquanto estou perto do alvo"
	tKey[29] = "bEngageByScroll"
	tEN[29] = "Passive mode: the mouse wheel selects the menu"
	tPT[29] = "Modo passivo: a roda do rato seleciona o menu"
	sKey = new string[22]
	sEN = new string[22]
	sPT = new string[22]
	sMin = new float[22]
	sMax = new float[22]
	sStep = new float[22]
	sFmt = new string[22]
	sOpt = new int[22]
	sKey[0] = "iScale"
	sEN[0] = "Window scale"
	sPT[0] = "Escala da janela"
	sMin[0] = 25.0
	sMax[0] = 400.0
	sStep[0] = 5.0
	sFmt[0] = "{0}%"
	sKey[1] = "iMaxLines"
	sEN[1] = "Visible lines (maximum)"
	sPT[1] = "Linhas visiveis (maximo)"
	sMin[1] = 1.0
	sMax[1] = 25.0
	sStep[1] = 1.0
	sFmt[1] = "{0}"
	sKey[2] = "iMinLines"
	sEN[2] = "Visible lines (minimum)"
	sPT[2] = "Linhas visiveis (minimo)"
	sMin[2] = 0.0
	sMax[2] = 25.0
	sStep[2] = 1.0
	sFmt[2] = "{0}"
	sKey[3] = "iItemLimit"
	sEN[3] = "Maximum items in the list (0 = no limit)"
	sPT[3] = "Maximo de itens na lista (0 = sem limite)"
	sMin[3] = 0.0
	sMax[3] = 200.0
	sStep[3] = 1.0
	sFmt[3] = "{0}"
	sKey[4] = "iOffsetX"
	sEN[4] = "Horizontal offset"
	sPT[4] = "Deslocamento horizontal"
	sMin[4] = -1000.0
	sMax[4] = 1000.0
	sStep[4] = 10.0
	sFmt[4] = "{0} px"
	sKey[5] = "iOffsetY"
	sEN[5] = "Vertical offset"
	sPT[5] = "Deslocamento vertical"
	sMin[5] = -1000.0
	sMax[5] = 1000.0
	sStep[5] = 10.0
	sFmt[5] = "{0} px"
	sKey[6] = "iAlphaNormal"
	sEN[6] = "Opacity"
	sPT[6] = "Opacidade"
	sMin[6] = 10.0
	sMax[6] = 100.0
	sStep[6] = 5.0
	sFmt[6] = "{0}%"
	sKey[7] = "iAlphaEmpty"
	sEN[7] = "Opacity when empty"
	sPT[7] = "Opacidade quando vazio"
	sMin[7] = 0.0
	sMax[7] = 100.0
	sStep[7] = 5.0
	sFmt[7] = "{0}%"
	sKey[8] = "iSearchHoldMs"
	sEN[8] = "Search: time to hold the key (0 = one tap)"
	sPT[8] = "Procurar: tempo a manter a tecla (0 = um toque)"
	sMin[8] = 0.0
	sMax[8] = 1000.0
	sStep[8] = 50.0
	sFmt[8] = "{0} ms"
	sKey[9] = "iHLCrosshairMs"
	sEN[9] = "Crosshair glow duration"
	sPT[9] = "Duracao do brilho na mira"
	sMin[9] = 100.0
	sMax[9] = 10000.0
	sStep[9] = 100.0
	sFmt[9] = "{0} ms"
	sKey[10] = "iHLScanHoldMs"
	sEN[10] = "Area scan: time to hold the key (0 = one tap)"
	sPT[10] = "Varrimento: tempo a manter a tecla (0 = um toque)"
	sMin[10] = 0.0
	sMax[10] = 2000.0
	sStep[10] = 50.0
	sFmt[10] = "{0} ms"
	sKey[11] = "iHLScanRadius"
	sEN[11] = "Area scan radius"
	sPT[11] = "Raio do varrimento"
	sMin[11] = 300.0
	sMax[11] = 5000.0
	sStep[11] = 100.0
	sFmt[11] = "{0}"
	sKey[12] = "iHLScanMs"
	sEN[12] = "Area scan glow duration"
	sPT[12] = "Duracao do brilho do varrimento"
	sMin[12] = 500.0
	sMax[12] = 10000.0
	sStep[12] = 500.0
	sFmt[12] = "{0} ms"
	sKey[13] = "iHLScanMax"
	sEN[13] = "Maximum objects per scan"
	sPT[13] = "Maximo de objetos por varrimento"
	sMin[13] = 8.0
	sMax[13] = 128.0
	sStep[13] = 8.0
	sFmt[13] = "{0}"
	sKey[14] = "iHLCorpseMaxDist"
	sEN[14] = "Corpse highlight distance"
	sPT[14] = "Distancia do realce de cadaveres"
	sMin[14] = 500.0
	sMax[14] = 5000.0
	sStep[14] = 100.0
	sFmt[14] = "{0}"
	sKey[15] = "iHLFillPercent"
	sEN[15] = "Glow strength"
	sPT[15] = "Intensidade do brilho"
	sMin[15] = 5.0
	sMax[15] = 100.0
	sStep[15] = 5.0
	sFmt[15] = "{0}%"
	sKey[16] = "iHLCMinValue"
	sEN[16] = "Interesting: minimum item value (0 = off)"
	sPT[16] = "Interessante: valor minimo do item (0 = desligado)"
	sMin[16] = 0.0
	sMax[16] = 5000.0
	sStep[16] = 50.0
	sFmt[16] = "{0}"
	sKey[17] = "iALPickupRadius"
	sEN[17] = "Auto-loot: pick-up radius"
	sPT[17] = "Apanhar automatico: raio"
	sMin[17] = 50.0
	sMax[17] = 1000.0
	sStep[17] = 10.0
	sFmt[17] = "{0}"
	sKey[18] = "iALMaxPerTick"
	sEN[18] = "Auto-loot: most items per pick-up"
	sPT[18] = "Apanhar automatico: maximo de itens por apanhar"
	sMin[18] = 1.0
	sMax[18] = 50.0
	sStep[18] = 1.0
	sFmt[18] = "{0}"
	sKey[19] = "iALHoldMs"
	sEN[19] = "Auto-loot: time to hold the key (0 = one tap)"
	sPT[19] = "Apanhar automatico: tempo a manter a tecla (0 = um toque)"
	sMin[19] = 0.0
	sMax[19] = 2000.0
	sStep[19] = 50.0
	sFmt[19] = "{0} ms"
	sKey[20] = "iALTimedMinutes"
	sEN[20] = "Auto-loot toggle key: stay on for (0 = until pressed again)"
	sPT[20] = "Apanhar automatico, tecla de ligar: ficar ligado durante (0 = ate carregar outra vez)"
	sMin[20] = 0.0
	sMax[20] = 30.0
	sStep[20] = 1.0
	sFmt[20] = "{0} min"
	sKey[21] = "iKeepOpenDistance"
	sEN[21] = "Keep-open distance"
	sPT[21] = "Distancia para manter a janela aberta"
	sMin[21] = 50.0
	sMax[21] = 1000.0
	sStep[21] = 10.0
	sFmt[21] = "{0}"
	aKey = new string[11]
	aMod = new string[11]
	aEN = new string[11]
	aPT = new string[11]
	aOptKey = new int[11]
	aOptMod = new int[11]
	aKey[0] = "iKeyTake"
	aMod[0] = "iModTake"
	aEN[0] = "Take"
	aPT[0] = "Pegar"
	aKey[1] = "iKeyTakeOne"
	aMod[1] = "iModTakeOne"
	aEN[1] = "Take only one"
	aPT[1] = "Pegar so um"
	aKey[2] = "iKeyUse"
	aMod[2] = "iModUse"
	aEN[2] = "Use / equip"
	aPT[2] = "Usar / equipar"
	aKey[3] = "iKeyTakeAll"
	aMod[3] = "iModTakeAll"
	aEN[3] = "Take all"
	aPT[3] = "Pegar tudo"
	aKey[4] = "iKeySearch"
	aMod[4] = "iModSearch"
	aEN[4] = "Search (open the container)"
	aPT[4] = "Procurar (abrir o contentor)"
	aKey[5] = "iKeyEquipRight"
	aMod[5] = "iModEquipRight"
	aEN[5] = "Equip in the right hand"
	aPT[5] = "Equipar na mao direita"
	aKey[6] = "iKeyEquipLeft"
	aMod[6] = "iModEquipLeft"
	aEN[6] = "Equip in the left hand"
	aPT[6] = "Equipar na mao esquerda"
	aKey[7] = "iHLScanKey"
	aMod[7] = ""
	aEN[7] = "Area scan key (hold)"
	aPT[7] = "Tecla do varrimento (manter)"
	aKey[8] = "iALToggleKey"
	aMod[8] = ""
	aEN[8] = "Auto-loot: toggle key"
	aPT[8] = "Apanhar automatico: tecla de ligar/desligar"
	aKey[9] = "iALHoldKey"
	aMod[9] = ""
	aEN[9] = "Auto-loot: hold key"
	aPT[9] = "Apanhar automatico: tecla para manter premida"
	aKey[10] = "iEngageKey"
	aMod[10] = "iEngageMod"
	aEN[10] = "Passive mode: select the menu"
	aPT[10] = "Modo passivo: selecionar o menu"
	pKey = new string[11]
	pMod = new string[11]
	pOptKey = new int[11]
	pOptMod = new int[11]
	pKey[0] = "iPadTake"
	pMod[0] = "iPadModTake"
	pKey[1] = "iPadTakeOne"
	pMod[1] = "iPadModTakeOne"
	pKey[2] = "iPadUse"
	pMod[2] = "iPadModUse"
	pKey[3] = "iPadTakeAll"
	pMod[3] = "iPadModTakeAll"
	pKey[4] = "iPadSearch"
	pMod[4] = "iPadModSearch"
	pKey[5] = "iPadEquipRight"
	pMod[5] = "iPadModEquipRight"
	pKey[6] = "iPadEquipLeft"
	pMod[6] = "iPadModEquipLeft"
	pKey[7] = "iHLScanPad"
	pMod[7] = ""
	pKey[8] = "iALPadToggle"
	pMod[8] = ""
	pKey[9] = "iALPadHold"
	pMod[9] = ""
	pKey[10] = "iPadEngageKey"
	pMod[10] = "iPadEngageMod"
	padMask = new int[17]
	padName = new string[17]
	padMask[0] = 0
	padName[0] = L("None", "Nenhum")
	padMask[1] = 4096
	padName[1] = L("A", "A")
	padMask[2] = 8192
	padName[2] = L("B", "B")
	padMask[3] = 16384
	padName[3] = L("X", "X")
	padMask[4] = 32768
	padName[4] = L("Y", "Y")
	padMask[5] = 256
	padName[5] = L("LB", "LB")
	padMask[6] = 512
	padName[6] = L("RB", "RB")
	padMask[7] = 9
	padName[7] = L("LT", "LT")
	padMask[8] = 10
	padName[8] = L("RT", "RT")
	padMask[9] = 32
	padName[9] = L("Back", "Back")
	padMask[10] = 16
	padName[10] = L("Start", "Start")
	padMask[11] = 64
	padName[11] = L("Left stick click", "Clique do analogico esq.")
	padMask[12] = 128
	padName[12] = L("Right stick click", "Clique do analogico dir.")
	padMask[13] = 1
	padName[13] = L("D-pad up", "D-pad cima")
	padMask[14] = 2
	padName[14] = L("D-pad down", "D-pad baixo")
	padMask[15] = 4
	padName[15] = L("D-pad left", "D-pad esquerda")
	padMask[16] = 8
	padName[16] = L("D-pad right", "D-pad direita")
	cName = new string[34]
	cEN = new string[34]
	cPT = new string[34]
	cExtra = new int[34]
	oCat = new int[34]
	oPick = new int[34]
	oGlow = new int[34]
	oMinVal = new int[34]
	oMinVpw = new int[34]
	oMinX = new int[34]
	cName[0] = "Weapon1H"
	cEN[0] = "One-handed weapons"
	cPT[0] = "Armas de uma mao"
	cExtra[0] = 2
	cName[1] = "Weapon2H"
	cEN[1] = "Two-handed weapons"
	cPT[1] = "Armas de duas maos"
	cExtra[1] = 2
	cName[2] = "Bow"
	cEN[2] = "Bows and crossbows"
	cPT[2] = "Arcos e bestas"
	cExtra[2] = 2
	cName[3] = "Staff"
	cEN[3] = "Staves"
	cPT[3] = "Cajados"
	cExtra[3] = 2
	cName[4] = "Ammo"
	cEN[4] = "Ammo"
	cPT[4] = "Municao"
	cExtra[4] = 2
	cName[5] = "ArmorHeavy"
	cEN[5] = "Heavy armor"
	cPT[5] = "Armadura pesada"
	cExtra[5] = 1
	cName[6] = "ArmorLight"
	cEN[6] = "Light armor"
	cPT[6] = "Armadura leve"
	cExtra[6] = 1
	cName[7] = "Clothing"
	cEN[7] = "Clothing"
	cPT[7] = "Roupas"
	cExtra[7] = 1
	cName[8] = "Shield"
	cEN[8] = "Shields"
	cPT[8] = "Escudos"
	cExtra[8] = 1
	cName[9] = "Jewelry"
	cEN[9] = "Jewelry"
	cPT[9] = "Joias"
	cExtra[9] = 1
	cName[10] = "Potion"
	cEN[10] = "Potions"
	cPT[10] = "Pocoes"
	cExtra[10] = 0
	cName[11] = "Poison"
	cEN[11] = "Poisons"
	cPT[11] = "Venenos"
	cExtra[11] = 0
	cName[12] = "Food"
	cEN[12] = "Food and drinks"
	cPT[12] = "Comida e bebidas"
	cExtra[12] = 0
	cName[13] = "Ingredient"
	cEN[13] = "Ingredients"
	cPT[13] = "Ingredientes"
	cExtra[13] = 0
	cName[14] = "Scroll"
	cEN[14] = "Scrolls"
	cPT[14] = "Pergaminhos"
	cExtra[14] = 0
	cName[15] = "SpellTome"
	cEN[15] = "Spell tomes"
	cPT[15] = "Tomos de feitico"
	cExtra[15] = 0
	cName[16] = "SkillBook"
	cEN[16] = "Skill books"
	cPT[16] = "Livros de skill"
	cExtra[16] = 0
	cName[17] = "BookOther"
	cEN[17] = "Other books and notes"
	cPT[17] = "Outros livros e notas"
	cExtra[17] = 0
	cName[18] = "Key"
	cEN[18] = "Keys"
	cPT[18] = "Chaves"
	cExtra[18] = 0
	cName[19] = "SoulGemEmpty"
	cEN[19] = "Empty soul gems"
	cPT[19] = "Gemas de alma vazias"
	cExtra[19] = 0
	cName[20] = "SoulGemFilled"
	cEN[20] = "Filled soul gems"
	cPT[20] = "Gemas de alma cheias"
	cExtra[20] = 0
	cName[21] = "Gem"
	cEN[21] = "Gems"
	cPT[21] = "Gemas"
	cExtra[21] = 0
	cName[22] = "Ingot"
	cEN[22] = "Ingots"
	cPT[22] = "Barras"
	cExtra[22] = 0
	cName[23] = "Ore"
	cEN[23] = "Loose ore"
	cPT[23] = "Minerio solto"
	cExtra[23] = 0
	cName[24] = "Lockpick"
	cEN[24] = "Lockpicks"
	cPT[24] = "Lockpicks"
	cExtra[24] = 0
	cName[25] = "Gold"
	cEN[25] = "Gold"
	cPT[25] = "Ouro"
	cExtra[25] = 0
	cName[26] = "Torch"
	cEN[26] = "Torches and lights"
	cPT[26] = "Tochas e luzes"
	cExtra[26] = 0
	cName[27] = "MiscOther"
	cEN[27] = "Other misc items"
	cPT[27] = "Outros itens diversos"
	cExtra[27] = 0
	cName[28] = "Flora"
	cEN[28] = "Flora (harvest)"
	cPT[28] = "Flora (colher)"
	cExtra[28] = 0
	cName[29] = "OreVein"
	cEN[29] = "Ore veins"
	cPT[29] = "Filoes de minerio"
	cExtra[29] = 0
	cName[30] = "Activator"
	cEN[30] = "Activators"
	cPT[30] = "Ativadores"
	cExtra[30] = 0
	cName[31] = "Container"
	cEN[31] = "Containers"
	cPT[31] = "Contentores"
	cExtra[31] = 0
	cName[32] = "Door"
	cEN[32] = "Doors"
	cPT[32] = "Portas"
	cExtra[32] = 0
	cName[33] = "Furniture"
	cEN[33] = "Furniture"
	cPT[33] = "Mobilia"
	cExtra[33] = 0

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
	if c < 30
		return "Type." + cName[c]
	endif
	return "Category." + cName[c]
EndFunction

int Function ColorDefault(int c)
	if c < 30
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
	AddToggleRange(28, 28)
	AddSliderRange(21, 21)
	AddToggleRange(29, 29)
	AddHeaderOption(L("Behavior", "Comportamento"))
	AddToggleRange(0, 4)
	AddHeaderOption(L("Sorting", "Ordenacao"))
	AddToggleRange(9, 9)
	oSortBy = AddMenuOption(L("Sort by", "Ordenar por"), SortByName(BetterLootingNative.GetInt("iSortBy", 0)))
	AddToggleRange(9 + 1, 11)
	AddHeaderOption(L("Window size and lines", "Tamanho e linhas da janela"))
	AddSliderRange(0, 3)
	AddHeaderOption(L("Window position", "Posicao da janela"))
	oAnchorX = AddMenuOption(L("Horizontal anchor", "Ancora horizontal"), AnchorXName(BetterLootingNative.GetInt("iAnchorX", 0)))
	oAnchorY = AddMenuOption(L("Vertical anchor", "Ancora vertical"), AnchorYName(BetterLootingNative.GetInt("iAnchorY", 0)))
	AddSliderRange(4, 5)
	AddHeaderOption(L("Window opacity", "Opacidade da janela"))
	AddSliderRange(6, 7)
	AddHeaderOption(L("Columns and icons", "Colunas e icones"))
	AddToggleRange(5, 8)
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
	AddSliderRange(8, 8)
	AddSliderRange(10, 10)
	AddSliderRange(19, 19)
	AddEmptyOption()
EndFunction

Function DrawHighlight()
	AddHeaderOption(L("Highlight module", "Modulo de realce"))
	AddToggleRange(27, 27)
	AddHeaderOption(L("Crosshair highlight", "Realce na mira"))
	AddToggleRange(12, 14)
	AddSliderRange(9, 9)
	AddSliderRange(15, 15)
	AddHeaderOption(L("Area scan", "Varrimento por raio"))
	AddToggleRange(15, 15)
	AddSliderRange(11, 13)
	AddHeaderOption(L("Glow color by category (crosshair, area scan and auto-loot)", "Cor do brilho por categoria (mira, varrimento e apanhar automatico)"))
	int c = 0
	while c < 34
		oCat[c] = AddMenuOption(L(cEN[c], cPT[c]), GlowName(BetterLootingNative.GetRule(CatSection(c), "GlowColor", 0)))
		c += 1
	endwhile
EndFunction

Function DrawAutoLoot()
	SetCursorFillMode(LEFT_TO_RIGHT)
	AddHeaderOption(L("Auto-loot", "Apanhar automatico"))
	AddHeaderOption("")
	AddToggleRange(16, 17)
	AddSliderRange(17, 17)
	AddSliderRange(18, 18)
	AddSliderRange(20, 20)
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
	AddToggleRange(18, 18)
	oCorpseGlow = AddMenuOption(L("Corpse glow", "Brilho dos cadaveres"), GlowName(BetterLootingNative.GetInt("iHLCorpseGlow", 4)))
	AddSliderRange(14, 14)
	AddToggleRange(19, 20)
	AddHeaderOption(L("Corpse loot filters", "Filtros do loot dos cadaveres"))
	AddToggleRange(21, 26)
	AddSliderRange(16, 16)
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
	elseif a_option == sOpt[3]
		SetInfoText(L("Stops the list after this many items. 0 means all items are listed.", "Para a lista neste numero de itens. 0 lista todos os itens."))
	elseif a_option == sOpt[15]
		SetInfoText(L("How strong the colored glow is, in 5 steps (100, 60, 35, 18 and 8%). The Classic look does not change with this.", "Define quanto forte e o brilho colorido, em 5 niveis (100, 60, 35, 18 e 8%). O aspeto Classico nao muda com isto."))
	endif
EndEvent
