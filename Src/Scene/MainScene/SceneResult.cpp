#include "../../Pch.h"
#include "SceneResult.h"
#include "../SceneManager.h"
#include "../../Engine/System/Input/KeyConfInputManager.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "SceneTitle.h"
#include "../../Application.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float FADE_IN_DURATION = 0.75f;     // バナー・文字のフェードイン時間（秒）
	constexpr float INPUT_LOCK_DURATION = 0.8f;   // 誤操作防止用の入力受付待機時間（秒）
	constexpr float PROMPT_DELAY = 0.9f;          // ガイド表示開始時間（秒）
	constexpr int BANNER_HALF_HEIGHT = 112;       // 中央帯の半分の高さ
	constexpr int BANNER_EDGE_FADE_STEPS = 16;    // 上下フェードグラデーション分割数
	constexpr int LINE_FADE_SEGMENTS = 24;        // 装飾ラインの左右フェード分割数
}

void SceneResult::DrawHorizontalFadeLine(
int centerX, int y, int halfWidth, unsigned int color, int maxAlpha) const
{
	if (maxAlpha <= 0 || halfWidth <= 0)
	{
		return;
	}
	const int stepWidth = (std::max)(1, halfWidth / LINE_FADE_SEGMENTS);
	for (int i = 0; i < LINE_FADE_SEGMENTS; ++i)
	{
		const float t = 1.0f - (static_cast<float>(i) / static_cast<float>(LINE_FADE_SEGMENTS));
		const int alpha = static_cast<int>(static_cast<float>(maxAlpha) * t * t);
		if (alpha <= 0)
		{
			continue;
		}
		const int xOffsetStart = i * stepWidth;
		const int xOffsetEnd = (i == LINE_FADE_SEGMENTS - 1) ? halfWidth : (i + 1) * stepWidth;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawLine(centerX + xOffsetStart, y, centerX + xOffsetEnd, y, color);
		DrawLine(centerX - xOffsetStart, y, centerX - xOffsetEnd, y, color);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

SceneResult::SceneResult(RESULT_TYPE resultType)
	: resultType_(resultType)
	, elapsedTime_(0.0f)
	, bannerHandle_(-1)
	, titleFontHandle_(-1)
	, subFontHandle_(-1)
	, promptFontHandle_(-1)
{
}

SceneResult::~SceneResult(void)
{
	Release();
}

void SceneResult::Load(void)
{
	SceneBase::Load();

	ResourceManager::GetInstance().Load(L"IMAGE_RESULT_VICTORY");
	ResourceManager::GetInstance().Load(L"IMAGE_RESULT_DEFEAT");
	ResourceManager::GetInstance().Load(L"SE_VICTORY");
	ResourceManager::GetInstance().Load(L"SE_DEFEAT");
	ResourceManager::GetInstance().Load(L"SE_UI_MAIN_SELECT");
}

void SceneResult::EndLoad(void)
{
	SceneBase::EndLoad();
}

void SceneResult::Initialize(void)
{
	SceneBase::Initialize();
	SetMouseDispFlag(true);
	elapsedTime_ = 0.0f;

	const wchar_t* bannerKey = (resultType_ == RESULT_TYPE::VICTORY)
		? L"IMAGE_RESULT_VICTORY"
		: L"IMAGE_RESULT_DEFEAT";
	bannerHandle_ = ResourceManager::GetInstance().GetHandleId(bannerKey);

	titleFontHandle_ = CreateFontToHandle(L"游明朝", 78, 3, DX_FONTTYPE_ANTIALIASING_EDGE_4X4);
	subFontHandle_ = CreateFontToHandle(L"游明朝", 26, 2, DX_FONTTYPE_ANTIALIASING_4X4);
	promptFontHandle_ = CreateFontToHandle(L"游明朝", 22, 1, DX_FONTTYPE_ANTIALIASING_4X4);

	const wchar_t* resultSeKey = (resultType_ == RESULT_TYPE::VICTORY)
		? L"SE_VICTORY"
		: L"SE_DEFEAT";
	const int resultSeHandle = ResourceManager::GetInstance().GetHandleId(resultSeKey);
	if (resultSeHandle != -1)
	{
		ChangeVolumeSoundMem(215, resultSeHandle);
		PlaySoundMem(resultSeHandle, DX_PLAYTYPE_BACK);
	}
}

void SceneResult::Update(void)
{
	elapsedTime_ += TimeManager::GetInstance().GetDeltaTime();

	if (elapsedTime_ >= INPUT_LOCK_DURATION &&
		KeyConfInputManager::GetInstance().IsTriggerDown(L"OK"))
	{
		const int okSe = ResourceManager::GetInstance().GetHandleId(L"SE_UI_MAIN_SELECT");
		if (okSe != -1)
		{
			ChangeVolumeSoundMem(210, okSe);
			PlaySoundMem(okSe, DX_PLAYTYPE_BACK);
		}
		SceneManager::GetInstance().ChangeScene(std::make_shared<SceneTitle>());
	}
}

void SceneResult::Draw(void)
{
	const bool isVictory = (resultType_ == RESULT_TYPE::VICTORY);
	const int screenW = Application::SCREEN_SIZE_X;
	const int screenH = Application::SCREEN_SIZE_Y;
	const int centerX = Application::SCREEN_HALF_X;
	const int centerY = Application::SCREEN_HALF_Y;

	// 背景（ナイトレイン風の深い暗闇）
	DrawBox(0, 0, screenW, screenH, GetColor(0, 0, 0), TRUE);

	const float fade = (std::min)(1.0f, elapsedTime_ / FADE_IN_DURATION);
	const float smoothFade = fade * fade * (3.0f - 2.0f * fade);

	if (bannerHandle_ != -1)
	{
		const int imgAlpha = static_cast<int>(255.0f * smoothFade);
		if (imgAlpha > 0)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, imgAlpha);
			DrawExtendGraph(0, 0, screenW, screenH, bannerHandle_, FALSE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
	}
	else
	{
		// 画像未ロード時のフォールバック描画
		const int bandAlpha = static_cast<int>(215.0f * smoothFade);
		const int coreHalfH = static_cast<int>(static_cast<float>(BANNER_HALF_HEIGHT - 24) * (0.85f + 0.15f * smoothFade));
		const unsigned int bandColor = GetColor(0, 0, 0);

		if (bandAlpha > 0)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, bandAlpha);
			DrawBox(0, centerY - coreHalfH, screenW, centerY + coreHalfH, bandColor, TRUE);

			const int edgeTotalH = 36;
			const int stepH = (std::max)(1, edgeTotalH / BANNER_EDGE_FADE_STEPS);
			for (int i = 0; i < BANNER_EDGE_FADE_STEPS; ++i)
			{
				const float t = 1.0f - (static_cast<float>(i) / static_cast<float>(BANNER_EDGE_FADE_STEPS));
				const int alpha = static_cast<int>(static_cast<float>(bandAlpha) * t * t);
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
				const int topY = (centerY - coreHalfH) - ((i + 1) * stepH);
				const int botY = (centerY + coreHalfH) + (i * stepH);
				DrawBox(0, topY, screenW, topY + stepH, bandColor, TRUE);
				DrawBox(0, botY, screenW, botY + stepH, bandColor, TRUE);
			}
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}

		const unsigned int lineColor = isVictory ? GetColor(228, 194, 102) : GetColor(175, 34, 40);
		const int lineAlpha = static_cast<int>(220.0f * smoothFade);
		const int lineHalfW = static_cast<int>(460.0f * (0.65f + 0.35f * smoothFade));
		DrawHorizontalFadeLine(centerX, centerY - coreHalfH, lineHalfW, lineColor, lineAlpha);
		DrawHorizontalFadeLine(centerX, centerY + coreHalfH, lineHalfW, lineColor, lineAlpha);

		const wchar_t* mainText = isVictory ? L"VICTORY ACHIEVED" : L"YOU DIED";
		const unsigned int mainColor = isVictory ? GetColor(242, 210, 122) : GetColor(204, 34, 42);
		const unsigned int edgeColor = GetColor(10, 8, 8);
		const int textAlpha = static_cast<int>(255.0f * smoothFade);
		if (textAlpha > 0)
		{
			const int mainW = (titleFontHandle_ != -1)
				? GetDrawStringWidthToHandle(mainText, static_cast<int>(wcslen(mainText)), titleFontHandle_)
				: 300;
			const int mainX = centerX - (mainW / 2);
			const int mainY = centerY - 56;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, textAlpha);
			if (titleFontHandle_ != -1)
			{
				DrawStringToHandle(mainX, mainY, mainText, mainColor, titleFontHandle_, edgeColor);
			}
			else
			{
				DrawString(mainX, mainY, mainText, mainColor, false);
			}
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
	}

	// サブタイトル（バナー下部に控えめに表示）
	const wchar_t* subText = isVictory ? L"城主の騎士を討伐した" : L"夜に呑まれ、力尽きた…";
	const unsigned int subColor = isVictory ? GetColor(232, 222, 192) : GetColor(186, 148, 148);
	const int subAlpha = static_cast<int>(215.0f * smoothFade);
	if (subAlpha > 0)
	{
		const int subW = (subFontHandle_ != -1)
			? GetDrawStringWidthToHandle(subText, static_cast<int>(wcslen(subText)), subFontHandle_)
			: 220;
		const int subX = centerX - (subW / 2);
		const int subY = centerY + 128;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, subAlpha);
		if (subFontHandle_ != -1)
		{
			DrawStringToHandle(subX, subY, subText, subColor, subFontHandle_);
		}
		else
		{
			DrawString(subX, subY, subText, subColor, false);
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	// 下部ガイド（少し遅れて明滅表示）
	if (elapsedTime_ >= PROMPT_DELAY)
	{
		const float promptAppear = (std::min)(1.0f, (elapsedTime_ - PROMPT_DELAY) / 0.5f);
		const float pulse = 0.7f + 0.3f * std::sin((elapsedTime_ - PROMPT_DELAY) * 2.8f);
		const int promptAlpha = static_cast<int>(220.0f * promptAppear * pulse);

		const wchar_t* promptText = L"Space / A ボタンでタイトルへ戻る";
		const int promptW = (promptFontHandle_ != -1)
			? GetDrawStringWidthToHandle(promptText, static_cast<int>(wcslen(promptText)), promptFontHandle_)
			: 280;
		const int promptX = centerX - (promptW / 2);
		const int promptY = screenH - 110;

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, promptAlpha);
		const unsigned int promptColor = isVictory ? GetColor(235, 224, 195) : GetColor(210, 200, 200);
		if (promptFontHandle_ != -1)
		{
			DrawStringToHandle(promptX, promptY, promptText, promptColor, promptFontHandle_);
		}
		else
		{
			DrawString(promptX, promptY, promptText, promptColor, false);
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

void SceneResult::Release(void)
{
	if (titleFontHandle_ != -1)
	{
		DeleteFontToHandle(titleFontHandle_);
		titleFontHandle_ = -1;
	}
	if (subFontHandle_ != -1)
	{
		DeleteFontToHandle(subFontHandle_);
		subFontHandle_ = -1;
	}
	if (promptFontHandle_ != -1)
	{
		DeleteFontToHandle(promptFontHandle_);
		promptFontHandle_ = -1;
	}
}
