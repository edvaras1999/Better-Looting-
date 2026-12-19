#pragma once

// Definicoes do Better Looting. Vem do BetterLooting.ini (ao lado da DLL) e podem ser
// alteradas no MCM, que grava no mesmo ficheiro. Os nomes comecam por b (0/1) ou i (inteiro).
struct Settings
{
	// comportamento
	static bool	bDisableInCombat;
	static bool	bDisableTheft;
	static bool	bDisablePickpocketing;
	static bool	bDisableIfEmpty;
	static bool	bCloseIfEmpty;
	static bool	bUseConsole;
	static bool	bForceAnsi;

	// ordenacao da lista
	static bool	bSortByCategory;		// agrupa por categoria (ordem do QuickLootIE)
	static bool	bSortDescending;		// atributo em ordem descendente
	static bool	bSortWeightlessFirst;	// itens sem peso primeiro, dentro da categoria
	static int	iSortBy;				// 0 = nome, 1 = valor, 2 = peso, 3 = valor por peso

	// colunas e icones
	static bool	bShowValue;
	static bool	bShowWeight;
	static bool	bShowValuePerWeight;
	static bool	bShowItemIcons;

	// janela
	static int	iScale;
	static int	iItemLimit;		// maximo de itens na lista (0 = sem limite)
	static int	iMaxLines;		// linhas visiveis da lista
	static int	iMinLines;
	static int	iAnchorX;
	static int	iAnchorY;
	static int	iOffsetX;
	static int	iOffsetY;
	static int	iAlphaNormal;
	static int	iAlphaEmpty;

	// teclas da janela de loot. Codigo: 1-255 = teclado (DirectInput), 256-265 = botoes do rato.
	// Modificador: 0 = nenhum, 1 = Shift, 2 = Ctrl, 3 = Alt.
	static int	iKeyTake;
	static int	iModTake;
	static int	iKeyTakeOne;
	static int	iModTakeOne;
	static int	iKeyUse;
	static int	iModUse;
	static int	iKeyTakeAll;
	static int	iModTakeAll;
	static int	iKeySearch;
	static int	iModSearch;
	static int	iSearchHoldMs;
	static int	iKeyEquipRight;
	static int	iModEquipRight;
	static int	iKeyEquipLeft;
	static int	iModEquipLeft;
	static int	iEquipSlotIdRight;	// identificador da mao direita em Actor.EquipItemEx
	static int	iEquipSlotIdLeft;	// identificador da mao esquerda em Actor.EquipItemEx

	// comando (gamepad): mascara do botao XInput (0 = sem botao). Modificador: 0 = nenhum, 0x100 = LB, 0x200 = RB, 9 = LT, 10 = RT.
	static int	iPadTake;
	static int	iPadModTake;
	static int	iPadTakeOne;
	static int	iPadModTakeOne;
	static int	iPadUse;
	static int	iPadModUse;
	static int	iPadTakeAll;
	static int	iPadModTakeAll;
	static int	iPadSearch;
	static int	iPadModSearch;
	static int	iPadEquipRight;
	static int	iPadModEquipRight;
	static int	iPadEquipLeft;
	static int	iPadModEquipLeft;
	static int	iHLScanPad;			// botao do varrimento no comando (0 = sem botao)

	// filtros dos cadaveres (so contam com bHLCorpseFilter ligado)
	static bool	bHLCorpseFilter;
	static bool	bHLCFQuest;
	static bool	bHLCFKey;
	static bool	bHLCFEnchanted;
	static bool	bHLCFBooks;
	static bool	bHLCFConsumables;
	static int	iHLCMinValue;		// valor minimo de um item (0 = ignorar)
	static bool	bHLCorpseAlways;	// realce permanente dos cadaveres

	// apanhar automatico (as regras por tipo estao em BetterLooting_AutoLoot.ini)
	static bool	bAutoLoot;			// funcao disponivel
	static bool	bALAlways;			// funciona sempre (sem tecla)
	static int	iALPickupRadius;	// raio da rajada
	static int	iALMaxPerTick;		// maximo de itens por rajada
	static int	iALTimedMinutes;	// a tecla de ligar/desligar liga por este tempo (0 = ate carregar outra vez)
	static bool	bHLModule;			// modulo de realce (desligado: nenhum brilho, nenhum trabalho)
	static int	iALHoldMs;			// tempo a manter a tecla premida
	static int	iALToggleKey;		// tecla que liga/desliga (0 = nenhuma; codigos como as outras teclas)
	static int	iALHoldKey;			// tecla que se mantem premida (0 = nenhuma)
	static int	iALPadToggle;		// botao do comando que liga/desliga (0 = nenhum)
	static int	iALPadHold;			// botao do comando que se mantem premido (0 = nenhum)

	// janela de loot: modo e permanencia
	static int	iLootMode;			// 0 = padrao, 1 = passivo (so responde depois de selecionar o menu)
	static bool	bKeepOpenNear;		// a janela fica aberta enquanto o jogador esta perto do alvo
	static int	iKeepOpenDistance;	// distancia (unidades) ate onde a janela se mantem
	static bool	bEngageByScroll;	// no modo passivo, a roda do rato seleciona o menu
	static int	iEngageKey;			// tecla que seleciona o menu (com o modificador)
	static int	iEngageMod;
	static int	iPadEngageKey;		// botao do comando que seleciona o menu (com o modificador)
	static int	iPadEngageMod;

	// visual: 0 = Redesigned, 1 = QuickLootIE original
	static int	iControlsView;		// controlos mostrados no MCM: 0 = automatico, 1 = teclado, 2 = comando
	static int	iHLCorpseGlow;		// brilho dos cadaveres: 0 desligado, 1 classico, 2 dourado, 3 branco, 4 verde, 5 ciano, 6 vermelho
	static int	iVisual;
	static char	sCustomSwf[128];		// nome do ficheiro SWF personalizado em Data\Interface\ (sem caminho; vazio = usar iVisual)
	static bool	bBlockTakeAllOverweight;	// bloqueia Pegar Tudo se ultrapassar o limite de peso
	static bool	bShowPickpocketChance;	// mostra percentagem e cor no pickpocket
	static bool	bSmartItemColors;		// cores para livros nao lidos / skill books / encantados / missao
	static int	iALMassHoldMs;			// manter a tecla de loot premida (ms) para apanhar tudo em volta (mesmo em modo passivo)
	static int	iKhaosFontScale;		// escala da fonte do menu KHA-OS em % (100 a 250)
	static int	iHLStyle;				// estilo do realce: 0 = suave melhorado, 1 = contorno fino sem preenchimento
	static int	iAlphaPassive;			// opacidade (%) no modo passivo antes de selecionar o menu
	// cartao de detalhes (QuickLoot Details integrado)
	static bool	bDetailsEnabled;		// ativo por omissao
	static bool	bDetailsWorld;			// cartao ao apontar para itens soltos no mundo
	static int	iDetailsSide;			// 0 = esquerda, 1 = direita, 2 = por baixo (omissao)
	static int	iDetailsScale;			// escala em % (50 a 200)
	static int	iDetailsBgOpacity;		// opacidade do fundo em % (0 a 100)
	static bool	bDetailsIcons;			// icones de categoria
	static bool	bDetailsCompare;		// comparar arma com equipada
	static int	iDetailsMaxRows;		// maximo de linhas de efeito/descricao (1 a 8)
	static bool	bDetailsPluginSource;	// mostrar indice do mod/plugin (hex)
	// idioma do MCM: 0 = English, 1 = Portugues
	static int	iLanguage;

	// realce de objetos (Highlight)
	static bool	bHLEnabled;
	static bool	bHLRedStealable;	// o que seria roubo fica a vermelho
	static bool	bHLIgnoreUnnamed;
	static int	iHLCrosshairMs;		// duracao do realce na mira
	static int	iHLFillPercent;		// intensidade do brilho (0 a 100; aplicada em 5 niveis)
	static bool	bHLDebug;			// regista no log o que o realce decide para cada objeto na mira

	// varrimento por raio (tecla premida) e cadaveres lootaveis
	static bool	bHLScanEnabled;
	static int	iHLScanKey;			// codigo DirectInput (E = 18)
	static int	iHLScanHoldMs;		// tempo a manter a tecla premida
	static int	iHLScanRadius;		// raio, em unidades do jogo
	static int	iHLScanMs;			// duracao do brilho do varrimento
	static int	iHLScanMax;			// maximo de objetos realcados por varrimento
	static bool	bHLCorpses;			// o varrimento inclui cadaveres com loot
	static bool	bHLCorpseHideSearched;
	static int	iHLCorpseMaxDist;

	static bool Get(const char *name, int &out);			// valor atual
	static bool GetDefault(const char *name, int &out);		// valor por omissao
	static bool Set(const char *name, int val);				// so em memoria (consola)
	static bool SetAndSave(const char *name, int val);		// memoria + BetterLooting.ini

	static void Load();

	// BetterLooting_AutoLoot.ini (ao lado da DLL): regras do apanhar automatico
	static void SetCustomSwfAndSave(const char *name);
	static const char *GetAutoLootIniPath();
};
