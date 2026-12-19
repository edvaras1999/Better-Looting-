# -*- coding: utf-8 -*-
"""Gera papyrus/src/BetterLootingMCM.psc (menu MCM do Better Looting) a partir de tabelas.
   Uso: python tools/gen_mcm.py
   Inglês por omissão, português opcional (sem acentos, por causa das fontes do jogo). Cinco páginas:
   General, Controls, Highlight, Auto-loot, Corpses."""
import os

# interruptores (definicoes b...): chave, EN, PT
T = [
    ('bDisableInCombat', 'Disable in combat', 'Desativar em combate'),
    ('bDisableTheft', 'Disable when stealing', 'Desativar em roubo'),
    ('bDisablePickpocketing', 'Disable when pickpocketing', 'Desativar em pickpocket'),
    ('bDisableIfEmpty', 'Disable if the container is empty', 'Desativar se o contentor estiver vazio'),
    ('bCloseIfEmpty', 'Close when it becomes empty', 'Fechar quando ficar vazio'),
    ('bShowValue', 'Show value column', 'Mostrar coluna de valor'),
    ('bShowWeight', 'Show weight column', 'Mostrar coluna de peso'),
    ('bShowValuePerWeight', 'Show value per weight column', 'Mostrar coluna de valor por peso'),
    ('bShowItemIcons', 'Show item icons', 'Mostrar icones dos itens'),
    ('bSortByCategory', 'Group by category (gold, gems, potions, weapons...)', 'Agrupar por categoria (ouro, gemas, pocoes, armas...)'),
    ('bSortDescending', 'Descending order', 'Ordem descendente'),
    ('bSortWeightlessFirst', 'Weightless items first', 'Itens sem peso primeiro'),
    ('bHLEnabled', 'Highlight the object under the crosshair', 'Realcar o objeto na mira'),
    ('bHLRedStealable', 'Red glow for what would be stealing', 'Brilho vermelho para o que seria roubo'),
    ('bHLIgnoreUnnamed', 'Ignore objects without a name', 'Ignorar objetos sem nome'),
    ('bHLScanEnabled', 'Area scan (hold the key)', 'Varrimento por raio (manter a tecla)'),
    ('bAutoLoot', 'Auto-loot (picks up and lights what your rules allow)', 'Apanhar automatico (apanha e da brilho ao que as regras permitem)'),
    ('bALAlways', 'Always on (no key needed)', 'Sempre ligado (sem tecla)'),
    ('bHLCorpses', 'Highlight lootable corpses (crosshair and scan)', 'Realcar cadaveres com loot (mira e varrimento)'),
    ('bHLCorpseHideSearched', 'Hide corpses already searched', 'Esconder cadaveres ja revistados'),
    ('bHLCorpseAlways', 'Always highlight lootable corpses (no key needed)', 'Realcar sempre os cadaveres com loot (sem tecla)'),
    ('bHLCorpseFilter', 'Only highlight corpses with interesting loot', 'Realcar so cadaveres com loot interessante'),
    ('bHLCFQuest', 'Interesting: quest items', 'Interessante: itens de missao'),
    ('bHLCFKey', 'Interesting: keys', 'Interessante: chaves'),
    ('bHLCFEnchanted', 'Interesting: enchanted weapons and armor', 'Interessante: armas e armaduras encantadas'),
    ('bHLCFBooks', 'Interesting: books', 'Interessante: livros'),
    ('bHLCFConsumables', 'Interesting: potions, food, ingredients and scrolls', 'Interessante: pocoes, comida, ingredientes e pergaminhos'),
    ('bHLModule', 'Highlight module (turn off to disable every glow)', 'Modulo de realce (desligue para desativar todos os brilhos)'),
    ('bKeepOpenNear', 'Keep the window open while I am near the target', 'Manter a janela aberta enquanto estou perto do alvo'),
    ('bEngageByScroll', 'Passive mode: the mouse wheel selects the menu', 'Modo passivo: a roda do rato seleciona o menu'),
]
# sliders (definicoes i...): chave, EN, PT, min, max, passo, formato
S = [
    ('iScale', 'Window scale', 'Escala da janela', 25, 400, 5, '{0}%'),
    ('iMaxLines', 'Visible lines (maximum)', 'Linhas visiveis (maximo)', 1, 25, 1, '{0}'),
    ('iMinLines', 'Visible lines (minimum)', 'Linhas visiveis (minimo)', 0, 25, 1, '{0}'),
    ('iItemLimit', 'Maximum items in the list (0 = no limit)', 'Maximo de itens na lista (0 = sem limite)', 0, 200, 1, '{0}'),
    ('iOffsetX', 'Horizontal offset', 'Deslocamento horizontal', -1000, 1000, 10, '{0} px'),
    ('iOffsetY', 'Vertical offset', 'Deslocamento vertical', -1000, 1000, 10, '{0} px'),
    ('iAlphaNormal', 'Opacity', 'Opacidade', 10, 100, 5, '{0}%'),
    ('iAlphaEmpty', 'Opacity when empty', 'Opacidade quando vazio', 0, 100, 5, '{0}%'),
    ('iSearchHoldMs', 'Search: time to hold the key (0 = one tap)', 'Procurar: tempo a manter a tecla (0 = um toque)', 0, 1000, 50, '{0} ms'),
    ('iHLCrosshairMs', 'Crosshair glow duration', 'Duracao do brilho na mira', 100, 10000, 100, '{0} ms'),
    ('iHLScanHoldMs', 'Area scan: time to hold the key (0 = one tap)', 'Varrimento: tempo a manter a tecla (0 = um toque)', 0, 2000, 50, '{0} ms'),
    ('iHLScanRadius', 'Area scan radius', 'Raio do varrimento', 300, 5000, 100, '{0}'),
    ('iHLScanMs', 'Area scan glow duration', 'Duracao do brilho do varrimento', 500, 10000, 500, '{0} ms'),
    ('iHLScanMax', 'Maximum objects per scan', 'Maximo de objetos por varrimento', 8, 128, 8, '{0}'),
    ('iHLCorpseMaxDist', 'Corpse highlight distance', 'Distancia do realce de cadaveres', 500, 5000, 100, '{0}'),
    ('iHLFillPercent', 'Glow strength', 'Intensidade do brilho', 5, 100, 5, '{0}%'),
    ('iHLCMinValue', 'Interesting: minimum item value (0 = off)', 'Interessante: valor minimo do item (0 = desligado)', 0, 5000, 50, '{0}'),
    ('iALPickupRadius', 'Auto-loot: pick-up radius', 'Apanhar automatico: raio', 50, 1000, 10, '{0}'),
    ('iALMaxPerTick', 'Auto-loot: most items per pick-up', 'Apanhar automatico: maximo de itens por apanhar', 1, 50, 1, '{0}'),
    ('iALHoldMs', 'Auto-loot: time to hold the key (0 = one tap)', 'Apanhar automatico: tempo a manter a tecla (0 = um toque)', 0, 2000, 50, '{0} ms'),
    ('iALTimedMinutes', 'Auto-loot toggle key: stay on for (0 = until pressed again)', 'Apanhar automatico, tecla de ligar: ficar ligado durante (0 = ate carregar outra vez)', 0, 30, 1, '{0} min'),
    ('iKeepOpenDistance', 'Keep-open distance', 'Distancia para manter a janela aberta', 50, 1000, 10, '{0}'),
]
# teclado e rato: chave, modificador, EN, PT
A = [
    ('iKeyTake', 'iModTake', 'Take', 'Pegar'),
    ('iKeyTakeOne', 'iModTakeOne', 'Take only one', 'Pegar so um'),
    ('iKeyUse', 'iModUse', 'Use / equip', 'Usar / equipar'),
    ('iKeyTakeAll', 'iModTakeAll', 'Take all', 'Pegar tudo'),
    ('iKeySearch', 'iModSearch', 'Search (open the container)', 'Procurar (abrir o contentor)'),
    ('iKeyEquipRight', 'iModEquipRight', 'Equip in the right hand', 'Equipar na mao direita'),
    ('iKeyEquipLeft', 'iModEquipLeft', 'Equip in the left hand', 'Equipar na mao esquerda'),
    ('iHLScanKey', '', 'Area scan key (hold)', 'Tecla do varrimento (manter)'),
    ('iALToggleKey', '', 'Auto-loot: toggle key', 'Apanhar automatico: tecla de ligar/desligar'),
    ('iALHoldKey', '', 'Auto-loot: hold key', 'Apanhar automatico: tecla para manter premida'),
    ('iEngageKey', 'iEngageMod', 'Passive mode: select the menu', 'Modo passivo: selecionar o menu'),
]
# comando: chave, modificador
P = [('iPadTake', 'iPadModTake'), ('iPadTakeOne', 'iPadModTakeOne'), ('iPadUse', 'iPadModUse'),
     ('iPadTakeAll', 'iPadModTakeAll'), ('iPadSearch', 'iPadModSearch'), ('iPadEquipRight', 'iPadModEquipRight'),
     ('iPadEquipLeft', 'iPadModEquipLeft'), ('iHLScanPad', ''), ('iALPadToggle', ''), ('iALPadHold', ''), ('iPadEngageKey', 'iPadEngageMod')]
# botoes do comando: mascara, EN, PT
PADS = [(0, 'None', 'Nenhum'), (0x1000, 'A', 'A'), (0x2000, 'B', 'B'), (0x4000, 'X', 'X'), (0x8000, 'Y', 'Y'),
        (0x100, 'LB', 'LB'), (0x200, 'RB', 'RB'), (9, 'LT', 'LT'), (10, 'RT', 'RT'), (0x20, 'Back', 'Back'),
        (0x10, 'Start', 'Start'), (0x40, 'Left stick click', 'Clique do analogico esq.'),
        (0x80, 'Right stick click', 'Clique do analogico dir.'), (0x1, 'D-pad up', 'D-pad cima'),
        (0x2, 'D-pad down', 'D-pad baixo'), (0x4, 'D-pad left', 'D-pad esquerda'), (0x8, 'D-pad right', 'D-pad direita')]
# categorias de brilho: nome da seccao, EN, PT, extra (0 nenhum, 1 armadura, 2 dano)
C = [('Weapon1H', 'One-handed weapons', 'Armas de uma mao', 2), ('Weapon2H', 'Two-handed weapons', 'Armas de duas maos', 2),
     ('Bow', 'Bows and crossbows', 'Arcos e bestas', 2), ('Staff', 'Staves', 'Cajados', 2), ('Ammo', 'Ammo', 'Municao', 2),
     ('ArmorHeavy', 'Heavy armor', 'Armadura pesada', 1), ('ArmorLight', 'Light armor', 'Armadura leve', 1),
     ('Clothing', 'Clothing', 'Roupas', 1), ('Shield', 'Shields', 'Escudos', 1), ('Jewelry', 'Jewelry', 'Joias', 1),
     ('Potion', 'Potions', 'Pocoes', 0), ('Poison', 'Poisons', 'Venenos', 0), ('Food', 'Food and drinks', 'Comida e bebidas', 0),
     ('Ingredient', 'Ingredients', 'Ingredientes', 0), ('Scroll', 'Scrolls', 'Pergaminhos', 0),
     ('SpellTome', 'Spell tomes', 'Tomos de feitico', 0), ('SkillBook', 'Skill books', 'Livros de skill', 0),
     ('BookOther', 'Other books and notes', 'Outros livros e notas', 0), ('Key', 'Keys', 'Chaves', 0),
     ('SoulGemEmpty', 'Empty soul gems', 'Gemas de alma vazias', 0), ('SoulGemFilled', 'Filled soul gems', 'Gemas de alma cheias', 0),
     ('Gem', 'Gems', 'Gemas', 0), ('Ingot', 'Ingots', 'Barras', 0), ('Ore', 'Loose ore', 'Minerio solto', 0),
     ('Lockpick', 'Lockpicks', 'Lockpicks', 0), ('Gold', 'Gold', 'Ouro', 0),
     ('Torch', 'Torches and lights', 'Tochas e luzes', 0), ('MiscOther', 'Other misc items', 'Outros itens diversos', 0),
     ('Flora', 'Flora (harvest)', 'Flora (colher)', 0), ('OreVein', 'Ore veins', 'Filoes de minerio', 0),
     ('Activator', 'Activators', 'Ativadores', 0), ('Container', 'Containers', 'Contentores', 0),
     ('Door', 'Doors', 'Portas', 0), ('Furniture', 'Furniture', 'Mobilia', 0)]

def q(s): return '"%s"' % s
def tix(key): return [t[0] for t in T].index(key)
def six(key): return [s[0] for s in S].index(key)

def init_tables():
    o = []
    n = len(T)
    o.append('\ttKey = new string[%d]\n\ttEN = new string[%d]\n\ttPT = new string[%d]\n\ttOpt = new int[%d]' % (n, n, n, n))
    for i, (k, en, pt) in enumerate(T):
        o.append('\ttKey[%d] = %s\n\ttEN[%d] = %s\n\ttPT[%d] = %s' % (i, q(k), i, q(en), i, q(pt)))
    n = len(S)
    o.append('\tsKey = new string[%d]\n\tsEN = new string[%d]\n\tsPT = new string[%d]\n\tsMin = new float[%d]\n\tsMax = new float[%d]\n\tsStep = new float[%d]\n\tsFmt = new string[%d]\n\tsOpt = new int[%d]' % ((n,) * 8))
    for i, (k, en, pt, mn, mx, st, fm) in enumerate(S):
        o.append('\tsKey[%d] = %s\n\tsEN[%d] = %s\n\tsPT[%d] = %s\n\tsMin[%d] = %d.0\n\tsMax[%d] = %d.0\n\tsStep[%d] = %d.0\n\tsFmt[%d] = %s' % (i, q(k), i, q(en), i, q(pt), i, mn, i, mx, i, st, i, q(fm)))
    n = len(A)
    o.append('\taKey = new string[%d]\n\taMod = new string[%d]\n\taEN = new string[%d]\n\taPT = new string[%d]\n\taOptKey = new int[%d]\n\taOptMod = new int[%d]' % ((n,) * 6))
    for i, (k, m, en, pt) in enumerate(A):
        o.append('\taKey[%d] = %s\n\taMod[%d] = %s\n\taEN[%d] = %s\n\taPT[%d] = %s' % (i, q(k), i, q(m), i, q(en), i, q(pt)))
    n = len(P)
    o.append('\tpKey = new string[%d]\n\tpMod = new string[%d]\n\tpOptKey = new int[%d]\n\tpOptMod = new int[%d]' % ((n,) * 4))
    for i, (k, m) in enumerate(P):
        o.append('\tpKey[%d] = %s\n\tpMod[%d] = %s' % (i, q(k), i, q(m)))
    n = len(PADS)
    o.append('\tpadMask = new int[%d]\n\tpadName = new string[%d]' % (n, n))
    for i, (mask, en, pt) in enumerate(PADS):
        o.append('\tpadMask[%d] = %d\n\tpadName[%d] = L(%s, %s)' % (i, mask, i, q(en), q(pt)))
    n = len(C)
    o.append('\tcName = new string[%d]\n\tcEN = new string[%d]\n\tcPT = new string[%d]\n\tcExtra = new int[%d]\n\toCat = new int[%d]\n\toPick = new int[%d]\n\toGlow = new int[%d]\n\toMinVal = new int[%d]\n\toMinVpw = new int[%d]\n\toMinX = new int[%d]' % ((n,) * 10))
    for i, (k, en, pt, ex) in enumerate(C):
        o.append('\tcName[%d] = %s\n\tcEN[%d] = %s\n\tcPT[%d] = %s\n\tcExtra[%d] = %d' % (i, q(k), i, q(en), i, q(pt), i, ex))
    return '\n'.join(o)

TEMPLATE = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'mcm_template.psc'), encoding='utf-8').read()

out = TEMPLATE.replace('@@INIT_TABLES@@', init_tables())
out = out.replace('@@T_LAST_BEHAVIOR@@', str(tix('bCloseIfEmpty')))
for name in ['bShowValue', 'bShowItemIcons', 'bSortByCategory', 'bSortWeightlessFirst', 'bHLEnabled', 'bHLIgnoreUnnamed',
             'bHLScanEnabled', 'bAutoLoot', 'bALAlways', 'bHLCorpses', 'bHLCorpseAlways', 'bHLCorpseFilter', 'bHLCFConsumables', 'bHLCorpseHideSearched', 'bHLModule', 'bKeepOpenNear', 'bEngageByScroll']:
    out = out.replace('@@T_%s@@' % name, str(tix(name)))
for name in ['iScale', 'iItemLimit', 'iOffsetX', 'iOffsetY', 'iAlphaNormal', 'iAlphaEmpty', 'iSearchHoldMs', 'iHLCrosshairMs',
             'iHLScanHoldMs', 'iHLScanRadius', 'iHLScanMax', 'iHLCorpseMaxDist', 'iHLFillPercent', 'iHLCMinValue',
             'iALPickupRadius', 'iALMaxPerTick', 'iALHoldMs', 'iALTimedMinutes', 'iKeepOpenDistance']:
    out = out.replace('@@S_%s@@' % name, str(six(name)))
out = out.replace('@@NCAT@@', str(len(C))).replace('@@NTYPES@@', '30')
dst = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'papyrus', 'src', 'BetterLootingMCM.psc')
open(dst, 'w', encoding='utf-8', newline='\n').write(out)
print('BetterLootingMCM.psc gerado: %d linhas' % (out.count('\n') + 1))


# ---------------------------------------------------------------------------------------------------------------
# Tabelas para a pagina KHA-OS (betterlooting/KhaosTables.inl): os mesmos textos (EN/PT) e limites do MCM
# ---------------------------------------------------------------------------------------------------------------
def cstr(s):
    return '"%s"' % s.replace('\\', '\\\\').replace('"', '\\"')

def printf_fmt(fmt):
    # '{0} ms' -> '%d ms'; '{0}%' -> '%d%%'
    return fmt.replace('%', '%%').replace('{0}', '%d')

lines = ['// Gerado por tools/gen_mcm.py - nao editar a mao. Tabelas da pagina KHA-OS (mesmos textos e limites do MCM).', '']
lines.append('static const ToggleDef kToggles[] =\n{')
for k, en, pt in T:
    lines.append('\t{ %s, %s, %s },' % (cstr(k), cstr(en), cstr(pt)))
lines.append('};\n')
lines.append('static const SliderDef kSliders[] =\n{')
for k, en, pt, mn, mx, st, fm in S:
    lines.append('\t{ %s, %s, %s, %d, %d, %s },' % (cstr(k), cstr(en), cstr(pt), mn, mx, cstr(printf_fmt(fm))))
lines.append('};\n')
lines.append('static const KeyDef kKeys[] =\n{')
for k, m, en, pt in A:
    lines.append('\t{ %s, %s, %s, %s },' % (cstr(k), cstr(m), cstr(en), cstr(pt)))
lines.append('};\n')
lines.append('static const PadDef kPads[] =\n{')
for k, m in P:
    lines.append('\t{ %s, %s },' % (cstr(k), cstr(m)))
lines.append('};\n')
lines.append('static const PadButton kPadButtons[] =\n{')
for mask, en, pt in PADS:
    lines.append('\t{ %d, %s, %s },' % (mask, cstr(en), cstr(pt)))
lines.append('};\n')
lines.append('static const CatDef kCats[] =\n{')
for k, en, pt, ex in C:
    lines.append('\t{ %s, %s, %s, %d },' % (cstr(k), cstr(en), cstr(pt), ex))
lines.append('};\n')
inl = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'betterlooting', 'KhaosTables.inl')
open(inl, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines))
print('KhaosTables.inl gerado')
