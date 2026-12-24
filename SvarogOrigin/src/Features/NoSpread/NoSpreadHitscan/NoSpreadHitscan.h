#pragma once
#include "../../../SDK/SDK.h"

class CNoSpreadHitscan
{
private:
	bool ShouldRun(CTFWeaponBase* pWeapon = nullptr);
	int GetSeed(CUserCmd* pCmd);
	float CalcMantissaStep(float flV);

	bool m_bWaitingForPlayerPerf = false;
	int m_bSynced = 0;
	double m_dRequestTime = 0.0;
	float m_flServerTime = 0.f;
	double m_dTimeDelta = 0.0;
	std::deque<double> m_vTimeDeltas = {};

public:
	void Reset();

	void AskForPlayerPerf();
	bool ParsePlayerPerf(const std::string& sMsg);

	void Run(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd);

	int m_iSeed = 0;
	float m_flMantissaStep = 0.f;
};

ADD_FEATURE(CNoSpreadHitscan, NoSpreadHitscan);