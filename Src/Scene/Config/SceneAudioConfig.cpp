#include "../../Pch.h"
#include "SceneAudioConfig.h"
#include "../SceneManager.h"
#include "../../Application.h"
#include "../../Engine/System/Config/ConfigManager.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Ecs/System/SoundSystem.h"
#include <DxLib.h>

namespace
{
	constexpr int ITEM_COUNT = 4;  // 0:BGM, 1:SE, 2:初期値に戻す, 3:保存して戻る
	constexpr int VOLUME_STEP = 5; // 1回の左右入力で変える音量幅

	// 入力ビット定義
	constexpr int BIT_UP = 1 << 0;
	constexpr int BIT_DOWN = 1 << 1;
	constexpr int BIT_LEFT = 1 << 2;
	constexpr int BIT_RIGHT = 1 << 3;
	constexpr int BIT_CONFIRM = 1 << 4;
	constexpr int BIT_CANCEL = 1 << 5;
}

SceneAudioConfig::SceneAudioConfig(std::shared_ptr<SoundSystem> soundSystem)
	: soundSystem_(std::move(soundSystem))
	, cursorIndex_(0)
	, prevInputMask_(0)
{
}

void SceneAudioConfig::Initialize(void)
{
	cursorIndex_ = 0;
	// 開いた瞬間の決定キー押しっぱなしによる誤爆を防ぐため現在状態を記憶
	prevInputMask_ = BuildInputMask();
}

void SceneAudioConfig::Update(void)
{
	const int currentMask = BuildInputMask();
	const int triggerMask = currentMask & (~prevInputMask_);
	prevInputMask_ = currentMask;

	// キャンセル（Q / Esc / B）で保存して前の画面へ戻る
	if ((triggerMask & BIT_CANCEL) != 0)
	{
		ConfigManager::GetInstance().Save();
		if (soundSystem_ != nullptr)
		{
			soundSystem_->PlaySE(SOUND_ID::SE_UI_CANCEL);
		}
		SceneManager::GetInstance().PopScene();
		return;
	}

	if ((triggerMask & BIT_UP) != 0)
	{
		cursorIndex_ = (cursorIndex_ - 1 + ITEM_COUNT) % ITEM_COUNT;
		if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_MOVE); }
	}
	else if ((triggerMask & BIT_DOWN) != 0)
	{
		cursorIndex_ = (cursorIndex_ + 1) % ITEM_COUNT;
		if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_MOVE); }
	}

	if (cursorIndex_ == 0 || cursorIndex_ == 1)
	{
		if ((triggerMask & BIT_LEFT) != 0)
		{
			ChangeVolume(cursorIndex_, -VOLUME_STEP);
		}
		else if ((triggerMask & BIT_RIGHT) != 0)
		{
			ChangeVolume(cursorIndex_, VOLUME_STEP);
		}
	}

	if ((triggerMask & BIT_CONFIRM) != 0)
	{
		if (cursorIndex_ == 2)
		{
			auto& config = ConfigManager::GetInstance();
			config.ResetToDefault();
			if (soundSystem_ != nullptr)
			{
				soundSystem_->SetMasterVolumeBGM(config.GetBgmVolume());
				soundSystem_->SetMasterVolumeSE(config.GetSeVolume());
				soundSystem_->PlaySE(SOUND_ID::SE_UI_SELECT);
			}
		}
		else if (cursorIndex_ == 3)
		{
			ConfigManager::GetInstance().Save();
			if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_CANCEL); }
			SceneManager::GetInstance().PopScene();
			return;
		}
	}
}

void SceneAudioConfig::Draw(void)
{
	// 全画面に半透明ダーク背景（裏のゲーム画面がうっすら透ける）
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 175);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, GetColor(8, 10, 16), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	constexpr int PANEL_W = 700;
	constexpr int PANEL_H = 440;
	const int panelX = Application::SCREEN_HALF_X - (PANEL_W / 2);
	const int panelY = Application::SCREEN_HALF_Y - (PANEL_H / 2);

	const int panelBgHandle = ResourceManager::GetInstance().Load(L"IMAGE_UI_PANEL_BG").GetHandleId();
	if (panelBgHandle != -1)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 240);
		DrawExtendGraph(panelX, panelY, panelX + PANEL_W, panelY + PANEL_H, panelBgHandle, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
	else
	{
		DrawBox(panelX, panelY, panelX + PANEL_W, panelY + PANEL_H, GetColor(18, 22, 34), TRUE);
	}
	DrawBox(panelX, panelY, panelX + PANEL_W, panelY + PANEL_H, GetColor(198, 164, 96), FALSE);

	const unsigned int gold = GetColor(232, 202, 126);
	const unsigned int white = GetColor(240, 236, 226);

	DrawString(panelX + 40, panelY + 30, L"音量設定  -  AUDIO CONFIG", gold);

	auto& config = ConfigManager::GetInstance();
	const int bgmVol = config.GetBgmVolume();
	const int seVol = config.GetSeVolume();

	// 各項目行の背景パネル
	auto drawRowBg = [&](int y, int h, bool isSelected)
	{
		const int rx = panelX + 38;
		const int rw = PANEL_W - 76;
		if (panelBgHandle != -1)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, isSelected ? 225 : 140);
			DrawExtendGraph(rx, y, rx + rw, y + h, panelBgHandle, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
		DrawBox(rx, y, rx + rw, y + h, isSelected ? gold : GetColor(78, 92, 118), FALSE);
	};

	drawRowBg(panelY + 86, 54, cursorIndex_ == 0);
	DrawFormatString(panelX + 58, panelY + 104, (cursorIndex_ == 0) ? gold : white, L"BGM 音量 : %3d%%", bgmVol);
	DrawVolumeBar(panelX + 252, panelY + 101, 380, 24, bgmVol, cursorIndex_ == 0);

	drawRowBg(panelY + 154, 54, cursorIndex_ == 1);
	DrawFormatString(panelX + 58, panelY + 172, (cursorIndex_ == 1) ? gold : white, L"SE  音量 : %3d%%", seVol);
	DrawVolumeBar(panelX + 252, panelY + 169, 380, 24, seVol, cursorIndex_ == 1);

	drawRowBg(panelY + 236, 48, cursorIndex_ == 2);
	DrawString(panelX + 58, panelY + 252, L"初期値に戻す", (cursorIndex_ == 2) ? gold : white);

	drawRowBg(panelY + 298, 48, cursorIndex_ == 3);
	DrawString(panelX + 58, panelY + 314, L"保存して戻る", (cursorIndex_ == 3) ? gold : white);

	DrawString(panelX + 40, panelY + PANEL_H - 42, L"[WASD/十字] 選択・調整  [F/A] 決定  [Q/Esc/B] 保存して戻る", white);
}

int SceneAudioConfig::BuildInputMask(void) const
{
	XINPUT_STATE pad{};
	const bool hasPad = (GetJoypadXInputState(DX_INPUT_PAD1, &pad) == 0);
	int mask = 0;

	if (CheckHitKey(KEY_INPUT_W) || CheckHitKey(KEY_INPUT_UP) || (hasPad && pad.Buttons[XINPUT_BUTTON_DPAD_UP])) { mask |= BIT_UP; }
	if (CheckHitKey(KEY_INPUT_S) || CheckHitKey(KEY_INPUT_DOWN) || (hasPad && pad.Buttons[XINPUT_BUTTON_DPAD_DOWN])) { mask |= BIT_DOWN; }
	if (CheckHitKey(KEY_INPUT_A) || CheckHitKey(KEY_INPUT_LEFT) || (hasPad && pad.Buttons[XINPUT_BUTTON_DPAD_LEFT])) { mask |= BIT_LEFT; }
	if (CheckHitKey(KEY_INPUT_D) || CheckHitKey(KEY_INPUT_RIGHT) || (hasPad && pad.Buttons[XINPUT_BUTTON_DPAD_RIGHT])) { mask |= BIT_RIGHT; }
	if (CheckHitKey(KEY_INPUT_F) || CheckHitKey(KEY_INPUT_RETURN) || (hasPad && pad.Buttons[XINPUT_BUTTON_A])) { mask |= BIT_CONFIRM; }
	if (CheckHitKey(KEY_INPUT_Q) || CheckHitKey(KEY_INPUT_ESCAPE) || (hasPad && pad.Buttons[XINPUT_BUTTON_B])) { mask |= BIT_CANCEL; }

	return mask;
}

void SceneAudioConfig::ChangeVolume(int itemIndex, int delta)
{
	auto& config = ConfigManager::GetInstance();
	if (itemIndex == 0)
	{
		config.SetBgmVolume(config.GetBgmVolume() + delta);
		if (soundSystem_ != nullptr)
		{
			soundSystem_->SetMasterVolumeBGM(config.GetBgmVolume());
		}
	}
	else if (itemIndex == 1)
	{
		config.SetSeVolume(config.GetSeVolume() + delta);
		if (soundSystem_ != nullptr)
		{
			soundSystem_->SetMasterVolumeSE(config.GetSeVolume());
			// 音量変化をすぐ確認できるようSEを1回鳴らす
			soundSystem_->PlaySE(SOUND_ID::SE_UI_MOVE);
		}
	}
}

void SceneAudioConfig::DrawVolumeBar(int x, int y, int width, int height, int volume, bool isSelected) const
{
	Resource gaugeRes = ResourceManager::GetInstance().Load(L"IMAGES_LOADING_GAUGE");
	int gaugeHandles[2]{ -1, -1 };
	gaugeRes.CopyHandle(gaugeHandles);

	if (gaugeHandles[0] != -1 && gaugeHandles[1] != -1)
	{
		DrawExtendGraph(x, y, x + width, y + height, gaugeHandles[0], TRUE);

		const int fillW = (width * volume) / 100;
		if (fillW > 0)
		{
			constexpr int GAUGE_SRC_W = 420;
			constexpr int GAUGE_SRC_H = 28;
			const int srcFillW = (GAUGE_SRC_W * volume) / 100;

			if (isSelected)
			{
				SetDrawBright(245, 215, 130); // 選択中：金色
			}
			else
			{
				SetDrawBright(255, 255, 255); // 非選択：蒼い霊気
			}
			DrawRectExtendGraph(
				x, y, x + fillW, y + height,
				0, 0, srcFillW, GAUGE_SRC_H,
				gaugeHandles[1], TRUE);
			SetDrawBright(255, 255, 255);
		}
		return;
	}

	const unsigned int frameColor = isSelected ? GetColor(232, 202, 126) : GetColor(110, 120, 140);
	const unsigned int fillColor = isSelected ? GetColor(232, 202, 126) : GetColor(96, 150, 210);

	DrawBox(x, y, x + width, y + height, GetColor(30, 34, 48), TRUE);
	const int fillW = (width * volume) / 100;
	if (fillW > 0)
	{
		DrawBox(x, y, x + fillW, y + height, fillColor, TRUE);
	}
	DrawBox(x, y, x + width, y + height, frameColor, FALSE);
}
