#include <SKSE.h>
#include <SKSE/PluginAPI.h>
#include <SKSE/DebugLog.h>
#include <SKSE/GameRTTI.h>
#include "LootMenu.h"
#include "Settings.h"
#include "Console.h"
#include "Hooks.h"
#include "Papyrus.h"
#include "Highlight.h"
#include "AutoLoot.h"
#include "BTPS.h"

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

		// funcoes nativas para o MCM
		const SKSEPapyrusInterface *papyrus = GetInterface(SKSEPapyrusInterface::Version_1);
		if (papyrus)
			papyrus->Register(&Papyrus::RegisterFunctions);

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

		if (LootMenu::Install())
		{
			Hooks::Install();
			if (Settings::bUseConsole)
				ConsoleCommand::Register();
		}
	}
} thePlugin;
