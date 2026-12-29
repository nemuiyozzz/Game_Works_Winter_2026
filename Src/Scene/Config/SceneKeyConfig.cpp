#include "../../Pch.h"
#include "SceneKeyConfig.h"
#include "../SceneManager.h"
#include "../../Application.h"
#include "../../Engine/System/Input/KeyConfInputManager.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/Physics/Collider2D/Collider2DCircle.h"
#include "../../Engine/Physics/Collider2D/Collider2DBox.h"
#include "../../Ecs/Component/Collision2DComponent.h"
#include "../../Ecs/System/ColliderDebugDrawSystem.h"
#include "../../Ecs/System/SoundSystem.h"
#include <DxLib.h>
#include <array>

namespace
{
	struct BindEntry
	{
		const wchar_t* actionName;
		const wchar_t* label;
	};

	constexpr std::array<BindEntry, 7> BIND_ENTRIES = { {
		{ L"DODGE",        L"回避" },
		{ L"ATTACK_RIGHT", L"右攻撃" },
		{ L"ATTACK_LEFT",  L"左攻撃" },
		{ L"SKILL",        L"スキル（鉤爪）" },
		{ L"ARTS",         L"アーツ（必殺）" },
		{ L"HEAL",         L"回復（聖杯瓶）" },
		{ L"LOCK_ON",      L"ロックオン" }
	} };

	constexpr int ACTION_COUNT = static_cast<int>(BIND_ENTRIES.size());
	constexpr int ITEM_RESET = ACTION_COUNT;
	constexpr int ITEM_BACK = ACTION_COUNT + 1;
	constexpr int ITEM_COUNT = ACTION_COUNT + 2;

	constexpr int PANEL_W = 780;
	constexpr int PANEL_H = 620;
	constexpr int ROW_X_OFFSET = 38;
	constexpr int ROW_W = PANEL_W - 76;
	constexpr int ROW_H = 44;
	constexpr int ROW_GAP = 6;
	constexpr int START_Y_OFFSET = 100;

	// 入力ビット定義
	constexpr int BIT_UP = 1 << 0;
	constexpr int BIT_DOWN = 1 << 1;
	constexpr int BIT_CONFIRM = 1 << 2;
	constexpr int BIT_CANCEL = 1 << 3;
}

SceneKeyConfig::SceneKeyConfig(std::shared_ptr<SoundSystem> soundSystem)
	: soundSystem_(std::move(soundSystem))
	, isGamepadTab_(false)
	, cursorIndex_(0)
	, isWaitingInput_(false)
	, waitReleaseBeforeRebind_(false)
	, prevInputMask_(0)
	, prevTabLeftPressed_(false)
	, prevTabRightPressed_(false)
	, cursorEntity_(NULL_ENTITY)
	, prevMousePos_(0.0f, 0.0f)
	, prevLeftMousePressed_(false)
{
}

void SceneKeyConfig::Initialize(void)
{
	isGamepadTab_ = KeyConfInputManager::GetInstance().IsUsingGamepad();
	cursorIndex_ = 0;
	isWaitingInput_ = false;
	waitReleaseBeforeRebind_ = false;
	prevInputMask_ = BuildInputMask();
	prevTabLeftPressed_ = false;
	prevTabRightPressed_ = false;
	prevLeftMousePressed_ = ((GetMouseInput() & MOUSE_INPUT_LEFT) != 0);
	if (!KeyConfInputManager::GetInstance().IsUsingGamepad())
	{
		SetMouseDispFlag(TRUE);
	}
	SetupUiColliders();
}

void SceneKeyConfig::SetupUiColliders(void)
{
	buttonEntities_.clear();

	cursorEntity_ = ecsRegistry_.CreateEntity();
	Collision2DComponent cursorColComp{};
	auto cursorCol = std::make_shared<Collider2DCircle>(
		Vector2F(0.0f, 0.0f), 1.0f, Collider2DBase::TAG_2D::MOUSE_CURSOR);
	cursorCol->AddTargetTag(Collider2DBase::TAG_2D::UI_BUTTON);
	cursorColComp.colliders.push_back(cursorCol);
	ecsRegistry_.AddComponent<Collision2DComponent>(cursorEntity_, cursorColComp);

	const int panelX = Application::SCREEN_HALF_X - (PANEL_W / 2);
	const int panelY = Application::SCREEN_HALF_Y - (PANEL_H / 2);
	const int startY = panelY + START_Y_OFFSET;

	for (int i = 0; i < ITEM_COUNT; ++i)
	{
		int ry = 0;
		if (i < ACTION_COUNT)
		{
			ry = startY + i * (ROW_H + ROW_GAP);
		}
		else if (i == ITEM_RESET)
		{
			ry = startY + ACTION_COUNT * (ROW_H + ROW_GAP) + 14;
		}
		else
		{
			ry = startY + ACTION_COUNT * (ROW_H + ROW_GAP) + 66;
		}

		const Entity btnEntity = ecsRegistry_.CreateEntity();
		const float centerX = static_cast<float>(panelX + ROW_X_OFFSET) + (static_cast<float>(ROW_W) * 0.5f);
		const float centerY = static_cast<float>(ry) + (static_cast<float>(ROW_H) * 0.5f);

		Collision2DComponent btnColComp{};
		auto btnCol = std::make_shared<Collider2DBox>(
			Vector2F(centerX, centerY),
			static_cast<float>(ROW_W),
			static_cast<float>(ROW_H),
			Collider2DBase::TAG_2D::UI_BUTTON);
		btnCol->AddTargetTag(Collider2DBase::TAG_2D::MOUSE_CURSOR);
		btnColComp.colliders.push_back(btnCol);
		ecsRegistry_.AddComponent<Collision2DComponent>(btnEntity, btnColComp);
		buttonEntities_.push_back(btnEntity);
	}
}

void SceneKeyConfig::SetUiButtonsActive(bool isActive)
{
	for (Entity btnEntity : buttonEntities_)
	{
		if (ecsRegistry_.HasComponent<Collision2DComponent>(btnEntity))
		{
			auto& colComp = ecsRegistry_.GetComponent<Collision2DComponent>(btnEntity);
			for (auto& col : colComp.colliders)
			{
				if (col != nullptr)
				{
					col->SetIsActive(isActive);
				}
			}
		}
	}
}

int SceneKeyConfig::UpdateMouseHoverByCollider(void)
{
	int mx = 0;
	int my = 0;
	KeyConfInputManager::GetInstance().GetGameMousePoint(&mx, &my);
	const Vector2F mousePos(static_cast<float>(mx), static_cast<float>(my));
	const bool isMouseMoved = (mousePos.x_ != prevMousePos_.x_ || mousePos.y_ != prevMousePos_.y_);
	prevMousePos_ = mousePos;

	if (cursorEntity_ != NULL_ENTITY && ecsRegistry_.HasComponent<Collision2DComponent>(cursorEntity_))
	{
		auto& colComp = ecsRegistry_.GetComponent<Collision2DComponent>(cursorEntity_);
		auto circle = std::static_pointer_cast<Collider2DCircle>(colComp.colliders[0]);
		circle->SetCenterPos(mousePos);
	}

	collision2DSystem_.Update(ecsRegistry_);

	int hovered = -1;
	for (int i = 0; i < static_cast<int>(buttonEntities_.size()); ++i)
	{
		const auto& btnColComp = ecsRegistry_.GetComponent<Collision2DComponent>(buttonEntities_[i]);
		if (!btnColComp.hitEntities.empty())
		{
			hovered = i;
			break;
		}
	}

	if (isMouseMoved && hovered != -1 && hovered != cursorIndex_)
	{
		cursorIndex_ = hovered;
		if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_MOVE); }
	}
	return hovered;
}

void SceneKeyConfig::Update(void)
{
	ColliderDebugDrawSystem::Update2DToggleInput();

	auto& input = KeyConfInputManager::GetInstance();

	// 入力待ちモード中はUIボタンの2D当たり判定をOFFにして誤クリックを防ぐ
	SetUiButtonsActive(!isWaitingInput_);

	if (isWaitingInput_)
	{
		if (CheckHitKey(KEY_INPUT_ESCAPE) != 0)
		{
			isWaitingInput_ = false;
			waitReleaseBeforeRebind_ = false;
			SetUiButtonsActive(true);
			prevInputMask_ = BuildInputMask();
			prevLeftMousePressed_ = ((GetMouseInput() & MOUSE_INPUT_LEFT) != 0);
			if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_CANCEL); }
			return;
		}

		if (waitReleaseBeforeRebind_)
		{
			if (!IsAnyRebindInputPressed())
			{
				waitReleaseBeforeRebind_ = false;
			}
			return;
		}

		if (input.RebindFromCurrentInput(BIND_ENTRIES[cursorIndex_].actionName, isGamepadTab_))
		{
			isWaitingInput_ = false;
			SetUiButtonsActive(true);
			prevInputMask_ = BuildInputMask();
			prevLeftMousePressed_ = ((GetMouseInput() & MOUSE_INPUT_LEFT) != 0);
			if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_SELECT); }
		}
		return;
	}

	// タブ切り替え（F1/F2 または LB/RB）
	XINPUT_STATE pad{};
	const bool hasPad = (GetJoypadXInputState(DX_INPUT_PAD1, &pad) == 0);
	const bool leftTabPressed = (CheckHitKey(KEY_INPUT_F1) != 0) ||
		(hasPad && pad.Buttons[XINPUT_BUTTON_LEFT_SHOULDER] != 0);
	const bool rightTabPressed = (CheckHitKey(KEY_INPUT_F2) != 0) ||
		(hasPad && pad.Buttons[XINPUT_BUTTON_RIGHT_SHOULDER] != 0);

	if ((leftTabPressed && !prevTabLeftPressed_) || (rightTabPressed && !prevTabRightPressed_))
	{
		isGamepadTab_ = !isGamepadTab_;
		if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_MOVE); }
	}
	prevTabLeftPressed_ = leftTabPressed;
	prevTabRightPressed_ = rightTabPressed;

	const bool leftMousePressed = ((GetMouseInput() & MOUSE_INPUT_LEFT) != 0);
	const bool leftMouseTrigger = leftMousePressed && !prevLeftMousePressed_;
	prevLeftMousePressed_ = leftMousePressed;

	const int hoveredIndex = UpdateMouseHoverByCollider();
	if (leftMouseTrigger && hoveredIndex != -1)
	{
		cursorIndex_ = hoveredIndex;
	}

	const int currentMask = BuildInputMask();
	const int triggerMask = currentMask & (~prevInputMask_);
	prevInputMask_ = currentMask;

	if ((triggerMask & BIT_CANCEL) != 0)
	{
		input.SaveInputTable();
		if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_CANCEL); }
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

	if ((triggerMask & BIT_CONFIRM) != 0 || (leftMouseTrigger && hoveredIndex != -1))
	{
		if (cursorIndex_ < ACTION_COUNT)
		{
			isWaitingInput_ = true;
			waitReleaseBeforeRebind_ = true;
			SetUiButtonsActive(false);
			if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_SELECT); }
		}
		else if (cursorIndex_ == ITEM_RESET)
		{
			input.ResetInputTableToDefault();
			if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_SELECT); }
		}
		else if (cursorIndex_ == ITEM_BACK)
		{
			input.SaveInputTable();
			if (soundSystem_ != nullptr) { soundSystem_->PlaySE(SOUND_ID::SE_UI_CANCEL); }
			SceneManager::GetInstance().PopScene();
			return;
		}
	}
}

void SceneKeyConfig::Draw(void)
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 175);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, GetColor(8, 10, 16), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	constexpr int PANEL_W = 780;
	constexpr int PANEL_H = 620;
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
	const unsigned int dim = GetColor(145, 152, 168);

	DrawString(panelX + 40, panelY + 26, L"キー設定  -  KEY CONFIG", gold);

	// タブ表示
	const int tabY = panelY + 62;
	DrawString(panelX + 40, tabY, isGamepadTab_ ? L"[F1/LB]  キーボード / マウス" : L"[F1/LB]  キーボード / マウス", isGamepadTab_ ? dim : gold);
	DrawString(panelX + 320, tabY, L"/", dim);
	DrawString(panelX + 356, tabY, L"ゲームパッド  [F2/RB]", isGamepadTab_ ? gold : dim);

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

	auto& input = KeyConfInputManager::GetInstance();
	constexpr int ROW_H = 44;
	constexpr int ROW_GAP = 6;
	const int startY = panelY + 100;

	for (int i = 0; i < ACTION_COUNT; ++i)
	{
		const int ry = startY + i * (ROW_H + ROW_GAP);
		const bool isSelected = (cursorIndex_ == i);
		drawRowBg(ry, ROW_H, isSelected);

		DrawString(panelX + 58, ry + 13, BIND_ENTRIES[i].label, isSelected ? gold : white);

		if (isSelected && isWaitingInput_)
		{
			DrawString(panelX + 340, ry + 13, L">> 入力待ち... (Escで取消) <<", GetColor(255, 220, 100));
		}
		else
		{
			const std::wstring bindName = input.GetBindingDisplayName(BIND_ENTRIES[i].actionName, isGamepadTab_);
			DrawString(panelX + 390, ry + 13, bindName.c_str(), isSelected ? gold : white);
		}
	}

	const int resetY = startY + ACTION_COUNT * (ROW_H + ROW_GAP) + 14;
	drawRowBg(resetY, 44, cursorIndex_ == ITEM_RESET);
	DrawString(panelX + 58, resetY + 13, L"初期値に戻す", (cursorIndex_ == ITEM_RESET) ? gold : white);

	const int backY = resetY + 52;
	drawRowBg(backY, 44, cursorIndex_ == ITEM_BACK);
	DrawString(panelX + 58, backY + 13, L"保存して戻る", (cursorIndex_ == ITEM_BACK) ? gold : white);

	DrawString(panelX + 40, panelY + PANEL_H - 38,
		L"[WASD/十字] 選択  [F/A] 変更  [F1/F2・LB/RB] デバイス切替  [Q/Esc/B] 保存して戻る", white);

	ColliderDebugDrawSystem::Draw2DColliders(ecsRegistry_);
}

int SceneKeyConfig::BuildInputMask(void) const
{
	XINPUT_STATE pad{};
	const bool hasPad = (GetJoypadXInputState(DX_INPUT_PAD1, &pad) == 0);
	int mask = 0;

	if (CheckHitKey(KEY_INPUT_W) || CheckHitKey(KEY_INPUT_UP) || (hasPad && pad.Buttons[XINPUT_BUTTON_DPAD_UP])) { mask |= BIT_UP; }
	if (CheckHitKey(KEY_INPUT_S) || CheckHitKey(KEY_INPUT_DOWN) || (hasPad && pad.Buttons[XINPUT_BUTTON_DPAD_DOWN])) { mask |= BIT_DOWN; }
	if (CheckHitKey(KEY_INPUT_F) || CheckHitKey(KEY_INPUT_RETURN) || (hasPad && pad.Buttons[XINPUT_BUTTON_A])) { mask |= BIT_CONFIRM; }
	if (CheckHitKey(KEY_INPUT_Q) || CheckHitKey(KEY_INPUT_ESCAPE) || (hasPad && pad.Buttons[XINPUT_BUTTON_B])) { mask |= BIT_CANCEL; }

	return mask;
}

bool SceneKeyConfig::IsAnyRebindInputPressed(void) const
{
	if (GetMouseInput() != 0)
	{
		return true;
	}

	std::array<char, 256> keyState{};
	GetHitKeyStateAll(keyState.data());
	for (unsigned int key = 1; key < 256; ++key)
	{
		if (keyState[key] != 0)
		{
			return true;
		}
	}

	XINPUT_STATE pad{};
	if (GetJoypadXInputState(DX_INPUT_PAD1, &pad) == 0)
	{
		for (int i = 0; i < 16; ++i)
		{
			if (pad.Buttons[i] != 0)
			{
				return true;
			}
		}
		if (pad.LeftTrigger > 64 || pad.RightTrigger > 64)
		{
			return true;
		}
	}

	return false;
}
