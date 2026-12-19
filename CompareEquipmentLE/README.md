# CompareEquipmentLE

Backport separado para **Skyrim Legendary Edition (TESV 1.9.32.0.8 / SKSE 1.7.3)** baseado no **Compare Equipment NG (0.3.18)**, compilado com `v140_xp` (C++11/14).

## Integração com o Better Looting (`DetailsCard`)
- **Zero dependência obrigatória**: `CEBridge.cpp` procura `BetterLootingKhaos.dll` ou `BetterLooting.dll` em tempo de execução via `GetModuleHandleA` + `GetProcAddress`.
- **Sem poluição visual**: ao abrir a comparação (`V` por omissão), `CompareEquipmentLE` chama `BL_SetCompareActive(1)`, que **esconde automaticamente o `DetailsCard`** (tanto no QuickLoot como no mundo) **sem perder** a referência do item selecionado (`s_bridgeSel`). Ao fechar, chama `BL_SetCompareActive(0)` e o `DetailsCard` regressa imediatamente.

## Reskins (`Dragonborn Reskin`)
Copia o ficheiro `CompareEquipment_assets.swf` do reskin para `Data\Interface\CompareEquipment_assets.swf`.
