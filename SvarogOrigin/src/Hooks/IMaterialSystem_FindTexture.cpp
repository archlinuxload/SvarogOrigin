#include "../SDK/SDK.h"
#include <algorithm>
#include <format>
#include <string>
#include <unordered_map>
#include <vector>

namespace ViewmodelTextureOverride
{
	enum class Mode : uint32_t { None = 0, Pure, Flat, Grid, GridFlat };

	static Mode GetMode(const std::string& sValue)
	{
		switch (FNV1A::Hash32(sValue.c_str()))
		{
		case FNV1A::Hash32Const("Pure"): return Mode::Pure;
		case FNV1A::Hash32Const("Flat"): return Mode::Flat;
		case FNV1A::Hash32Const("Grid"): return Mode::Grid;
		case FNV1A::Hash32Const("Grid + Flat"): return Mode::GridFlat;
		default: return Mode::None;
		}
	}

	static ITexture* GetTexture(Mode eMode, int iGrid, Color_t tBase)
	{
		static constexpr int iSize = 128;
		static std::unordered_map<uint32_t, ITexture*> s_mCache = {};

		const uint32_t uKey = FNV1A::Hash32(std::format("{}|{}|{}|{}|{}", int(eMode), iGrid, tBase.r, tBase.g, tBase.b).c_str());
		if (const auto it = s_mCache.find(uKey); it != s_mCache.end())
			return it->second;

		if (s_mCache.size() >= 48)
		{
			const auto itOld = s_mCache.begin();
			if (itOld->second)
			{
				itOld->second->DecrementReferenceCount();
				itOld->second->DeleteIfUnreferenced();
			}
			s_mCache.erase(itOld);
		}

		std::vector<byte> vBits(iSize * iSize * 4);
		const int iStep = std::max(4, iGrid);

		Color_t tFlat = {
			byte(std::clamp(int(tBase.r * 0.82f + 36.f), 36, 235)),
			byte(std::clamp(int(tBase.g * 0.82f + 36.f), 36, 235)),
			byte(std::clamp(int(tBase.b * 0.82f + 36.f), 36, 235)),
			255
		};

		for (int y = 0; y < iSize; y++)
		{
			for (int x = 0; x < iSize; x++)
			{
				Color_t tPixel = { 235, 236, 240, 255 };
				switch (eMode)
				{
				case Mode::Pure:
					tPixel = { 236, 237, 241, 255 };
					break;
				case Mode::Flat:
					tPixel = tFlat;
					break;
				case Mode::Grid:
					tPixel = { 30, 33, 40, 255 };
					if (x % iStep == 0 || y % iStep == 0 || x == iSize - 1 || y == iSize - 1)
						tPixel = { 186, 194, 208, 255 };
					break;
				case Mode::GridFlat:
					tPixel = tFlat;
					if (x % iStep == 0 || y % iStep == 0 || x == iSize - 1 || y == iSize - 1)
					{
						tPixel = {
							byte(tFlat.r * 0.45f + 20.f),
							byte(tFlat.g * 0.45f + 22.f),
							byte(tFlat.b * 0.45f + 28.f),
							255
						};
					}
					break;
				default: break;
				}

				const size_t uOffset = (size_t(y) * iSize + x) * 4;
				vBits[uOffset + 0] = tPixel.r;
				vBits[uOffset + 1] = tPixel.g;
				vBits[uOffset + 2] = tPixel.b;
				vBits[uOffset + 3] = 255;
			}
		}

		ITexture* pTexture = I::MaterialSystem->CreateTextureFromBits(iSize, iSize, 1, IMAGE_FORMAT_RGBA8888, int(vBits.size()), vBits.data());
		if (pTexture)
			s_mCache[uKey] = pTexture;
		return pTexture;
	}

	static bool IsIgnoredName(std::string_view sLower)
	{
		static constexpr const char* aIgnored[] = {
			"normal", "bumpmap", "_n.", "_n_", "specular", "_spec", "mask", "selfillum",
			"emissive", "detail", "ambientocc", "scope", "reticle", "crosshair", "muzzle",
			"flash", "glow", "particle", "hud", "vgui", "logo", "decal", "envmap", "cubemap"
		};
		for (const char* sToken : aIgnored)
		{
			if (sLower.find(sToken) != std::string_view::npos)
				return true;
		}
		return false;
	}
}

MAKE_HOOK(IMaterialSystem_FindTexture, U::Memory.GetVirtual(I::MaterialSystem, 79), ITexture*,
	void* rcx, char const* pTextureName, const char* pTextureGroupName, bool complain, int nAdditionalCreationFlags)
{
	DEBUG_RETURN(IMaterialSystem_FindTexture, rcx, pTextureName, pTextureGroupName, complain, nAdditionalCreationFlags);

	auto pReturn = CALL_ORIGINAL(rcx, pTextureName, pTextureGroupName, complain, nAdditionalCreationFlags);

	/* existing world texture flattening */
	{
		auto uHash = FNV1A::Hash32(Vars::Visuals::World::WorldTexture.Value.c_str());
		if (uHash == FNV1A::Hash32Const("Flat"))
		{
			if (pReturn && !pReturn->IsTranslucent() && pTextureName && pTextureGroupName)
			{
				if (std::string_view(pTextureGroupName).starts_with(TEXTURE_GROUP_WORLD))
				{
					Vec3 vColor; pReturn->GetLowResColorSample(0.5f, 0.5f, &vColor.x);
					Color_t tColor = { byte(vColor.x * 255), byte(vColor.y * 255), byte(vColor.z * 255), 255 };
					pReturn = I::MaterialSystem->CreateTextureFromBits(1, 1, 1, IMAGE_FORMAT_RGBA8888, 4, &tColor.r);
				}
			}
		}
	}

	/* viewmodel weapon / hands textures */
	const auto eWeapon = ViewmodelTextureOverride::GetMode(Vars::Visuals::Viewmodel::WeaponTexture.Value);
	const auto eHand = ViewmodelTextureOverride::GetMode(Vars::Visuals::Viewmodel::HandTexture.Value);
	if (eWeapon == ViewmodelTextureOverride::Mode::None && eHand == ViewmodelTextureOverride::Mode::None)
		return pReturn;
	if (!pReturn || pReturn->IsTranslucent() || !pTextureName || !pTextureGroupName)
		return pReturn;

	std::string_view sGroup = pTextureGroupName;
	if (!sGroup.starts_with(TEXTURE_GROUP_VIEW_MODEL) && !sGroup.starts_with(TEXTURE_GROUP_MODEL))
		return pReturn;

	std::string sLower = pTextureName;
	std::transform(sLower.begin(), sLower.end(), sLower.begin(), [](unsigned char c) { return char(std::tolower(c)); });
	if (ViewmodelTextureOverride::IsIgnoredName(sLower))
		return pReturn;

	const bool bHands = sLower.find("c_arms") != std::string::npos
		|| sLower.find("arms") != std::string::npos
		|| sLower.find("hand") != std::string::npos
		|| sLower.find("sleeve") != std::string::npos
		|| sLower.find("glove") != std::string::npos
		|| sLower.starts_with("models/player/shared/");
	const bool bWeapon = sLower.starts_with("models/weapons/c_models/")
		|| sLower.starts_with("models/weapons/v_models/")
		|| sLower.find("viewmodel") != std::string::npos;
	if (!bHands && !bWeapon)
		return pReturn;

	const auto eMode = bHands ? eHand : eWeapon;
	if (eMode == ViewmodelTextureOverride::Mode::None)
		return pReturn;

	Vec3 vColor = {}; pReturn->GetLowResColorSample(0.5f, 0.5f, &vColor.x);
	const Color_t tBase = {
		byte(std::clamp(vColor.x, 0.f, 1.f) * 255),
		byte(std::clamp(vColor.y, 0.f, 1.f) * 255),
		byte(std::clamp(vColor.z, 0.f, 1.f) * 255),
		255
	};
	const int iGrid = int(std::clamp(Vars::Visuals::Viewmodel::TextureGridScale.Value, 8.f, 48.f));
	if (ITexture* pOverride = ViewmodelTextureOverride::GetTexture(eMode, iGrid, tBase))
		return pOverride;

	return pReturn;
}
