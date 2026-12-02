#include "PlayerControlSystem.h"
#include "PlayerState/PlayerActions.h"
#include "PlayerState/PlayerIdleState.h"
#include "../Component/PlayerInputComponent.h"
#include "../Component/PlayerStateComponent.h"
#include "../Component/VelocityComponent.h"
#include "../Component/TransformComponent.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "PlayerState/PlayerDamageState.h"
#include "../Component/CollisionComponent.h"
#include "../Component/StatusComponent.h"
#include "CollisionSystem.h"
#include "StatusSystem.h"
#include "../../Scene/MainScene/SceneResult.h"
#include "../../Scene/SceneManager.h"
#include <algorithm>

namespace
{
	// 祝福メニュー入力ビットマスク関連
	constexpr int INPUT_BIT_ACTION = 1 << 0;  // Fキー / Yボタン（メニューを開く）
	constexpr int INPUT_BIT_UP = 1 << 1;      // W / 上 / DPAD_UP
	constexpr int INPUT_BIT_DOWN = 1 << 2;    // S / 下 / DPAD_DOWN
	constexpr int INPUT_BIT_CONFIRM = 1 << 3; // F / Enter / Aボタン（決定）
	constexpr int INPUT_BIT_CANCEL = 1 << 4;  // Esc / Bボタン（閉じる）

	// 祝福メニュー設定関連
	constexpr int BLESSING_MENU_ITEM_COUNT = 2;    // メニュー項目数（0:レベルアップ, 1:閉じる）
	constexpr float LEVEL_UP_NOTICE_DURATION = 2.5f; // レベルアップ通知の表示時間（秒）

	int BuildBlessingInputMask(void)
	{
		XINPUT_STATE xinputState{};
		const bool hasPad = (GetJoypadXInputState(DX_INPUT_PAD1, &xinputState) == 0);

		int inputMask = 0;

		const bool isAction = (CheckHitKey(KEY_INPUT_F) != 0) ||
			(hasPad && xinputState.Buttons[XINPUT_BUTTON_Y] != 0);
		if (isAction)
		{
			inputMask |= INPUT_BIT_ACTION;
		}

		const bool isUp = (CheckHitKey(KEY_INPUT_W) != 0) ||
			(CheckHitKey(KEY_INPUT_UP) != 0) ||
			(hasPad && xinputState.Buttons[XINPUT_BUTTON_DPAD_UP] != 0);
		if (isUp)
		{
			inputMask |= INPUT_BIT_UP;
		}

		const bool isDown = (CheckHitKey(KEY_INPUT_S) != 0) ||
			(CheckHitKey(KEY_INPUT_DOWN) != 0) ||
			(hasPad && xinputState.Buttons[XINPUT_BUTTON_DPAD_DOWN] != 0);
		if (isDown)
		{
			inputMask |= INPUT_BIT_DOWN;
		}

		const bool isConfirm = (CheckHitKey(KEY_INPUT_RETURN) != 0) ||
			(CheckHitKey(KEY_INPUT_F) != 0) ||
			(hasPad && xinputState.Buttons[XINPUT_BUTTON_A] != 0);
		if (isConfirm)
		{
			inputMask |= INPUT_BIT_CONFIRM;
		}

		const bool isCancel = (CheckHitKey(KEY_INPUT_ESCAPE) != 0) ||
			(hasPad && xinputState.Buttons[XINPUT_BUTTON_B] != 0);
		if (isCancel)
		{
			inputMask |= INPUT_BIT_CANCEL;
		}

		return inputMask;
	}
}

void PlayerControlSystem::Update(EcsRegistry& registry)
{
	std::vector<Entity> entities =
		registry.GetEntitiesWith<PlayerInputComponent, VelocityComponent>(); 

	for (Entity entity : entities)
	{
		UpdatePlayerControl(registry, entity);
	}
}

void PlayerControlSystem::UpdatePlayerControl(EcsRegistry& registry, Entity entity)
{
	if (!registry.HasComponent<PlayerInputComponent>(entity) ||
		!registry.HasComponent<VelocityComponent>(entity) ||
		!registry.HasComponent<TransformComponent>(entity))
	{
		return;
	}

	if (!registry.HasComponent<PlayerStateComponent>(entity))
	{
		registry.AddComponent<PlayerStateComponent>(entity, PlayerStateComponent{});
	}

	PlayerStateComponent& stateComponent =
		registry.GetComponent<PlayerStateComponent>(entity);

	// サブシステム操作用のFacade窓口を生成する
	PlayerActions actionFacade(registry, entity);

	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();

	// 初回フレーム時は待機ステートで初期化する
	if (stateComponent.currentState == nullptr)
	{
		stateComponent.currentState = std::make_shared<PlayerIdleState>();
		stateComponent.stateTimer = 0.0f;
		stateComponent.currentState->EnterState(actionFacade);
	}

	UpdateBlessingInteraction(registry, entity, deltaTime);

	if (stateComponent.isBlessingMenuOpen)
	{
		// メニュー操作中は移動・攻撃入力を止め、待機姿勢を保つ
		VelocityComponent& velocity = registry.GetComponent<VelocityComponent>(entity);
		velocity.velocity.x = 0.0f;
		velocity.velocity.z = 0.0f;
		UpdateStaminaRecovery(registry, entity, deltaTime);
		CheckDamage(registry, entity);
		return;
	}

	stateComponent.stateTimer += deltaTime;

	// 現在ステートの更新と遷移判定
	std::shared_ptr<IPlayerState> nextState =
		stateComponent.currentState->UpdateState(actionFacade, deltaTime);

	if (nextState != nullptr)
	{
		stateComponent.currentState->ExitState(actionFacade);
		stateComponent.currentState = nextState;
		stateComponent.stateTimer = 0.0f;
		stateComponent.currentState->EnterState(actionFacade);
	}

	UpdateStaminaRecovery(registry, entity, deltaTime);

	CheckDamage(registry, entity);
}

void PlayerControlSystem::UpdateStaminaRecovery(
	EcsRegistry& registry, Entity entity, float deltaTime)
{
	if (!registry.HasComponent<PlayerStateComponent>(entity))
	{
		return;
	}

	PlayerStateComponent& stateComponent =
		registry.GetComponent<PlayerStateComponent>(entity);

	if (stateComponent.staminaRecoveryDelayTimer > 0.0f)
	{
		stateComponent.staminaRecoveryDelayTimer -= deltaTime;
		return;
	}

	if (stateComponent.stamina < stateComponent.maxStamina)
	{
		stateComponent.stamina += stateComponent.staminaRecoveryRate * deltaTime;
		if (stateComponent.stamina > stateComponent.maxStamina)
		{
			stateComponent.stamina = stateComponent.maxStamina;
		}
	}
}

void PlayerControlSystem::CheckDamage(EcsRegistry& registry, Entity playerEntity)
{
	if (registry.HasComponent<StatusComponent>(playerEntity))
	{
		auto& status = registry.GetComponent<StatusComponent>(playerEntity);
		if (status.invincibleTimer > 0.0f)
		{
			return;
		}
	}

	bool isHitEnemy = CollisionSystem::CheckHitByTag(registry, playerEntity, ColliderBase::TAG::ENEMY) ||
		CollisionSystem::CheckHitByTag(registry, playerEntity, ColliderBase::TAG::ENEMY_WEAPON);

	if (isHitEnemy)
	{
		if (registry.HasComponent<StatusComponent>(playerEntity))
		{
			auto& status = registry.GetComponent<StatusComponent>(playerEntity);
			status.currentHp -= 10;

			if (status.currentHp <= 0)
			{
				status.currentHp = 0;

				SceneManager::GetInstance().ChangeScene(std::make_shared<SceneResult>());
				return;
			}
		}

		if (registry.HasComponent<PlayerStateComponent>(playerEntity))
		{
			auto& stateComp = registry.GetComponent<PlayerStateComponent>(playerEntity);
			stateComp.isBlessingMenuOpen = false;
			PlayerActions facade(registry, playerEntity);

			// 現在のステートの終了処理を呼ぶ
			if (stateComp.currentState != nullptr)
			{
				stateComp.currentState->ExitState(facade);
			}

			stateComp.currentState = std::make_shared<PlayerDamageState>();
			stateComp.currentState->EnterState(facade);
		}
	}
}

void PlayerControlSystem::UpdateBlessingInteraction(
	EcsRegistry& registry, Entity playerEntity, float deltaTime)
{
	if (!registry.HasComponent<PlayerStateComponent>(playerEntity))
	{
		return;
	}

	PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);

	if (state.levelUpNoticeTimer > 0.0f)
	{
		state.levelUpNoticeTimer = (std::max)(0.0f, state.levelUpNoticeTimer - deltaTime);
	}

	state.wasTouchingBlessing = state.isTouchingBlessing;
	state.isTouchingBlessing = CollisionSystem::CheckHitByTag(
		registry, playerEntity, ColliderBase::TAG::BLESSING);

	// 祝福に触れた瞬間にHP・スタミナを全回復する
	if (!state.wasTouchingBlessing && state.isTouchingBlessing)
	{
		if (registry.HasComponent<StatusComponent>(playerEntity))
		{
			StatusComponent& status = registry.GetComponent<StatusComponent>(playerEntity);
			status.currentHp = status.maxHp;
		}
		state.stamina = state.maxStamina;
	}

	const int currentMask = BuildBlessingInputMask();
	const int triggerMask = currentMask & (~state.prevBlessingInputMask);
	state.prevBlessingInputMask = currentMask;

	// 祝福から離れたらメニューを閉じる
	if (!state.isTouchingBlessing)
	{
		state.isBlessingMenuOpen = false;
		return;
	}

	// メニューが閉じているときに F / Y でメニューを開く
	if (!state.isBlessingMenuOpen)
	{
		if ((triggerMask & INPUT_BIT_ACTION) != 0)
		{
			state.isBlessingMenuOpen = true;
			state.blessingMenuIndex = 0;
		}
		return;
	}

	// メニュー開中のキャンセル（Esc / B）
	if ((triggerMask & INPUT_BIT_CANCEL) != 0)
	{
		state.isBlessingMenuOpen = false;
		return;
	}

	// 項目選択（W/S / 十字キー上下）
	if ((triggerMask & INPUT_BIT_UP) != 0)
	{
		state.blessingMenuIndex =
			(state.blessingMenuIndex + BLESSING_MENU_ITEM_COUNT - 1) % BLESSING_MENU_ITEM_COUNT;
	}
	else if ((triggerMask & INPUT_BIT_DOWN) != 0)
	{
		state.blessingMenuIndex = (state.blessingMenuIndex + 1) % BLESSING_MENU_ITEM_COUNT;
	}

	// 決定（F / Enter / Aボタン）
	if ((triggerMask & INPUT_BIT_CONFIRM) != 0)
	{
		if (state.blessingMenuIndex == 0)
		{
			if (StatusSystem::TryLevelUp(registry, playerEntity))
			{
				state.levelUpNoticeTimer = LEVEL_UP_NOTICE_DURATION;
			}
		}
		else
		{
			state.isBlessingMenuOpen = false;
		}
	}
}