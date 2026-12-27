#include "Render.h"

#include "../../Hooks/Direct3DDevice9.h"
#include "../../Core/Core.h"
#include <ImGui/imgui_impl_win32.h>
#include <chrono>
#include <cmath>
#include <string>
#include <algorithm>
#include <cfloat>
#include <format>
#include "Fonts/MaterialDesign/MaterialIcons.h"
#include "Fonts/MaterialDesign/IconDefinitions.h"
#include "Fonts/CascadiaMono/CascadiaMono.h"
#include "Fonts/Roboto/RobotoMedium.h"
#include "Fonts/Roboto/RobotoBlack.h"
#include "Menu/Menu.h"
#include "Menu/Components.h"
#include "../Spectate/Spectate.h"

void CRender::Render(IDirect3DDevice9* pDevice)
{
	static std::once_flag tFlag; std::call_once(tFlag, [&]
	{
		Initialize(pDevice);
	});

	LoadColors();
	{
		static float flStaticScale = Vars::Menu::Scale.Value;
		float flOldScale = flStaticScale;
		float flNewScale = flStaticScale = Vars::Menu::Scale.Value;
		if (flNewScale != flOldScale)
			Reload();
	}

	DWORD dwOldRGB; pDevice->GetRenderState(D3DRS_SRGBWRITEENABLE, &dwOldRGB);
	pDevice->SetRenderState(D3DRS_SRGBWRITEENABLE, false);
	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	F::Menu.Render();
	DrawCustomCrosshair();
	DrawHitMarker();
	DrawDamageVignette();
	DrawLoading();

	ImGui::EndFrame();
	ImGui::Render();
	ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
	pDevice->SetRenderState(D3DRS_SRGBWRITEENABLE, dwOldRGB);
}

void CRender::LoadColors()
{
	using namespace ImGui;

	Accent = Vars::Menu::Theme::Rainbow.Value ? RainbowColor() : ColorByteToFloat(Vars::Menu::Theme::Accent.Value);
	Background0 = ColorByteToFloat(Vars::Menu::Theme::Background.Value);
	Background0p5 = ColorByteToFloat(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 0.5f / 9, LerpEnum::NoAlpha));
	Background1 = ColorByteToFloat(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 1.f / 9, LerpEnum::NoAlpha));
	Background1p5 = ColorByteToFloat(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 1.5f / 9, LerpEnum::NoAlpha));
	Background1p5L = { Background1p5.Value.x * 1.1f, Background1p5.Value.y * 1.1f, Background1p5.Value.z * 1.1f, Background1p5.Value.w };
	Background2 = ColorByteToFloat(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 2.f / 9, LerpEnum::NoAlpha));
	Inactive = ColorByteToFloat(Vars::Menu::Theme::Inactive.Value);
	Active = ColorByteToFloat(Vars::Menu::Theme::Active.Value);

	ImVec4* colors = GetStyle().Colors;
	colors[ImGuiCol_Border] = Background2;
	colors[ImGuiCol_Button] = {};
	colors[ImGuiCol_ButtonHovered] = {};
	colors[ImGuiCol_ButtonActive] = {};
	colors[ImGuiCol_FrameBg] = Background1p5;
	colors[ImGuiCol_FrameBgHovered] = Background1p5L;
	colors[ImGuiCol_FrameBgActive] = Background1p5;
	colors[ImGuiCol_Header] = {};
	colors[ImGuiCol_HeaderHovered] = { Background1p5L.Value.x * 1.1f, Background1p5L.Value.y * 1.1f, Background1p5L.Value.z * 1.1f, Background1p5.Value.w }; // divd by 1.1
	colors[ImGuiCol_HeaderActive] = Background1p5;
	colors[ImGuiCol_ModalWindowDimBg] = { Background0.Value.x, Background0.Value.y, Background0.Value.z, 0.4f };
	colors[ImGuiCol_PopupBg] = Background1p5L;
	colors[ImGuiCol_ResizeGrip] = {};
	colors[ImGuiCol_ResizeGripActive] = {};
	colors[ImGuiCol_ResizeGripHovered] = {};
	colors[ImGuiCol_ScrollbarBg] = {};
	{
		ImColor tScroll = Accent;
		tScroll.Value.w = Accent.Value.w * 0.35f;
		colors[ImGuiCol_ScrollbarGrab] = tScroll;
		tScroll.Value.w = Accent.Value.w * 0.6f;
		colors[ImGuiCol_ScrollbarGrabHovered] = tScroll;
		tScroll.Value.w = Accent.Value.w * 0.9f;
		colors[ImGuiCol_ScrollbarGrabActive] = tScroll;
	}
	colors[ImGuiCol_CheckMark] = Accent;
	colors[ImGuiCol_Separator] = Background2;
	colors[ImGuiCol_TextSelectedBg] = { Accent.Value.x, Accent.Value.y, Accent.Value.z, 0.35f };
	colors[ImGuiCol_Text] = Active;
	colors[ImGuiCol_WindowBg] = {};
}

float CRender::GetRainbowPhase() const
{
	static const auto tStart = std::chrono::steady_clock::now();
	const float flSeconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - tStart).count();
	return flSeconds * Vars::Menu::Theme::RainbowSpeed.Value;
}

ImColor CRender::RainbowColor(float flOffset, float flAlpha) const
{
	if (!Vars::Menu::Theme::Rainbow.Value)
	{
		ImColor tColor = Accent;
		tColor.Value.w *= flAlpha;
		return tColor;
	}

	float flHue = std::fmod(GetRainbowPhase() + flOffset, 1.f);
	if (flHue < 0.f)
		flHue += 1.f;

	ImVec4 tRGB;
	ImGui::ColorConvertHSVtoRGB(flHue, 0.60f, 0.96f, tRGB.x, tRGB.y, tRGB.z);
	/* soften toward pastel so the spectrum feels calm instead of neon */
	tRGB.x = tRGB.x * 0.88f + 0.12f;
	tRGB.y = tRGB.y * 0.88f + 0.12f;
	tRGB.z = tRGB.z * 0.88f + 0.12f;
	tRGB.w = flAlpha;
	return ImColor(tRGB);
}

ImU32 CRender::RainbowU32(float flOffset, float flAlpha) const
{
	return RainbowColor(flOffset, flAlpha);
}

void CRender::LoadFonts()
{
	using namespace ImGui;

	auto& io = GetIO();

	if (static bool bLoaded = false; !bLoaded)
		bLoaded = true;
	else
		io.Fonts->Clear();

	ImFontConfig tFontConfig;
	tFontConfig.OversampleH = 2;
#ifndef SVAROGORIGIN_CUSTOM_FONTS
	FontSmall = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdana.ttf)", H::Draw.Scale(11), &tFontConfig);
	FontRegular = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdana.ttf)", H::Draw.Scale(13), &tFontConfig);
	FontBold = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdanab.ttf)", H::Draw.Scale(13), &tFontConfig);
	FontLarge = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdana.ttf)", H::Draw.Scale(14), &tFontConfig);
	FontMono = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\cour.ttf)", H::Draw.Scale(16), &tFontConfig); // windows mono font installed by default
	FontTitle = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdanab.ttf)", H::Draw.Scale(44), &tFontConfig);
#else
	FontSmall = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoMedium_compressed_data, RobotoMedium_compressed_size, H::Draw.Scale(12), &tFontConfig);
	FontRegular = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoMedium_compressed_data, RobotoMedium_compressed_size, H::Draw.Scale(13), &tFontConfig);
	FontBold = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoBlack_compressed_data, RobotoBlack_compressed_size, H::Draw.Scale(13), &tFontConfig);
	FontLarge = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoMedium_compressed_data, RobotoMedium_compressed_size, H::Draw.Scale(15), &tFontConfig);
	FontMono = io.Fonts->AddFontFromMemoryCompressedTTF(CascadiaMono_compressed_data, CascadiaMono_compressed_size, H::Draw.Scale(15), &tFontConfig);
	FontTitle = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoBlack_compressed_data, RobotoBlack_compressed_size, H::Draw.Scale(44), &tFontConfig);
#endif

	ImFontConfig tIconConfig;
	tIconConfig.PixelSnapH = true;
	IconFont = io.Fonts->AddFontFromMemoryCompressedTTF(MaterialIcons_compressed_data, MaterialIcons_compressed_size, H::Draw.Scale(16), &tIconConfig);

	io.Fonts->Build();
	io.ConfigDebugHighlightIdConflicts = false;
}

void CRender::LoadStyle()
{
	using namespace ImGui;

	auto& style = GetStyle();
	style.ButtonTextAlign = { 0.5f, 0.5f };
	style.CellPadding = { H::Draw.Scale(4), 0 };
	style.ChildBorderSize = 0.f;
	style.ChildRounding = H::Draw.Scale(10);
	style.FrameBorderSize = H::Draw.Scale(1);
	style.FramePadding = { 0, 0 };
	style.FrameRounding = H::Draw.Scale(8);
	style.ItemInnerSpacing = { 0, 0 };
	style.ItemSpacing = { H::Draw.Scale(8), H::Draw.Scale(8) };
	style.PopupBorderSize = 0.f;
	style.PopupRounding = H::Draw.Scale(8);
	style.ScrollbarSize = 6.f + H::Draw.Scale(4);
	style.ScrollbarRounding = H::Draw.Scale(6);
	style.WindowBorderSize = 0.f;
	style.WindowPadding = { 0, 0 };
	style.WindowRounding = H::Draw.Scale(12);
}

void CRender::DrawLoading()
{
	using namespace ImGui;
	using namespace std::chrono;

	static const auto tStart = steady_clock::now();
	constexpr float flDuration = 5.4f;
	constexpr float flFadeIn = 0.45f;
	constexpr float flFadeOut = 0.85f;

	const float flElapsed = duration<float>(steady_clock::now() - tStart).count();
	if (flElapsed >= flDuration)
		return;

	auto fEaseOutCubic = [](float flT)
	{
		flT = std::clamp(flT, 0.f, 1.f);
		const float flU = 1.f - flT;
		return 1.f - flU * flU * flU;
	};
	auto fEaseInOutCubic = [](float flT)
	{
		flT = std::clamp(flT, 0.f, 1.f);
		return flT < 0.5f ? 4.f * flT * flT * flT : 1.f - powf(-2.f * flT + 2.f, 3.f) * 0.5f;
	};

	float flBgAlpha = flElapsed < flFadeIn ? fEaseOutCubic(flElapsed / flFadeIn) : 1.f;
	if (flElapsed > flDuration - flFadeOut)
		flBgAlpha = 1.f - fEaseInOutCubic((flElapsed - (flDuration - flFadeOut)) / flFadeOut);

	auto fCol = [](float flR, float flG, float flB, float flA)
	{
		return ColorConvertFloat4ToU32(ImVec4(flR, flG, flB, std::clamp(flA, 0.f, 1.f)));
	};

	ImDrawList* pDrawList = GetForegroundDrawList();
	const ImVec2 vDisplay = GetIO().DisplaySize;
	const float flScale = std::clamp(std::min(vDisplay.x / 1920.f, vDisplay.y / 1080.f), 0.5f, 3.f);
	const float flCx = vDisplay.x * 0.5f;
	const float flCy = vDisplay.y * 0.5f;

	const ImVec4 tAccent = F::Render.Accent.Value;

	/* smooth black backdrop */
	pDrawList->AddRectFilled({ 0.f, 0.f }, vDisplay, fCol(0.016f, 0.018f, 0.024f, flBgAlpha));

	/* subtle ambient glow */
	const float flGlowY = flCy - 18.f * flScale;
	for (int i = 0; i < 10; i++)
	{
		const float flRadius = (330.f - i * 29.f) * flScale;
		const float flAlpha = (0.009f + i * 0.0022f) * flBgAlpha;
		pDrawList->AddCircleFilled({ flCx, flGlowY }, flRadius, fCol(tAccent.x, tAccent.y, tAccent.z, flAlpha), 64);
	}

	/* title: ORIGIN in Czech flag colors (white / red with blue hoist triangle) */
	const char* sTitle = !Vars::Menu::CheatTitle.Value.empty() ? Vars::Menu::CheatTitle.Value.c_str() : "SvarogOrigin";
	const char* sOrigin = "ORIGIN";
	ImFont* pTitleFont = FontTitle ? FontTitle : GetFont();
	const float flTitlePx = 52.f * flScale;
	const ImVec2 vTitleSize = pTitleFont->CalcTextSizeA(flTitlePx, FLT_MAX, 0.f, sOrigin);
	const float flTitleEntry = fEaseOutCubic((flElapsed - 0.18f) / 0.85f);
	const float flTitleAlpha = flTitleEntry * flBgAlpha;
	const float flTitleY = flCy - 142.f * flScale + (1.f - flTitleEntry) * 22.f * flScale;
	const ImVec2 vTitlePos = { flCx - vTitleSize.x * 0.5f, flTitleY };

	/* subtle shadow for depth */
	for (const ImVec2& vOffset : { ImVec2(-2.f, 2.f), ImVec2(2.f, 2.f), ImVec2(0.f, 3.f) })
		pDrawList->AddText(pTitleFont, flTitlePx, vTitlePos + vOffset * flScale, fCol(0.f, 0.f, 0.f, 0.45f * flTitleAlpha), sOrigin);

	/* blue hoist wedge */
	pDrawList->AddTriangleFilled(
		vTitlePos,
		{ vTitlePos.x + flTitlePx * 0.62f, vTitlePos.y + vTitleSize.y * 0.5f },
		{ vTitlePos.x, vTitlePos.y + vTitleSize.y },
		fCol(0.067f, 0.271f, 0.494f, flTitleAlpha));

	/* white upper half */
	pDrawList->PushClipRect({ vTitlePos.x, vTitlePos.y },
		{ vTitlePos.x + vTitleSize.x + 4.f, vTitlePos.y + vTitleSize.y * 0.5f }, true);
	pDrawList->AddText(pTitleFont, flTitlePx, vTitlePos, fCol(0.98f, 0.98f, 0.985f, flTitleAlpha), sOrigin);
	pDrawList->PopClipRect();

	/* red lower half */
	pDrawList->PushClipRect({ vTitlePos.x, vTitlePos.y + vTitleSize.y * 0.5f },
		{ vTitlePos.x + vTitleSize.x + 4.f, vTitlePos.y + vTitleSize.y + 4.f }, true);
	pDrawList->AddText(pTitleFont, flTitlePx, vTitlePos, fCol(0.843f, 0.078f, 0.102f, flTitleAlpha), sOrigin);
	pDrawList->PopClipRect();

	/* version pill above title */
	{
		ImFont* pSmallFont = FontBold ? FontBold : pTitleFont;
		const float flPx = 12.f * flScale;
		const ImVec2 vTextSize = pSmallFont->CalcTextSizeA(flPx, FLT_MAX, 0.f, SVAROG_VERSION);
		const float flPillW = vTextSize.x + 20.f * flScale;
		const float flPillH = 22.f * flScale;
		const ImVec2 vPillMin = { flCx - flPillW * 0.5f, flTitleY - 34.f * flScale };
		const ImVec2 vPillMax = { vPillMin.x + flPillW, vPillMin.y + flPillH };
		pDrawList->AddRectFilled(vPillMin, vPillMax, fCol(tAccent.x, tAccent.y, tAccent.z, 0.12f * flTitleAlpha), flPillH * 0.5f);
		pDrawList->AddRect(vPillMin, vPillMax, fCol(tAccent.x, tAccent.y, tAccent.z, 0.45f * flTitleAlpha), flPillH * 0.5f, 0, 1.f * flScale);
		pDrawList->AddText(pSmallFont, flPx, { flCx - vTextSize.x * 0.5f, vPillMin.y + (flPillH - vTextSize.y) * 0.5f }, fCol(tAccent.x, tAccent.y, tAccent.z, 0.95f * flTitleAlpha), SVAROG_VERSION);
	}

	/* accent divider under title */
	const float flLineY = flTitleY + vTitleSize.y + 10.f * flScale;
	const float flLineHalf = vTitleSize.x * 0.5f * fEaseOutCubic((flElapsed - 0.4f) / 0.85f);
	if (flLineHalf > 1.f)
	{
		const float flLineH = 2.f * flScale;
		const ImVec2 vLineMin = { flCx - flLineHalf, flLineY };
		const ImVec2 vLineMax = { flCx + flLineHalf, flLineY + flLineH };
		if (Vars::Menu::Theme::Rainbow.Value)
		{
			FRainbowBar(pDrawList, vLineMin, vLineMax, 0.9f * flTitleAlpha);
		}
		else
		{
			const ImU32 uLine = fCol(tAccent.x, tAccent.y, tAccent.z, 0.9f * flTitleAlpha);
			pDrawList->AddRectFilledMultiColor(vLineMin, vLineMax, fCol(tAccent.x, tAccent.y, tAccent.z, 0.f), uLine, uLine, fCol(tAccent.x, tAccent.y, tAccent.z, 0.f));
		}
	}

	/* emblem under title */
	const float flEmblemEntry = fEaseOutCubic((flElapsed - 0.52f) / 0.8f);
	const float flEmblemAlpha = flEmblemEntry * flBgAlpha;
	const float flEmblemSize = 68.f * flScale;
	const float flEmblemTop = flLineY + 30.f * flScale + (1.f - flEmblemEntry) * 16.f * flScale;
	ImVec2 vEmblemCenter = { flCx, flEmblemTop + flEmblemSize * 0.5f };
	{
		const ImVec2 vEmblemMin = { flCx - flEmblemSize * 0.5f, flEmblemTop };
		const ImVec2 vEmblemMax = { flCx + flEmblemSize * 0.5f, flEmblemTop + flEmblemSize };
		pDrawList->AddRectFilled(vEmblemMin, vEmblemMax, fCol(tAccent.x, tAccent.y, tAccent.z, 0.13f * flEmblemAlpha), 20.f * flScale);
		pDrawList->AddRect(vEmblemMin + ImVec2(1.f, 1.f) * flScale, vEmblemMax - ImVec2(1.f, 1.f) * flScale, fCol(tAccent.x, tAccent.y, tAccent.z, 0.55f * flEmblemAlpha), 20.f * flScale, 0, 1.5f * flScale);

		const float flSunRadius = 7.f * flScale * (1.f + 0.06f * sinf(flElapsed * 3.2f));
		const float flRotation = flElapsed * 0.55f;
		for (int i = 0; i < 8; i++)
		{
			const float flAngle = flRotation + i * (3.14159265358979323846f / 4.f);
			const ImVec2 vDir = { cosf(flAngle), sinf(flAngle) };
			const ImU32 uRay = Vars::Menu::Theme::Rainbow.Value
				? F::Render.RainbowU32(i / 8.f, 0.95f * flEmblemAlpha)
				: fCol(tAccent.x, tAccent.y, tAccent.z, 0.95f * flEmblemAlpha);
			pDrawList->AddLine(vEmblemCenter + vDir * (flSunRadius * 1.55f), vEmblemCenter + vDir * (flSunRadius * 2.35f), uRay, 2.f * flScale);
		}
		pDrawList->AddCircle(vEmblemCenter, flSunRadius * 2.6f, fCol(tAccent.x, tAccent.y, tAccent.z, 0.28f * flEmblemAlpha), 40, 1.2f * flScale);
		pDrawList->AddCircleFilled(vEmblemCenter, flSunRadius, fCol(tAccent.x, tAccent.y, tAccent.z, flEmblemAlpha), 32);
	}

	/* author */
	const float flBylineEntry = fEaseOutCubic((flElapsed - 0.78f) / 0.7f);
	const float flBylineAlpha = flBylineEntry * flBgAlpha;
	const float flBylineY = flEmblemTop + flEmblemSize + 20.f * flScale;
	{
		ImFont* pByFont = FontRegular ? FontRegular : GetFont();
		const float flPx = 17.f * flScale;
		const char* sBy = "by ";
		const char* sAuthor = "archlinuxload";
		const ImVec2 vBySize = pByFont->CalcTextSizeA(flPx, FLT_MAX, 0.f, sBy);
		const ImVec2 vAuthorSize = pByFont->CalcTextSizeA(flPx, FLT_MAX, 0.f, sAuthor);
		const float flTotalW = vBySize.x + vAuthorSize.x;
		const float flStartX = flCx - flTotalW * 0.5f;
		pDrawList->AddText(pByFont, flPx, { flStartX, flBylineY }, fCol(0.62f, 0.65f, 0.72f, flBylineAlpha), sBy);
		pDrawList->AddText(pByFont, flPx, { flStartX + vBySize.x, flBylineY }, fCol(tAccent.x, tAccent.y, tAccent.z, flBylineAlpha), sAuthor);
	}

	/* progress line */
	const float flProgressEntry = fEaseOutCubic((flElapsed - 0.65f) / 0.6f) * flBgAlpha;
	const float flBarW = 260.f * flScale;
	const float flBarH = 3.f * flScale;
	const float flBarX = flCx - flBarW * 0.5f;
	const float flBarY = flBylineY + 46.f * flScale;
	const float flProgress = fEaseInOutCubic(flElapsed / (flDuration - flFadeOut));
	{
		pDrawList->AddRectFilled({ flBarX, flBarY }, { flBarX + flBarW, flBarY + flBarH }, fCol(1.f, 1.f, 1.f, 0.08f * flProgressEntry), flBarH * 0.5f);
		const float flFillW = flBarW * flProgress;
		if (flFillW > 1.f)
		{
			if (Vars::Menu::Theme::Rainbow.Value)
			{
				FRainbowBar(pDrawList, { flBarX, flBarY }, { flBarX + flFillW, flBarY + flBarH }, 0.95f * flProgressEntry);
			}
			else
			{
				const ImU32 uLeft = fCol(tAccent.x, tAccent.y, tAccent.z, 0.35f * flProgressEntry);
				const ImU32 uRight = fCol(tAccent.x, tAccent.y, tAccent.z, 0.95f * flProgressEntry);
				pDrawList->AddRectFilledMultiColor({ flBarX, flBarY }, { flBarX + flFillW, flBarY + flBarH }, uLeft, uRight, uRight, uLeft);
			}
			pDrawList->AddCircleFilled({ flBarX + flFillW, flBarY + flBarH * 0.5f }, 3.f * flScale, fCol(0.98f, 0.86f, 0.62f, flProgressEntry), 16);
		}
	}

	/* steam user info */
	const float flInfoEntry = fEaseOutCubic((flElapsed - 0.95f) / 0.75f);
	const float flInfoAlpha = flInfoEntry * flBgAlpha;
	if (flInfoAlpha > 0.01f)
	{
		ImFont* pInfoFont = FontRegular ? FontRegular : GetFont();
		const float flPx = 14.f * flScale;
		const std::string sInfo = std::format("{} {}   ·   {}   ·   {}   ·   Steam age: {}",
			sTitle, SVAROG_VERSION, SvarogUser::GetName(), SvarogUser::GetTimeString(), SvarogUser::GetAccountAge());
		const ImVec2 vInfoSize = pInfoFont->CalcTextSizeA(flPx, FLT_MAX, 0.f, sInfo.c_str());
		const float flPillW = vInfoSize.x + 32.f * flScale;
		const float flPillH = 30.f * flScale;
		const ImVec2 vPillMin = { flCx - flPillW * 0.5f, flBarY + 24.f * flScale };
		const ImVec2 vPillMax = { vPillMin.x + flPillW, vPillMin.y + flPillH };
		pDrawList->AddRectFilled(vPillMin, vPillMax, fCol(1.f, 1.f, 1.f, 0.045f * flInfoAlpha), flPillH * 0.5f);
		pDrawList->AddRect(vPillMin, vPillMax, fCol(1.f, 1.f, 1.f, 0.07f * flInfoAlpha), flPillH * 0.5f, 0, 1.f * flScale);
		pDrawList->AddText(pInfoFont, flPx, { flCx - vInfoSize.x * 0.5f, vPillMin.y + (flPillH - vInfoSize.y) * 0.5f }, fCol(0.70f, 0.73f, 0.80f, flInfoAlpha), sInfo.c_str());
	}
}

void CRender::DrawCustomCrosshair()
{
	using namespace ImGui;

	if (!Vars::Visuals::UI::CrosshairStyle.Value || F::Menu.m_bIsOpen || SDK::CleanScreenshot() || I::EngineVGui->IsGameUIVisible())
		return;

	auto pLocal = H::Entities.GetLocal();
	if (!pLocal || !pLocal->IsAlive() || F::Spectate.HasTarget())
		return;

	ImDrawList* pDrawList = GetForegroundDrawList();
	const ImVec2 vCenter = GetIO().DisplaySize * 0.5f;
	const float flScale = H::Draw.Scale();
	const float flSize = Vars::Visuals::UI::CrosshairSize.Value * flScale;
	const float flGap = Vars::Visuals::UI::CrosshairGap.Value * flScale;
	const float flThick = std::max(1.f, Vars::Visuals::UI::CrosshairThickness.Value * flScale);
	const bool bOnTarget = G::AimTarget.m_iEntIndex
		&& std::abs(G::AimTarget.m_iTickCount - I::GlobalVars->tickcount) <= G::AimTarget.m_iDuration;
	const ImU32 uColor = ColorByteToInt(bOnTarget ? Vars::Visuals::UI::CrosshairTargetColor.Value : Vars::Visuals::UI::CrosshairColor.Value);
	const ImU32 uOutline = IM_COL32(0, 0, 0, 170);

	auto fLine = [&](const ImVec2& vA, const ImVec2& vB)
	{
		pDrawList->AddLine(vA, vB, uOutline, flThick + 2.f);
		pDrawList->AddLine(vA, vB, uColor, flThick);
	};

	switch (Vars::Visuals::UI::CrosshairStyle.Value)
	{
	case Vars::Visuals::UI::CrosshairStyleEnum::Plus:
		fLine({ vCenter.x - flGap - flSize, vCenter.y }, { vCenter.x - flGap, vCenter.y });
		fLine({ vCenter.x + flGap, vCenter.y }, { vCenter.x + flGap + flSize, vCenter.y });
		fLine({ vCenter.x, vCenter.y - flGap - flSize }, { vCenter.x, vCenter.y - flGap });
		fLine({ vCenter.x, vCenter.y + flGap }, { vCenter.x, vCenter.y + flGap + flSize });
		break;
	case Vars::Visuals::UI::CrosshairStyleEnum::Dot:
		pDrawList->AddCircleFilled(vCenter, flThick * 1.6f + 1.f, uOutline, 16);
		pDrawList->AddCircleFilled(vCenter, flThick * 1.2f, uColor, 16);
		break;
	case Vars::Visuals::UI::CrosshairStyleEnum::Cross:
	{
		const float d = (flGap + flSize) * 0.7071f, g = flGap * 0.7071f;
		fLine({ vCenter.x - d, vCenter.y - d }, { vCenter.x - g, vCenter.y - g });
		fLine({ vCenter.x + g, vCenter.y + g }, { vCenter.x + d, vCenter.y + d });
		fLine({ vCenter.x - d, vCenter.y + d }, { vCenter.x - g, vCenter.y + g });
		fLine({ vCenter.x + g, vCenter.y - g }, { vCenter.x + d, vCenter.y - d });
		break;
	}
	case Vars::Visuals::UI::CrosshairStyleEnum::Circle:
		pDrawList->AddCircle(vCenter, flGap + flSize * 0.5f, uOutline, 32, flThick + 2.f);
		pDrawList->AddCircle(vCenter, flGap + flSize * 0.5f, uColor, 32, flThick);
		break;
	}
}

void CRender::DrawHitMarker()
{
	using namespace ImGui;

	if (!Vars::Visuals::UI::HitMarker.Value || F::Menu.m_bIsOpen || SDK::CleanScreenshot() || I::EngineVGui->IsGameUIVisible())
		return;

	const float flAge = I::GlobalVars->curtime - G::HitMarker.m_flTime;
	if (flAge < 0.f || flAge > 0.22f)
		return;

	const float flAlpha = 1.f - flAge / 0.22f;
	const float flScale = H::Draw.Scale();
	const ImVec2 vCenter = GetIO().DisplaySize * 0.5f;
	const float flGap = 5.f * flScale, flLen = 6.f * flScale;

	Color_t tColor = G::HitMarker.m_bKill ? Color_t(255, 100, 100, 240) : Vars::Visuals::UI::HitMarkerColor.Value;
	tColor.a = byte(tColor.a * flAlpha);
	const ImU32 uColor = ColorByteToInt(tColor);

	ImDrawList* pDrawList = GetForegroundDrawList();
	pDrawList->AddLine({ vCenter.x - flGap - flLen, vCenter.y - flGap - flLen }, { vCenter.x - flGap, vCenter.y - flGap }, uColor, 2.f * flScale);
	pDrawList->AddLine({ vCenter.x + flGap, vCenter.y - flGap }, { vCenter.x + flGap + flLen, vCenter.y - flGap - flLen }, uColor, 2.f * flScale);
	pDrawList->AddLine({ vCenter.x - flGap - flLen, vCenter.y + flGap + flLen }, { vCenter.x - flGap, vCenter.y + flGap }, uColor, 2.f * flScale);
	pDrawList->AddLine({ vCenter.x + flGap, vCenter.y + flGap }, { vCenter.x + flGap + flLen, vCenter.y + flGap + flLen }, uColor, 2.f * flScale);

	if (Vars::Visuals::UI::HitMarkerDamage.Value && G::HitMarker.m_iDamage > 0)
	{
		const std::string sDamage = std::format("{}", G::HitMarker.m_iDamage);
		ImFont* pFont = FontBold ? FontBold : GetFont();
		const ImVec2 vSize = pFont->CalcTextSizeA(14.f * flScale, FLT_MAX, 0.f, sDamage.c_str());
		pDrawList->AddText(pFont, 14.f * flScale, { vCenter.x - vSize.x * 0.5f, vCenter.y + flGap + flLen + 4.f * flScale }, uColor, sDamage.c_str());
	}
}

void CRender::DrawDamageVignette()
{
	using namespace ImGui;

	if (F::Menu.m_bIsOpen || SDK::CleanScreenshot() || I::EngineVGui->IsGameUIVisible())
		return;

	auto pLocal = H::Entities.GetLocal();
	if (!pLocal || !pLocal->IsAlive())
		return;

	const ImVec2 vDisplay = GetIO().DisplaySize;
	ImDrawList* pDrawList = GetForegroundDrawList();
	const float flScale = std::clamp(std::min(vDisplay.x / 1920.f, vDisplay.y / 1080.f), 0.5f, 3.f);

	if (Vars::Visuals::UI::LowHealthVignette.Value)
	{
		const float flHP = pLocal->m_iHealth() / float(std::max(1, pLocal->GetMaxHealth()));
		if (flHP < 0.35f)
		{
			const float flBase = std::clamp((1.f - flHP / 0.35f) * (0.22f + 0.08f * sinf(GetTime() * 5.f)), 0.f, 0.35f);
			for (int i = 0; i < 5; i++)
			{
				const float flThick = (10.f + (4 - i) * 12.f) * flScale;
				const ImU32 uEdge = IM_COL32(190, 20, 25, int(flBase * (0.25f + i * 0.18f) * 255.f));
				pDrawList->AddRectFilledMultiColor({ 0.f, 0.f }, { vDisplay.x, flThick }, uEdge, uEdge, 0, 0);
				pDrawList->AddRectFilledMultiColor({ 0.f, vDisplay.y - flThick }, vDisplay, 0, 0, uEdge, uEdge);
				pDrawList->AddRectFilledMultiColor({ 0.f, 0.f }, { flThick, vDisplay.y }, uEdge, 0, 0, uEdge);
				pDrawList->AddRectFilledMultiColor({ vDisplay.x - flThick, 0.f }, vDisplay, 0, uEdge, uEdge, 0);
			}
		}
	}

	if (Vars::Visuals::UI::DamageIndicator.Value)
	{
		const float flAge = I::GlobalVars->curtime - G::DamageTime;
		if (flAge >= 0.f && flAge < 0.7f)
		{
			Color_t tColor = Vars::Visuals::UI::DamageIndicatorColor.Value;
			tColor.a = byte(tColor.a * (1.f - flAge / 0.7f));
			const float flRelative = Math::NormalizeAngle(G::DamageAngle - I::EngineClient->GetViewAngles().y);
			const float flScreenAngle = flRelative - 90.f;
			const float flSpan = 22.f;
			const float flRadius = std::min(vDisplay.x, vDisplay.y) * 0.22f;
			pDrawList->PathArcTo(vDisplay * 0.5f, flRadius,
				IM_PI * (flScreenAngle - flSpan) / 180.f, IM_PI * (flScreenAngle + flSpan) / 180.f, 24);
			pDrawList->PathStroke(ColorByteToInt(tColor), ImDrawFlags_None, 4.f * flScale);
		}
	}
}

void CRender::Initialize(IDirect3DDevice9* pDevice)
{
	ImGui::CreateContext();
	ImGui_ImplWin32_Init(WndProc::hwWindow);
	ImGui_ImplDX9_Init(pDevice);

	auto& io = ImGui::GetIO();
	//io.IniFilename = nullptr;
	io.LogFilename = nullptr;

	LoadFonts();
	LoadStyle();

	m_bLoaded = true;
}

void CRender::Reload()
{
	m_bLoaded = false;

	LoadFonts();
	LoadStyle();

	m_bLoaded = true;
}