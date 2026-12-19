#include <SKSE.h>
#include <SKSE/PluginAPI.h>
#include <SKSE/DebugLog.h>
#include <SKSE/GameRTTI.h>
#include "LootMenu.h"
#include "DetailsCard.h"
#include "Settings.h"
#include "Console.h"
#include "Hooks.h"
#ifndef BL_KHAOS
#include "Papyrus.h"
#endif
#include "Highlight.h"
#include "AutoLoot.h"
#include "BTPS.h"
#ifdef BL_KHAOS
#include "Khaos.h"
#endif

//========================================================
// skse plugin
//========================================================

class QuickLootPlugin : public SKSEPlugin
{
public:
	QuickLootPlugin()
	{
	}

	virtual bool InitInstance() override
	{
		if (!Requires(kSKSEVersion_1_7_1, SKSETaskInterface::Version_2, SKSEPapyrusInterface::Version_1))
		{
			gLog << "ERROR: your skse version is too old." << std::endl;
			return false;
		}

		SetName("BetterLooting");
		SetVersion(18);

		return true;
	}

	virtual bool OnLoad() override
	{
		SKSEPlugin::OnLoad();

#ifndef BL_KHAOS
		// funcoes nativas para o MCM (a edicao KHA-OS nao tem MCM nem scripts Papyrus)
		const SKSEPapyrusInterface *papyrus = GetInterface(SKSEPapyrusInterface::Version_1);
		if (papyrus)
			papyrus->Register(&Papyrus::RegisterFunctions);
#endif

		// lista de cadaveres revistados guardada no save
		Highlight::RegisterSerialization(GetInterface(SKSESerializationInterface::Version_4));

		_MESSAGE("");

		return true;
	}

	virtual void OnModLoaded() override
	{
		Settings::Load();

		Highlight::Init();
		AutoLoot::Load();
		BTPS::Init();
#ifdef BL_KHAOS
		Khaos::Init();
#endif

		DetailsCardMenu::Install();
		if (LootMenu::Install())
		{
			Hooks::Install();
			if (Settings::bUseConsole)
				ConsoleCommand::Register();
		}
	}
} thePlugin;
