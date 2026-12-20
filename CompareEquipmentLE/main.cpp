#include <SKSE.h>
#include <SKSE/PluginAPI.h>
#include <SKSE/DebugLog.h>

#include "CEBridge.h"
#include "CEMenuLE.h"
#include "CECore.h"
#include "CEKhaos.h"

class CompareEquipmentLEPlugin : public SKSEPlugin
{
public:
	CompareEquipmentLEPlugin() {}

	virtual bool InitInstance() override
	{
		if (!Requires(kSKSEVersion_1_7_1, SKSETaskInterface::Version_2))
		{
			gLog << "ERROR: your skse version is too old." << std::endl;
			return false;
		}

		SetName("CompareEquipmentLE");
		SetVersion(2);
		return true;
	}

	virtual bool OnLoad() override
	{
		SKSEPlugin::OnLoad();
		return true;
	}

	virtual void OnModLoaded() override
	{
		CECore::LoadConfig();
		CEBridge::Init();
		CEKhaos::Init();
		if (CompareEquipmentMenuLE::Install())
			CECore::StartTicker();
	}
} thePlugin;
