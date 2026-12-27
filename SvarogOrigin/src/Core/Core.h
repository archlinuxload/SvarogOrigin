#pragma once
#include "../Utils/Macros/Macros.h"

#include <sstream>
#include <fstream>
#include <string>

#define SVAROG_VERSION "v4.2"

namespace SvarogAudio
{
	void PlayLoad();
	void PlayMenu(bool bOpen);
	void PlayClick();
	void PlayHit();
	void PlayKill();
	void PlayLock();
}

namespace SvarogUser
{
	void Initialize();
	void Shutdown();

	std::string GetName();
	std::string GetAccountAge();
	std::string GetSteamID();
	std::string GetTimeString();
}

class CCore
{
private:
	bool m_bFailed = false;
	bool m_bFailed2 = false;
	std::stringstream m_ssFailStream;

public:
	void Load();
	void Loop();
	void Unload();

	void AppendFailText(const char* sMessage);
	void LogFailText();

	bool m_bUnload = false;
};

ADD_FEATURE_CUSTOM(CCore, Core, U);