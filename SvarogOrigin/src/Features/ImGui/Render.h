#pragma once
#include "../../SDK/SDK.h"
#include <ImGui/imgui_impl_dx9.h>
#include <ImGui/imgui.h>

class CRender
{
public:
	void Render(IDirect3DDevice9* pDevice);
	void Initialize(IDirect3DDevice9* pDevice);
	void Reload();

	void LoadColors();
	void LoadFonts();
	void LoadStyle();
	void DrawLoading();
	void DrawCustomCrosshair();
	void DrawHitMarker();
	void DrawDamageVignette();

	float GetRainbowPhase() const;
	ImColor RainbowColor(float flOffset = 0.f, float flAlpha = 1.f) const;
	ImU32 RainbowU32(float flOffset = 0.f, float flAlpha = 1.f) const;

	int Cursor = 2;

	// Colors
	ImColor Accent = {};
	ImColor Background0 = {};
	ImColor Background0p5 = {};
	ImColor Background1 = {};
	ImColor Background1p5 = {};
	ImColor Background1p5L = {};
	ImColor Background2 = {};
	ImColor Inactive = {};
	ImColor Active = {};

	// Fonts
	ImFont* FontSmall = nullptr;
	ImFont* FontRegular = nullptr;
	ImFont* FontBold = nullptr;
	ImFont* FontLarge = nullptr;
	ImFont* FontMono = nullptr;
	ImFont* FontTitle = nullptr;

	ImFont* IconFont = nullptr;

	bool m_bLoaded = false;
};

ADD_FEATURE(CRender, Render);