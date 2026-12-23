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
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>
#pragma comment(lib, "winmm.lib")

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
	enum class SoundEnum : intptr_t { Load, MenuOpen, MenuClose };

	static void PlayChime(SoundEnum eSound)
	{
		static constexpr int iSampleRate = 44100;
		static constexpr double dPi = 3.14159265358979323846;

		static constexpr Note_t aLoadNotes[] = {
			{ 523.25f, 0.00f, 0.14f }, // C5
			{ 659.25f, 0.11f, 0.14f }, // E5
			{ 783.99f, 0.22f, 0.16f }, // G5
			{ 1046.50f, 0.36f, 0.40f } // C6
		};
		static constexpr Note_t aOpenNotes[] = {
			{ 783.99f, 0.00f, 0.13f }, // G5
			{ 1174.66f, 0.10f, 0.22f } // D6
		};
		static constexpr Note_t aCloseNotes[] = {
			{ 587.33f, 0.00f, 0.13f }, // D5
			{ 392.00f, 0.10f, 0.22f } // G4
		};

		const Note_t* pNotes = aLoadNotes;
		size_t uNoteCount = sizeof(aLoadNotes) / sizeof(aLoadNotes[0]);
		float flLength = 0.80f, flGain = 0.22f;

		switch (eSound)
		{
		case SoundEnum::MenuOpen:
			pNotes = aOpenNotes, uNoteCount = sizeof(aOpenNotes) / sizeof(aOpenNotes[0]), flLength = 0.36f, flGain = 0.20f;
			break;
		case SoundEnum::MenuClose:
			pNotes = aCloseNotes, uNoteCount = sizeof(aCloseNotes) / sizeof(aCloseNotes[0]), flLength = 0.36f, flGain = 0.20f;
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
				double dEnv = std::min(1.0, dLocal / 0.008) * std::exp(-5.5 * dLocal / tNote.flDuration);
				double dPhase = 2.0 * dPi * tNote.flFreq * dLocal;
				dSample += dEnv * (std::sin(dPhase) + 0.35 * std::sin(dPhase * 2.0) + 0.12 * std::sin(dPhase * 3.0));
			}
			dSample *= flGain;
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

	G::Unload = true;
	m_bFailed2 = !U::Hooks.Unload() || m_bFailed2;
	U::BytePatches.Unload();
	H::Events.Unload();

	F::Menu.SetOpen(false, false);
	H::ConVars.FindVar("cl_wpn_sway_interp")->SetValue(0.f);
	H::ConVars.FindVar("cl_wpn_sway_scale")->SetValue(0.f);
	F::Visuals.RestoreWorldModulation();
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