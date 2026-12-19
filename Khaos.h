#pragma once

// Pagina de definicoes do Better Looting no KHA-OS (edicao KHA-OS, compilada com BL_KHAOS).
// O KHA-OS e um menu central de plugins para o Skyrim LE: cada plugin exporta as funcoes KHAOS_* e desenha a sua
// propria pagina com o seu Dear ImGui (D3D9). Aqui nao ha MCM nem Papyrus: tudo grava nos ficheiros INI.
namespace Khaos
{
	// prepara o bloqueio da pagina (chamar uma vez, ao carregar o plugin)
	void Init();

	// liberta o ImGui (chamado quando o KHA-OS deixa de hospedar o plugin)
	void Shutdown();
}
