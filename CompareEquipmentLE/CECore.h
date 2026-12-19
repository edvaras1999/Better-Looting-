#pragma once

#include <SKSE.h>

namespace CECore
{
	struct Config
	{
		bool bEnabled;
		bool bUseBetterLooting;
		bool bOutOfMenuEnabled;
		bool bToggleMode;
		int  iCompareKeyVK;		// Virtual-Key (omissao 'V' = 0x56)
		int  iScale;
		int  iBgAlpha;

		Config() :
			bEnabled(true),
			bUseBetterLooting(true),
			bOutOfMenuEnabled(true),
			bToggleMode(true),
			iCompareKeyVK('V'),
			iScale(100),
			iBgAlpha(88)
		{}
	};

	extern Config g_cfg;

	void LoadConfig();
	void StartTicker();
}
