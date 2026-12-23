#include "../SDK/SDK.h"

#include "../SDK/Definitions/Misc/TraceInfo.h"

#include <cstddef>
#include <utility>

MAKE_SIGNATURE(CM_TraceToDispTree_True, "engine.dll", "48 8B C4 48 89 58 ? 48 89 70 ? 57 48 81 EC ? ? ? ? F3 0F 10 01", 0x0);
MAKE_SIGNATURE(CM_TraceToDispTree_False, "engine.dll", "48 8B C4 48 89 58 ? 48 89 70 ? 57 48 83 EC ? F3 0F 10 01", 0x0);
MAKE_SIGNATURE(IntersectRayWithTriangle, "engine.dll", "48 8B C4 48 81 EC ? ? ? ? 80 BC 24", 0x0);
MAKE_SIGNATURE(CDispCollTree_SweepAABBTriIntersect, "engine.dll", "48 8B C4 48 89 70 ? 48 89 78 ? 55 41 56 41 57 48 8D 68", 0x0);
MAKE_SIGNATURE(CDispCollTree_EdgeCrossAxis_0, "engine.dll", "48 83 EC ? B8 ? ? ? ? 4C 8B D1 66 44 3B C0 75 ? B0 ? 48 83 C4 ? C3 48 8B 89 ? ? ? ? F3 0F 10 0D ? ? ? ? 0F 29 74 24 ? 0F 29 7C 24 ? 41 0F B7 C0 66 45 85 C0 79 ? 25 ? ? ? ? 48 8D 04 40 F3 0F 10 3C 81", 0x0);

#define DISPCOLL_DIST_EPSILON 0.03125f

static_assert(sizeof(CDispCollTri) == 24);
static_assert(offsetof(CDispCollTri, m_vecNormal) == 8);

static thread_local bool s_bTwoSided = false;
static thread_local CDispCollTri* s_pFlippedTri = nullptr;

MAKE_HOOK(CM_TraceToDispTree_True, S::CM_TraceToDispTree_True(), void,
	TraceInfo_t* pTraceInfo, CDispCollTree* pDispTree, float startFrac, float endFrac)
{
	DEBUG_RETURN(CM_TraceToDispTree_True, pTraceInfo, pDispTree, startFrac, endFrac);

	const bool bPrevious = std::exchange(s_bTwoSided, (pTraceInfo->m_contents & CONTENTS_DISPSOLID) != 0);
	CALL_ORIGINAL(pTraceInfo, pDispTree, startFrac, endFrac);
	s_bTwoSided = bPrevious;
}

MAKE_HOOK(CM_TraceToDispTree_False, S::CM_TraceToDispTree_False(), void,
	TraceInfo_t* pTraceInfo, CDispCollTree* pDispTree, float startFrac, float endFrac)
{
	DEBUG_RETURN(CM_TraceToDispTree_False, pTraceInfo, pDispTree, startFrac, endFrac);

	const bool bPrevious = std::exchange(s_bTwoSided, (pTraceInfo->m_contents & CONTENTS_DISPSOLID) != 0);
	CALL_ORIGINAL(pTraceInfo, pDispTree, startFrac, endFrac);
	s_bTwoSided = bPrevious;
}

MAKE_HOOK(IntersectRayWithTriangle, S::IntersectRayWithTriangle(), float,
	const Ray_t& ray, const Vector& v1, const Vector& v2, const Vector& v3, bool oneSided)
{
	DEBUG_RETURN(IntersectRayWithTriangle, ray, v1, v2, v3, oneSided);

	if (s_bTwoSided)
		oneSided = false;

	return CALL_ORIGINAL(ray, v1, v2, v3, oneSided);
}

MAKE_HOOK(CDispCollTree_SweepAABBTriIntersect, S::CDispCollTree_SweepAABBTriIntersect(), void,
	void* rcx, const Ray_t& ray, const Vector& rayDir, int iTri, CDispCollTri* pTri, CBaseTrace* pTrace)
{
	DEBUG_RETURN(CDispCollTree_SweepAABBTriIntersect, rcx, ray, rayDir, iTri, pTri, pTrace);

	if (!s_bTwoSided || !(pTri->m_vecNormal.Dot(ray.m_Delta) > DISPCOLL_DIST_EPSILON))
	{
		CALL_ORIGINAL(rcx, ray, rayDir, iTri, pTri, pTrace);
		return;
	}

	// Flip a stack copy so nested/parallel sweeps never observe a mutated collision tree.
	CDispCollTri tTri = *pTri;
	tTri.m_vecNormal = -tTri.m_vecNormal;
	auto* pPrevious = std::exchange(s_pFlippedTri, &tTri);
	CALL_ORIGINAL(rcx, ray, rayDir, iTri, &tTri, pTrace);
	s_pFlippedTri = pPrevious;
}

MAKE_HOOK(CDispCollTree_EdgeCrossAxis_0, S::CDispCollTree_EdgeCrossAxis_0(), bool,
	void* rcx, const Ray_t& ray, unsigned short iPlane, CDispCollHelper* pHelper)
{
	DEBUG_RETURN(CDispCollTree_EdgeCrossAxis_0, rcx, ray, iPlane, pHelper);

	if (auto* pTri = std::exchange(s_pFlippedTri, nullptr))
		pTri->m_vecNormal = -pTri->m_vecNormal;

	return CALL_ORIGINAL(rcx, ray, iPlane, pHelper);
}
