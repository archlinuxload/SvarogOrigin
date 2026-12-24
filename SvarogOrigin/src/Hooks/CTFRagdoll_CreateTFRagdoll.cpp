#include "../SDK/SDK.h"

MAKE_SIGNATURE(CTFRagdoll_CreateTFRagdoll, "client.dll", "48 89 4C 24 ? 55 53 56 57 48 8D AC 24 ? ? ? ? B8 ? ? ? ? E8 ? ? ? ? 48 2B E0 8B 91", 0x0);

MAKE_HOOK(CTFRagdoll_CreateTFRagdoll, S::CTFRagdoll_CreateTFRagdoll(), void,
	void* rcx)
{
	DEBUG_RETURN(CTFRagdoll_CreateTFRagdoll, rcx);

	if (Vars::Visuals::Removals::Ragdolls.Value)
		return;

	CALL_ORIGINAL(rcx);
}