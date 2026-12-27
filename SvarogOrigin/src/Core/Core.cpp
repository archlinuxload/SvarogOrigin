#include "Core.h"

#include "../SDK/SDK.h"
#include "../BytePatches/BytePatches.h"
#include "../Features/Configs/Configs.h"
#include "../Features/ImGui/Menu/Menu.h"
#include "../Features/EnginePrediction/EnginePrediction.h"
#include "../Features/Visuals/Materials/Materials.h"
#include "../Features/Visuals/Visuals.h"
#include "../Features/Spectate/Spectate.h"
#include "../SDK/Events/Events.h"
#include <Psapi.h>
#include <mmsystem.h>
#include <winhttp.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <ctime>
#include <cctype>
#include <cstdlib>
#include <utility>
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "winhttp.lib")

static inline std::string GetProcessName(DWORD dwProcessID)
{
	HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, dwProcessID);
	if (!hProcess)
		return "";

	if (char buffer[MAX_PATH]; GetModuleBaseName(hProcess, nullptr, buffer, sizeof(buffer) / sizeof(char)))
	{
		CloseHandle(hProcess);
		return buffer;
	}

	CloseHandle(hProcess);
	return "";
}

static inline bool CheckDXLevel()
{
	auto mat_dxlevel = H::ConVars.FindVar("mat_dxlevel");
	if (mat_dxlevel->GetInt() < 90)
	{
		/*
		const char* sMessage = "You are running with graphics options that SvarogOrigin does not support. -dxlevel must be at least 90.";
		U::Core.AppendFailText(sMessage);
		SDK::Output("SvarogOrigin", sMessage, ERROR_COLOR, OUTPUT_CONSOLE | OUTPUT_MENU | OUTPUT_DEBUG);
		return false;
		*/

		const char* sMessage = "You are running with graphics options that SvarogOrigin does not support. It is recommended for -dxlevel to be at least 90.";
		SDK::Output("SvarogOrigin", sMessage, WARNING_COLOR, OUTPUT_CONSOLE | OUTPUT_TOAST | OUTPUT_MENU | OUTPUT_DEBUG, ICON_MD_WARNING);
	}

	return true;
}

void CCore::AppendFailText(const char* sMessage)
{
	if (m_ssFailStream.str().empty())
	{
		m_ssFailStream << "Built @ " __DATE__ ", " __TIME__ ", " __CONFIGURATION__ "\n";
		m_ssFailStream << std::format("Time @ {}, {}\n", SDK::GetDate(), SDK::GetTime());
		m_ssFailStream << "\n";
	}

	m_ssFailStream << std::format("{}\n", sMessage);
	OutputDebugStringA(std::format("{}\n", sMessage).c_str());
}

void CCore::LogFailText()
{
	try
	{
		std::ofstream file;
		file.open(F::Configs.m_sConfigPath + "fail_log.txt", std::ios_base::app);
		file << m_ssFailStream.str() + "\n\n\n";
		file.close();

		m_ssFailStream << "\n";
		m_ssFailStream << "Ctrl + C to copy. \n";
		m_ssFailStream << "Logged to SvarogOrigin\\fail_log.txt. ";
	}
	catch (...) {}

	SDK::Output("Failed to load", m_ssFailStream.str().c_str(), {}, OUTPUT_DEBUG, nullptr, MB_OK | MB_ICONERROR);
}

namespace SvarogAudio
{
	struct Note_t { float flFreq, flStart, flDuration; };
	enum class SoundEnum : intptr_t { Load, MenuOpen, MenuClose, Click, Hit, Kill, Lock };

	/* soft, low-register mallet tones instead of high-pitched beeps */
	static void PlayChime(SoundEnum eSound)
	{
		static constexpr int iSampleRate = 44100;
		static constexpr double dPi = 3.14159265358979323846;

		static constexpr Note_t aLoadNotes[] = {
			{ 220.00f, 0.00f, 0.36f }, // A3
			{ 277.18f, 0.12f, 0.36f }, // C#4
			{ 329.63f, 0.24f, 0.38f }, // E4
			{ 440.00f, 0.38f, 0.62f }  // A4
		};
		static constexpr Note_t aOpenNotes[] = {
			{ 293.66f, 0.00f, 0.24f }, // D4
			{ 369.99f, 0.11f, 0.34f }  // F#4
		};
		static constexpr Note_t aCloseNotes[] = {
			{ 369.99f, 0.00f, 0.24f }, // F#4
			{ 293.66f, 0.11f, 0.34f }  // D4
		};
		static constexpr Note_t aClickNotes[] = {
			{ 261.63f, 0.00f, 0.065f } // C4, very soft tap
		};
		static constexpr Note_t aHitNotes[] = {
			{ 196.00f, 0.00f, 0.085f } // G3, muted wooden tick
		};
		static constexpr Note_t aKillNotes[] = {
			{ 261.63f, 0.00f, 0.18f }, // C4
			{ 329.63f, 0.09f, 0.30f }  // E4
		};
		static constexpr Note_t aLockNotes[] = {
			{ 329.63f, 0.00f, 0.14f }, // E4
			{ 440.00f, 0.08f, 0.22f }  // A4
		};

		const float flVolume = std::clamp(Vars::Menu::Theme::SoundVolume.Value / 100.f, 0.f, 1.f);
		if (flVolume <= 0.f)
			return;

		const Note_t* pNotes = aLoadNotes;
		size_t uNoteCount = sizeof(aLoadNotes) / sizeof(aLoadNotes[0]);
		float flLength = 1.05f, flGain = 0.20f;

		switch (eSound)
		{
		case SoundEnum::MenuOpen:
			pNotes = aOpenNotes, uNoteCount = sizeof(aOpenNotes) / sizeof(aOpenNotes[0]), flLength = 0.50f, flGain = 0.17f;
			break;
		case SoundEnum::MenuClose:
			pNotes = aCloseNotes, uNoteCount = sizeof(aCloseNotes) / sizeof(aCloseNotes[0]), flLength = 0.50f, flGain = 0.17f;
			break;
		case SoundEnum::Click:
			pNotes = aClickNotes, uNoteCount = sizeof(aClickNotes) / sizeof(aClickNotes[0]), flLength = 0.075f, flGain = 0.065f;
			break;
		case SoundEnum::Hit:
			pNotes = aHitNotes, uNoteCount = sizeof(aHitNotes) / sizeof(aHitNotes[0]), flLength = 0.095f, flGain = 0.10f;
			break;
		case SoundEnum::Kill:
			pNotes = aKillNotes, uNoteCount = sizeof(aKillNotes) / sizeof(aKillNotes[0]), flLength = 0.44f, flGain = 0.15f;
			break;
		case SoundEnum::Lock:
			pNotes = aLockNotes, uNoteCount = sizeof(aLockNotes) / sizeof(aLockNotes[0]), flLength = 0.34f, flGain = 0.13f;
			break;
		default: break;
		}

		const int iSamples = int(iSampleRate * flLength);
		const int iDataSize = iSamples * 2;
		std::vector<byte> vWav(44 + iDataSize, 0);
		auto write32 = [&](int iOffset, uint32_t uValue) { std::memcpy(vWav.data() + iOffset, &uValue, 4); };
		auto write16 = [&](int iOffset, uint16_t uValue) { std::memcpy(vWav.data() + iOffset, &uValue, 2); };

		std::memcpy(vWav.data(), "RIFF", 4);
		write32(4, 36 + iDataSize);
		std::memcpy(vWav.data() + 8, "WAVEfmt ", 8);
		write32(16, 16);
		write16(20, 1);
		write16(22, 1);
		write32(24, iSampleRate);
		write32(28, iSampleRate * 2);
		write16(32, 2);
		write16(34, 16);
		std::memcpy(vWav.data() + 36, "data", 4);
		write32(40, iDataSize);

		for (int i = 0; i < iSamples; i++)
		{
			double dTime = double(i) / iSampleRate;
			double dSample = 0.0;
			for (size_t uNote = 0; uNote < uNoteCount; uNote++)
			{
				const auto& tNote = pNotes[uNote];
				if (dTime < tNote.flStart || dTime >= tNote.flStart + tNote.flDuration)
					continue;
				double dLocal = dTime - tNote.flStart;
				double dAttack = std::min(1.0, dLocal / 0.018);
				double dRelease = std::min(1.0, (tNote.flDuration - dLocal) / 0.030);
				double dEnv = dAttack * dRelease * std::exp(-3.2 * dLocal / tNote.flDuration);
				double dPhase = 2.0 * dPi * tNote.flFreq * dLocal;
				dSample += dEnv * (std::sin(dPhase) + 0.12 * std::sin(dPhase * 2.0) + 0.03 * std::sin(dPhase * 3.0));
			}
			dSample *= flGain * flVolume;
			int16_t sSample = int16_t(std::clamp(dSample, -1.0, 1.0) * 32767.0);
			std::memcpy(vWav.data() + 44 + i * 2, &sSample, 2);
		}

		PlaySoundW(reinterpret_cast<LPCWSTR>(vWav.data()), nullptr, SND_MEMORY | SND_NODEFAULT | SND_SYNC);
	}

	static DWORD WINAPI SoundThread(LPVOID pParam)
	{
		PlayChime(static_cast<SoundEnum>(reinterpret_cast<intptr_t>(pParam)));
		return 0;
	}

	static void PlayAsync(SoundEnum eSound)
	{
		HANDLE hThread = CreateThread(nullptr, 0, SoundThread, reinterpret_cast<LPVOID>(static_cast<intptr_t>(eSound)), 0, nullptr);
		if (hThread)
			CloseHandle(hThread);
	}

	void PlayLoad()
	{
		PlayAsync(SoundEnum::Load);
	}

	void PlayMenu(bool bOpen)
	{
		PlayAsync(bOpen ? SoundEnum::MenuOpen : SoundEnum::MenuClose);
	}

	void PlayClick()
	{
		static ULONGLONG uLastClick = 0;
		const ULONGLONG uNow = GetTickCount64();
		if (uNow - uLastClick < 45)
			return;
		uLastClick = uNow;
		PlayAsync(SoundEnum::Click);
	}

	void PlayHit()
	{
		PlayAsync(SoundEnum::Hit);
	}

	void PlayKill()
	{
		PlayAsync(SoundEnum::Kill);
	}

	void PlayLock()
	{
		PlayAsync(SoundEnum::Lock);
	}
}

namespace SvarogUser
{
	static std::mutex s_Mutex;
	static std::string s_SteamName = "Unknown";
	static std::string s_SteamID = "";
	static std::string s_AccountAge = "Checking...";
	static HANDLE s_hAgeThread = nullptr;

	static int MonthFromName(const std::string& sMonth)
	{
		if (sMonth.size() < 3)
			return -1;

		std::string sKey = sMonth.substr(0, 3);
		for (auto& c : sKey)
			c = char(std::tolower(static_cast<unsigned char>(c)));

		static constexpr const char* aMonths[] = { "jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec" };
		for (int i = 0; i < 12; i++)
		{
			if (sKey == aMonths[i])
				return i;
		}
		return -1;
	}

	static std::string FormatAccountAge(const std::string& sDate)
	{
		const size_t uSpace = sDate.find(' ');
		const size_t uComma = sDate.find(',');
		if (uSpace == std::string::npos || uComma == std::string::npos || uComma <= uSpace)
			return "Unknown";

		const int iMonth = MonthFromName(sDate.substr(0, uSpace));
		const int iDay = std::atoi(sDate.c_str() + uSpace + 1);
		const int iYear = std::atoi(sDate.c_str() + uComma + 1);
		if (iMonth < 0 || iDay < 1 || iDay > 31 || iYear < 2003 || iYear > 2100)
			return "Unknown";

		std::tm tJoined = {};
		tJoined.tm_year = iYear - 1900;
		tJoined.tm_mon = iMonth;
		tJoined.tm_mday = iDay;
		tJoined.tm_hour = 12;
		const std::time_t tJoinedTime = _mkgmtime(&tJoined);
		const std::time_t tNow = std::time(nullptr);
		if (tJoinedTime <= 0 || tNow <= tJoinedTime)
			return "Unknown";

		std::tm tNowTm = {};
		gmtime_s(&tNowTm, &tNow);
		int iYears = tNowTm.tm_year - tJoined.tm_year;
		int iMonths = tNowTm.tm_mon - tJoined.tm_mon;
		if (tNowTm.tm_mday < tJoined.tm_mday)
			iMonths--;
		if (iMonths < 0)
			iYears--, iMonths += 12;
		if (iYears < 0)
			return "Unknown";
		if (iYears == 0 && iMonths == 0)
			return "Less than a month";

		std::string sOut;
		if (iYears > 0)
			sOut += std::format("{} year{}", iYears, iYears == 1 ? "" : "s");
		if (iMonths > 0)
		{
			if (!sOut.empty())
				sOut += " ";
			sOut += std::format("{} month{}", iMonths, iMonths == 1 ? "" : "s");
		}
		return sOut;
	}

	static DWORD WINAPI FetchAccountAgeThread(LPVOID)
	{
		std::string sSteamID;
		{
			std::lock_guard tLock(s_Mutex);
			sSteamID = s_SteamID;
		}

		std::string sResult = "Unavailable";
		if (!sSteamID.empty())
		{
			const std::wstring sPath = L"/profiles/" + std::wstring(sSteamID.begin(), sSteamID.end()) + L"/?xml=1";
			HINTERNET hSession = WinHttpOpen(L"SvarogOrigin/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
			if (hSession)
			{
				WinHttpSetTimeouts(hSession, 1500, 1500, 1500, 1500);
				HINTERNET hConnect = WinHttpConnect(hSession, L"steamcommunity.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
				if (hConnect)
				{
					HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", sPath.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
					if (hRequest)
					{
						if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
							&& WinHttpReceiveResponse(hRequest, nullptr))
						{
							DWORD dwStatus = 0, dwStatusSize = sizeof(dwStatus);
							if (WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &dwStatus, &dwStatusSize, WINHTTP_NO_HEADER_INDEX)
								&& dwStatus == 200)
							{
								std::string sBody;
								DWORD dwAvailable = 0;
								while (WinHttpQueryDataAvailable(hRequest, &dwAvailable) && dwAvailable > 0 && sBody.size() < 65536)
								{
									std::string sChunk(dwAvailable, '\0');
									DWORD dwRead = 0;
									if (!WinHttpReadData(hRequest, sChunk.data(), dwAvailable, &dwRead) || !dwRead)
										break;
									sBody.append(sChunk.data(), dwRead);
								}

								sResult = "Hidden";
								if (const size_t uStart = sBody.find("<memberSince>"); uStart != std::string::npos)
								{
									const size_t uBegin = uStart + std::strlen("<memberSince>");
									if (const size_t uEnd = sBody.find("</memberSince>", uBegin); uEnd != std::string::npos)
									{
										std::string sDate = sBody.substr(uBegin, uEnd - uBegin);
										if (const size_t uCData = sDate.find("<![CDATA["); uCData != std::string::npos)
											sDate.erase(uCData, std::strlen("<![CDATA["));
										if (const size_t uCData = sDate.find("]]>"); uCData != std::string::npos)
											sDate.erase(uCData, std::strlen("]]>"));
										if (!sDate.empty())
											sResult = FormatAccountAge(sDate);
									}
								}
							}
						}
						WinHttpCloseHandle(hRequest);
					}
					WinHttpCloseHandle(hConnect);
				}
				WinHttpCloseHandle(hSession);
			}
		}

		{
			std::lock_guard tLock(s_Mutex);
			s_AccountAge = sResult;
		}
		return 0;
	}

	void Initialize()
	{
		std::lock_guard tLock(s_Mutex);
		if (s_hAgeThread)
			return;

		std::string sName = "Unknown";
		std::string sID;
		if (I::SteamFriends)
		{
			if (const char* pName = I::SteamFriends->GetPersonaName(); pName && *pName)
				sName = pName;
		}
		if (I::SteamUser)
		{
			const CSteamID tID = I::SteamUser->GetSteamID();
			if (const uint64_t uID = tID.ConvertToUint64(); uID)
				sID = std::to_string(uID);
		}

		s_SteamName = std::move(sName);
		s_SteamID = std::move(sID);
		s_AccountAge = s_SteamID.empty() ? "Unavailable" : "Checking...";
		if (!s_SteamID.empty())
			s_hAgeThread = CreateThread(nullptr, 0, FetchAccountAgeThread, nullptr, 0, nullptr);
	}

	void Shutdown()
	{
		HANDLE hThread = nullptr;
		{
			std::lock_guard tLock(s_Mutex);
			hThread = s_hAgeThread;
			s_hAgeThread = nullptr;
		}
		if (hThread)
		{
			WaitForSingleObject(hThread, 4000);
			CloseHandle(hThread);
		}
	}

	std::string GetName()
	{
		std::lock_guard tLock(s_Mutex);
		return s_SteamName;
	}

	std::string GetAccountAge()
	{
		std::lock_guard tLock(s_Mutex);
		return s_AccountAge;
	}

	std::string GetSteamID()
	{
		std::lock_guard tLock(s_Mutex);
		return s_SteamID;
	}

	std::string GetTimeString()
	{
		const std::time_t tNow = std::time(nullptr);
		std::tm tLocal = {};
		localtime_s(&tLocal, &tNow);
		char sBuffer[16] = {};
		std::strftime(sBuffer, sizeof(sBuffer), "%H:%M:%S", &tLocal);
		return sBuffer;
	}
}

void CCore::Load()
{
	if (m_bUnload = m_bFailed = FNV1A::Hash32(GetProcessName(GetCurrentProcessId()).c_str()) != FNV1A::Hash32Const("tf_win64.exe"))
	{
		AppendFailText("Invalid process");
		return;
	}

	float flTime = 0.f;
	while (true)
	{
		auto uSignature = U::Memory.FindSignature("client.dll", "48 8B 0D ? ? ? ? 48 8B 10 48 8B 19 48 8B C8 FF 92");
		auto uDereference = uSignature ? *reinterpret_cast<uintptr_t*>(U::Memory.RelToAbs(uSignature)) : 0;
		auto hWindow = SDK::GetTeamFortressWindow();
		if (uDereference && hWindow)
			break;

		Sleep(500), flTime += 0.5f;
		if (m_bUnload = m_bFailed = flTime >= 60.f)
		{
			AppendFailText(std::format("Failed to load in time:\n  {:#x} ({:#x})\n  {:#x}", uDereference, uSignature, uintptr_t(hWindow)).c_str());
			return;
		}
		if (m_bUnload = m_bFailed = U::KeyHandler.Down(VK_F11, true))
		{
			AppendFailText("Cancelled load");
			return;
		}
	}
	Sleep(500);

	if (m_bUnload = m_bFailed = !U::Signatures.Initialize() || !U::Interfaces.Initialize() || !CheckDXLevel())
		return;
	if (m_bUnload = m_bFailed2 = !U::Hooks.Initialize() || !U::BytePatches.Initialize() || !H::Events.Initialize())
		return;
	F::Materials.LoadMaterials();
	H::Fonts.Reload();
	F::Configs.LoadConfig(F::Configs.m_sCurrentConfig, false);
	SvarogUser::Initialize();
	SvarogAudio::PlayLoad();

	SDK::Output("SvarogOrigin", "Loaded", INFO_COLOR, OUTPUT_CONSOLE | OUTPUT_TOAST | OUTPUT_MENU | OUTPUT_DEBUG, ICON_MD_INFO);
}

void CCore::Loop()
{
	while (true)
	{
		bool bShouldUnload = U::KeyHandler.Down(VK_F11, true) && SDK::IsGameWindowInFocus() || m_bUnload;
		if (bShouldUnload)
			break;

		Sleep(15);
	}
}

void CCore::Unload()
{
	if (m_bFailed)
	{
		LogFailText();
		return;
	}

	SvarogUser::Shutdown();

	G::Unload = true;
	m_bFailed2 = !U::Hooks.Unload() || m_bFailed2;
	U::BytePatches.Unload();
	H::Events.Unload();

	F::Menu.SetOpen(false, false);
	H::ConVars.FindVar("cl_wpn_sway_interp")->SetValue(0.f);
	H::ConVars.FindVar("cl_wpn_sway_scale")->SetValue(0.f);
	F::Visuals.RestoreWorldModulation();
	F::Visuals.RestoreViewmodelFOV();
	if (auto pLocal = H::Entities.GetLocal())
	{
		if (F::Spectate.HasTarget())
		{
			F::Spectate.NetUpdateStart(pLocal);
			I::EngineClient->SetViewAngles(F::Spectate.m_vOldView);
		}
		if (I::Input->CAM_IsThirdPerson())
		{
			I::Input->CAM_ToFirstPerson();
			pLocal->ThirdPersonSwitch();
		}
	}

	Sleep(250);
	F::EnginePrediction.Unload();
	H::ConVars.Restore();
	F::Materials.UnloadMaterials();

	if (m_bFailed2)
	{
		LogFailText();
		return;
	}

	SDK::Output("SvarogOrigin", "Unloaded", INFO_COLOR, OUTPUT_CONSOLE | OUTPUT_DEBUG);
}