#pragma once

// Compatibilidade com o Better Third Person Selection (BTPS).
// - Enquanto a nossa janela de loot responde, esconde o widget de selecao do BTPS (senao aparecem os dois).
// - O BTPS usa a roda do rato para circular entre objetos: quando isso acontece, a roda nao seleciona o nosso menu.
// Tudo opcional: sem o BTPS instalado, nada disto faz nada. As chamadas a API do BTPS estao protegidas: se falharem,
// a integracao desliga-se sozinha.
namespace BTPS
{
	// procura o BTPS e pede a API (chamar depois de todos os plugins carregarem)
	void Init();

	bool IsPresent();

	// esconde (true) ou mostra (false) o widget de selecao do BTPS
	void SetWidgetHidden(bool a_hidden);

	// o BTPS esta a usar a roda do rato neste momento (sem modificador, ou com o modificador premido)
	bool OwnsWheel();
}
