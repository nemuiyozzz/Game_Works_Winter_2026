#include "PlayerControlSystem.h"
#include "PlayerState/PlayerActions.h"
#include "PlayerState/PlayerIdleState.h"
#include "PlayerState/PlayerJumpState.h"
#include "../Component/PlayerInputComponent.h"
#include "../Component/PlayerStateComponent.h"
#include "../Component/VelocityComponent.h"
#include "../Component/TransformComponent.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "../../Engine/System/Input/KeyConfInputManager.h"
#include "PlayerState/PlayerDamageState.h"
#include "../Component/CollisionComponent.h"
#include "../Component/StatusComponent.h"
#include "../Component/EnemyComponent.h"
#include "../Component/RewardDropComponent.h"
#include "../Component/WeaponInventoryComponent.h"
#include "../Component/EffectComponent.h"
#include <EffekseerForDXLib.h>
#include "CollisionSystem.h"
#include "StatusSystem.h"
#include "EffectSystem.h"
#include "../../Scene/MainScene/SceneTitle.h"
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
	constexpr int INPUT_BIT_LEFT = 1 << 5;    // A / 左 / DPAD_LEFT
	constexpr int INPUT_BIT_RIGHT = 1 << 6;   // D / 右 / DPAD_RIGHT

	// 祝福メニュー設定関連
	constexpr int BLESSING_MENU_ITEM_COUNT = 2;    // メニュー項目数（0:レベルアップ, 1:閉じる）
	constexpr float LEVEL_UP_NOTICE_DURATION = 2.5f; // レベルアップ通知の表示時間（秒）

	// 聖杯瓶（回復）設定関連
	constexpr float FLASK_HEAL_RATIO = 0.6f;   // 最大HPに対する回復割合（60%）
	constexpr float FLASK_COOLDOWN_SEC = 1.0f; // 連続使用防止クールダウン（秒）
	constexpr int MIN_FLASK_HEAL_AMOUNT = 1;   // 最低保証回復量
}

int PlayerControlSystem::BuildBlessingInputMask(void) const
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

	const bool isCancel = (CheckHitKey(KEY_INPUT_Q) != 0) ||
		(hasPad && xinputState.Buttons[XINPUT_BUTTON_B] != 0);
	if (isCancel)
	{
		inputMask |= INPUT_BIT_CANCEL;
	}

	const bool isLeft = (CheckHitKey(KEY_INPUT_A) != 0) ||
		(CheckHitKey(KEY_INPUT_LEFT) != 0) ||
		(hasPad && xinputState.Buttons[XINPUT_BUTTON_DPAD_LEFT] != 0);
	if (isLeft)
	{
		inputMask |= INPUT_BIT_LEFT;
	}

	const bool isRight = (CheckHitKey(KEY_INPUT_D) != 0) ||
		(CheckHitKey(KEY_INPUT_RIGHT) != 0) ||
		(hasPad && xinputState.Buttons[XINPUT_BUTTON_DPAD_RIGHT] != 0);
	if (isRight)
	{
		inputMask |= INPUT_BIT_RIGHT;
	}

	return inputMask;
}

void PlayerControlSystem::PlayPlayerSe(
	EcsRegistry& registry, Entity playerEntity, SOUND_ID soundId) const
{
	if (registry.HasComponent<SoundComponent>(playerEntity))
	{
		RequestSoundPlay(registry.GetComponent<SoundComponent>(playerEntity), soundId);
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

	// ステージ外（海面下など一定高度以下）へ落下したら死亡扱いとする（ロビー・チュートリアル滞在中を除く）
	constexpr float FALL_DEATH_Y = -100.0f;
	if (!stateComponent.isLobbyMode &&
		!stateComponent.isTutorialMode &&
		stateComponent.resultState == PlayerStateComponent::RESULT_STATE::NONE)
	{
		const auto& transform = registry.GetComponent<TransformComponent>(entity);
		if (transform.position.y < FALL_DEATH_Y)
		{
			if (registry.HasComponent<StatusComponent>(entity))
			{
				registry.GetComponent<StatusComponent>(entity).currentHp = 0;
			}
			StatusSystem::TriggerGameResult(registry, PlayerStateComponent::RESULT_STATE::DEFEAT);
			return;
		}
	}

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
	UpdateRewardInteraction(registry, entity);
	UpdateSortieInteraction(registry, entity);
	UpdateTutorialProgress(registry, entity, deltaTime);
	UpdateInventoryAndWeaponSwitch(registry, entity);
	// Escキーは統合メニュー開閉に使用するため、旧タイトル確認UI呼び出しは無効化
	// UpdateTitleConfirmUi(registry, entity);

	// 全体マップ開閉トグル（Mキー / MAPイベント）
	const bool isMapPressed =
		(CheckHitKey(KEY_INPUT_M) != 0) ||
		KeyConfInputManager::GetInstance().IsPressed(L"MAP");
	if (isMapPressed && !stateComponent.prevMapKeyPressed &&
		!stateComponent.isBlessingMenuOpen &&
		!stateComponent.isRewardMenuOpen &&
		!stateComponent.isInventoryOpen &&
		!stateComponent.isTitleConfirmOpen)
	{
		stateComponent.isFullMapOpen = !stateComponent.isFullMapOpen;
		PlayPlayerSe(registry, entity, SOUND_ID::SE_MAP_OPEN);
	}
	stateComponent.prevMapKeyPressed = isMapPressed;

	if (stateComponent.isBlessingMenuOpen ||
		stateComponent.isRewardMenuOpen ||
		stateComponent.isInventoryOpen ||
		stateComponent.isTitleConfirmOpen)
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

	if (stateComponent.skillCooldownTimer > 0.0f)
	{
		stateComponent.skillCooldownTimer -= deltaTime;
		if (stateComponent.skillCooldownTimer < 0.0f)
		{
			stateComponent.skillCooldownTimer = 0.0f;
		}
	}

	if (stateComponent.artsGauge < stateComponent.maxArtsGauge)
	{
		stateComponent.artsGauge += stateComponent.artsChargeRatePerSecond * deltaTime;
		if (stateComponent.artsGauge > stateComponent.maxArtsGauge)
		{
			stateComponent.artsGauge = stateComponent.maxArtsGauge;
		}
	}

	if (stateComponent.spiritSpringCooldown > 0.0f)
	{
		stateComponent.spiritSpringCooldown -= deltaTime;
		if (stateComponent.spiritSpringCooldown < 0.0f)
		{
			stateComponent.spiritSpringCooldown = 0.0f;
		}
	}

	// 霊脈の中にいる状態でジャンプボタンを押したときだけ特大ジャンプ（霊脈ジャンプ）を発動する
	if (stateComponent.spiritSpringCooldown <= 0.0f &&
		actionFacade.CheckJumpTriggered() &&
		CollisionSystem::CheckHitByTag(registry, entity, ColliderBase::TAG::SPIRIT_SPRING))
	{
		constexpr float SPIRIT_SPRING_COOLDOWN = 1.0f;
		constexpr float SPIRIT_SPRING_JUMP_VELOCITY_Y = 285.0f;

		stateComponent.spiritSpringCooldown = SPIRIT_SPRING_COOLDOWN;
		if (stateComponent.currentState != nullptr)
		{
			stateComponent.currentState->ExitState(actionFacade);
		}
		stateComponent.currentState = std::make_shared<PlayerJumpState>();
		stateComponent.stateTimer = 0.0f;
		stateComponent.currentState->EnterState(actionFacade);

		registry.GetComponent<VelocityComponent>(entity).velocity.y = SPIRIT_SPRING_JUMP_VELOCITY_Y;
		PlayPlayerSe(registry, entity, SOUND_ID::SE_SPIRIT_SPRING);
	}

	UpdateFlaskHeal(registry, entity, deltaTime);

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

	bool isHitEnemy =
		CollisionSystem::CheckHitByTag(registry, playerEntity, ColliderBase::TAG::ENEMY_WEAPON);

	if (isHitEnemy)
	{
		PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_PLAYER_DAMAGE);
		if (registry.HasComponent<StatusComponent>(playerEntity))
		{
			auto& status = registry.GetComponent<StatusComponent>(playerEntity);
			status.currentHp -= CalcIncomingEnemyWeaponDamage(registry, playerEntity);

			if (registry.HasComponent<TransformComponent>(playerEntity))
			{
				constexpr float PLAYER_BLOOD_OFFSET_Y = 10.0f;
				constexpr float PLAYER_BLOOD_SCALE = 10.0f;
				const VECTOR playerPos = registry.GetComponent<TransformComponent>(playerEntity).position;
				const VECTOR hitPos = VAdd(playerPos, VGet(0.0f, PLAYER_BLOOD_OFFSET_Y, 0.0f));
				EffectSystem::PlayOneShotAtPosition(
					L"EFFECT_BLOOD_HIT", hitPos, VGet(PLAYER_BLOOD_SCALE, PLAYER_BLOOD_SCALE, PLAYER_BLOOD_SCALE), 1.0f);
			}

			if (status.currentHp <= 0)
			{
				status.currentHp = 0;
				StatusSystem::TriggerGameResult(registry, PlayerStateComponent::RESULT_STATE::DEFEAT);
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
	UpdateBlessingEffects(registry);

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
	state.isTouchingBlessing = false;
	state.isBlessingSealed = false;

	if (registry.HasComponent<CollisionComponent>(playerEntity))
	{
		const auto& playerCol = registry.GetComponent<CollisionComponent>(playerEntity);
		for (Entity hitEntity : playerCol.hitEntities)
		{
			if (!registry.HasComponent<CollisionComponent>(hitEntity))
			{
				continue;
			}
			const auto& hitCol = registry.GetComponent<CollisionComponent>(hitEntity);
			bool isBlessingEntity = false;
			for (const auto& col : hitCol.colliders)
			{
				if (col != nullptr && col->GetCollisionTag() == ColliderBase::TAG::BLESSING)
				{
					isBlessingEntity = true;
					break;
				}
			}
			if (!isBlessingEntity)
			{
				continue;
			}

			state.isTouchingBlessing = true;
			for (Entity aroundEntity : hitCol.hitEntities)
			{
				if (registry.HasComponent<EnemyComponent>(aroundEntity) &&
					registry.HasComponent<StatusComponent>(aroundEntity) &&
					registry.GetComponent<StatusComponent>(aroundEntity).currentHp > 0)
				{
					state.isBlessingSealed = true;
					break;
				}
			}
			break;
		}
	}

	// 敵が周囲におらず祝福に触れた瞬間のみ、HP・スタミナを全回復する
	if (!state.wasTouchingBlessing && state.isTouchingBlessing && !state.isBlessingSealed)
	{
		if (registry.HasComponent<StatusComponent>(playerEntity))
		{
			StatusComponent& status = registry.GetComponent<StatusComponent>(playerEntity);
			status.currentHp = status.maxHp;
		}
		state.stamina = state.maxStamina;
		state.flaskCount = state.maxFlaskCount;
		PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_BLESSING_HEAL);
	}

	const int currentMask = BuildBlessingInputMask();
	const int triggerMask = currentMask & (~state.prevBlessingInputMask);
	state.prevBlessingInputMask = currentMask;

	// 祝福から離れた、または周囲の敵によって封印されている場合はメニューを閉じる
	if (!state.isTouchingBlessing || state.isBlessingSealed)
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
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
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
		PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
	}
	else if ((triggerMask & INPUT_BIT_DOWN) != 0)
	{
		state.blessingMenuIndex = (state.blessingMenuIndex + 1) % BLESSING_MENU_ITEM_COUNT;
		PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
	}

	// 決定（F / Enter / Aボタン）
	if ((triggerMask & INPUT_BIT_CONFIRM) != 0)
	{
		if (state.blessingMenuIndex == 0)
		{
			if (StatusSystem::TryLevelUp(registry, playerEntity))
			{
				state.levelUpNoticeTimer = LEVEL_UP_NOTICE_DURATION;
				PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_LEVEL_UP);
			}
		}
		else
		{
			state.isBlessingMenuOpen = false;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_CANCEL);
		}
	}
}

void PlayerControlSystem::UpdateRewardInteraction(
	EcsRegistry& registry, Entity playerEntity)
{
	if (!registry.HasComponent<PlayerStateComponent>(playerEntity))
	{
		return;
	}

	PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);
	state.touchingRewardEntity = NULL_ENTITY;

	if (registry.HasComponent<CollisionComponent>(playerEntity))
	{
		const auto& playerCol = registry.GetComponent<CollisionComponent>(playerEntity);
		for (Entity hitEntity : playerCol.hitEntities)
		{
			if (registry.HasComponent<RewardDropComponent>(hitEntity))
			{
				state.touchingRewardEntity = hitEntity;
				break;
			}
		}
	}

	if (state.touchingRewardEntity == NULL_ENTITY)
	{
		state.isRewardMenuOpen = false;
		return;
	}

	const int currentMask = BuildBlessingInputMask();
	const int triggerMask = currentMask & (~state.prevRewardInputMask);
	state.prevRewardInputMask = currentMask;

	if (!state.isRewardMenuOpen)
	{
		if (!state.isBlessingMenuOpen && !state.isInventoryOpen &&
			(triggerMask & INPUT_BIT_ACTION) != 0)
		{
			state.isRewardMenuOpen = true;
			state.rewardMenuIndex = 0;
			state.isFullMapOpen = false;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_REWARD_OPEN);
		}
		return;
	}

	if ((triggerMask & INPUT_BIT_CANCEL) != 0)
	{
		state.isRewardMenuOpen = false;
		PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_CANCEL);
		return;
	}

	if ((triggerMask & INPUT_BIT_UP) != 0)
	{
		state.rewardMenuIndex =
			(state.rewardMenuIndex + RewardDropComponent::CHOICE_COUNT - 1) %
			RewardDropComponent::CHOICE_COUNT;
		PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
	}
	else if ((triggerMask & INPUT_BIT_DOWN) != 0)
	{
		state.rewardMenuIndex =
			(state.rewardMenuIndex + 1) % RewardDropComponent::CHOICE_COUNT;
		PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
	}

	if ((triggerMask & INPUT_BIT_CONFIRM) != 0)
	{
		const auto& reward = registry.GetComponent<RewardDropComponent>(state.touchingRewardEntity);
		const int chosenWeaponId = reward.candidateWeaponIds[state.rewardMenuIndex];

		if (chosenWeaponId >= 0 && registry.HasComponent<WeaponInventoryComponent>(playerEntity))
		{
			auto& inventory = registry.GetComponent<WeaponInventoryComponent>(playerEntity);
			bool stored = false;
			for (int i = 0; i < WeaponInventoryComponent::SLOT_COUNT_PER_HAND; ++i)
			{
				if (inventory.rightSlots[i].weaponId < 0)
				{
					inventory.rightSlots[i].weaponId = chosenWeaponId;
					inventory.activeRightIndex = i;
					stored = true;
					break;
				}
			}
			if (!stored)
			{
				for (int i = 0; i < WeaponInventoryComponent::SLOT_COUNT_PER_HAND; ++i)
				{
					if (inventory.leftSlots[i].weaponId < 0)
					{
						inventory.leftSlots[i].weaponId = chosenWeaponId;
						inventory.activeLeftIndex = i;
						stored = true;
						break;
					}
				}
			}
			if (!stored)
			{
				inventory.rightSlots[inventory.activeRightIndex].weaponId = chosenWeaponId;
			}
		}

		const Entity consumedReward = state.touchingRewardEntity;
		if (registry.HasComponent<EffectComponent>(consumedReward))
		{
			const auto& effect = registry.GetComponent<EffectComponent>(consumedReward);
			if (effect.playHandle != -1)
			{
				StopEffekseer3DEffect(effect.playHandle);
			}
		}
		state.touchingRewardEntity = NULL_ENTITY;
		state.isRewardMenuOpen = false;
		PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
		registry.DestroyEntity(consumedReward);
	}
}

void PlayerControlSystem::UpdateSortieInteraction(EcsRegistry& registry, Entity playerEntity)
{
	if (!registry.HasComponent<PlayerStateComponent>(playerEntity))
	{
		return;
	}

	PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);
	state.isTouchingRoundtable = false;
	state.isTouchingTutorialDoor = false;

	if (!state.isLobbyMode || state.isSortieRequested || state.isTutorialRequested)
	{
		return;
	}

	if (registry.HasComponent<CollisionComponent>(playerEntity))
	{
		const auto& playerCol = registry.GetComponent<CollisionComponent>(playerEntity);
		for (Entity hitEntity : playerCol.hitEntities)
		{
			if (!registry.HasComponent<CollisionComponent>(hitEntity))
			{
				continue;
			}
			const auto& hitCol = registry.GetComponent<CollisionComponent>(hitEntity);
			for (const auto& col : hitCol.colliders)
			{
				if (col == nullptr)
				{
					continue;
				}
				if (col->GetCollisionTag() == ColliderBase::TAG::ROUNDTABLE)
				{
					state.isTouchingRoundtable = true;
				}
				else if (col->GetCollisionTag() == ColliderBase::TAG::TUTORIAL_DOOR)
				{
					state.isTouchingTutorialDoor = true;
				}
			}
		}
	}

	const int inputMask = BuildBlessingInputMask();
	const bool isActionPressed = (inputMask & INPUT_BIT_ACTION) != 0;
	static bool prevSortieActionPressed = false;
	const bool isActionTriggered = (isActionPressed && !prevSortieActionPressed);
	prevSortieActionPressed = isActionPressed;

	if (isActionTriggered && !state.isTitleConfirmOpen && !state.isInventoryOpen)
	{
		if (state.isTouchingRoundtable)
		{
			state.isSortieRequested = true;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
		}
		else if (state.isTouchingTutorialDoor)
		{
			state.isTutorialRequested = true;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
		}
	}
}

void PlayerControlSystem::UpdateTutorialProgress(
	EcsRegistry& registry, Entity playerEntity, float deltaTime)
{
	if (!registry.HasComponent<PlayerStateComponent>(playerEntity))
	{
		return;
	}

	PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);
	if (!state.isTutorialMode || state.currentState == nullptr)
	{
		return;
	}

	const IPlayerState::STATE_ID stateId = state.currentState->GetStateId();
	using STEP = PlayerStateComponent::TUTORIAL_STEP;

	switch (state.tutorialStep)
	{
	case STEP::MOVE:
		if (stateId == IPlayerState::STATE_ID::MOVE ||
			stateId == IPlayerState::STATE_ID::SPRINT)
		{
			state.tutorialStepTimer += deltaTime;
			constexpr float TUTORIAL_MOVE_REQUIRED_SECONDS = 1.0f;
			if (state.tutorialStepTimer >= TUTORIAL_MOVE_REQUIRED_SECONDS)
			{
				state.tutorialStep = STEP::EVADE;
				state.tutorialStepTimer = 0.0f;
				PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
			}
		}
		break;

	case STEP::EVADE:
		if (stateId == IPlayerState::STATE_ID::EVADE)
		{
			state.tutorialStep = STEP::ATTACK;
			state.tutorialStepTimer = 0.0f;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
		}
		break;

	case STEP::ATTACK:
		if (stateId == IPlayerState::STATE_ID::ATTACK_COMBO ||
			stateId == IPlayerState::STATE_ID::DUAL_ATTACK)
		{
			state.tutorialStep = STEP::SKILL;
			state.tutorialStepTimer = 0.0f;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
		}
		break;

	case STEP::SKILL:
		if (stateId == IPlayerState::STATE_ID::CLAW_AIM ||
			stateId == IPlayerState::STATE_ID::CLAW_DASH_ATTACK)
		{
			state.tutorialStep = STEP::ARTS;
			state.tutorialStepTimer = 0.0f;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
		}
		break;

	case STEP::ARTS:
		if (stateId == IPlayerState::STATE_ID::ARTS_PREP ||
			stateId == IPlayerState::STATE_ID::ARTS)
		{
			state.tutorialStep = STEP::DEFEAT_ENEMY;
			state.tutorialStepTimer = 0.0f;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
		}
		break;

	default:
		break;
	}
}

void PlayerControlSystem::UpdateInventoryAndWeaponSwitch(
	EcsRegistry& registry, Entity playerEntity)
{
	if (!registry.HasComponent<PlayerStateComponent>(playerEntity) ||
		!registry.HasComponent<WeaponInventoryComponent>(playerEntity))
	{
		return;
	}

	PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);
	WeaponInventoryComponent& inventory =
		registry.GetComponent<WeaponInventoryComponent>(playerEntity);

	XINPUT_STATE xinputState{};
	const bool hasPad = (GetJoypadXInputState(DX_INPUT_PAD1, &xinputState) == 0);
	const bool isMenuTogglePressed =
		(CheckHitKey(KEY_INPUT_ESCAPE) != 0) ||
		(hasPad && xinputState.Buttons[XINPUT_BUTTON_START] != 0);

	bool isJustOpened = false;

	if (isMenuTogglePressed && !state.prevTabPressed &&
		!state.isBlessingMenuOpen && !state.isRewardMenuOpen)
	{
		if (state.isFullMapOpen)
		{
			state.isFullMapOpen = false;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_CANCEL);
		}
		else
		{
			state.isInventoryOpen = !state.isInventoryOpen;
			state.inventorySelectedRow = -1;
			state.inventorySelectedCol = -1;
			if (state.isInventoryOpen)
			{
				isJustOpened = true;
				// 開くときは必ずインベントリタブから表示する
				state.currentMenuTab = PlayerStateComponent::MENU_TAB::INVENTORY;
				state.systemMenuIndex = 0;
				state.isTitleConfirmOpen = false;
				PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
			}
			else
			{
				PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_CANCEL);
			}
		}
	}
	state.prevTabPressed = isMenuTogglePressed;

	const int currentMask = BuildBlessingInputMask();
	const int triggerMask = currentMask & (~state.prevInventoryInputMask);
	state.prevInventoryInputMask = currentMask;

	if (state.isInventoryOpen)
	{
		if (!isJustOpened && (triggerMask & INPUT_BIT_CANCEL) != 0)
		{
			state.isInventoryOpen = false;
			state.inventorySelectedRow = -1;
			state.inventorySelectedCol = -1;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_CANCEL);
			return;
		}

		// タブ切り替え（KB: F1 / F2、Pad: LB / RB）
		const bool isLeftTabPressed =
			(CheckHitKey(KEY_INPUT_F1) != 0) ||
			(hasPad && xinputState.Buttons[XINPUT_BUTTON_LEFT_SHOULDER] != 0);
		const bool isRightTabPressed =
			(CheckHitKey(KEY_INPUT_F2) != 0) ||
			(hasPad && xinputState.Buttons[XINPUT_BUTTON_RIGHT_SHOULDER] != 0);

		const bool isLeftTabTrigger = isLeftTabPressed && !state.prevMenuTabLeftPressed;
		const bool isRightTabTrigger = isRightTabPressed && !state.prevMenuTabRightPressed;
		state.prevMenuTabLeftPressed = isLeftTabPressed;
		state.prevMenuTabRightPressed = isRightTabPressed;

		constexpr int TAB_COUNT = static_cast<int>(PlayerStateComponent::MENU_TAB::COUNT);
		int tabIndex = static_cast<int>(state.currentMenuTab);

		if (isLeftTabTrigger)
		{
			tabIndex = (tabIndex - 1 + TAB_COUNT) % TAB_COUNT;
			state.currentMenuTab = static_cast<PlayerStateComponent::MENU_TAB>(tabIndex);
			state.inventorySelectedRow = -1;
			state.inventorySelectedCol = -1;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
		}
		else if (isRightTabTrigger)
		{
			tabIndex = (tabIndex + 1) % TAB_COUNT;
			state.currentMenuTab = static_cast<PlayerStateComponent::MENU_TAB>(tabIndex);
			state.inventorySelectedRow = -1;
			state.inventorySelectedCol = -1;
			PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
		}

		if (state.currentMenuTab == PlayerStateComponent::MENU_TAB::INVENTORY)
		{
			if ((triggerMask & INPUT_BIT_UP) != 0 || (triggerMask & INPUT_BIT_DOWN) != 0)
			{
				state.inventoryCursorRow = (state.inventoryCursorRow + 1) % 2;
				PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
			}
			if ((triggerMask & INPUT_BIT_LEFT) != 0)
			{
				state.inventoryCursorCol =
					(state.inventoryCursorCol + WeaponInventoryComponent::SLOT_COUNT_PER_HAND - 1) %
					WeaponInventoryComponent::SLOT_COUNT_PER_HAND;
				PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
			}
			else if ((triggerMask & INPUT_BIT_RIGHT) != 0)
			{
				state.inventoryCursorCol =
					(state.inventoryCursorCol + 1) % WeaponInventoryComponent::SLOT_COUNT_PER_HAND;
				PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
			}

			if ((triggerMask & INPUT_BIT_CONFIRM) != 0)
			{
				if (state.inventorySelectedRow == -1)
				{
					state.inventorySelectedRow = state.inventoryCursorRow;
					state.inventorySelectedCol = state.inventoryCursorCol;
					PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
				}
				else if (state.inventorySelectedRow == state.inventoryCursorRow &&
					state.inventorySelectedCol == state.inventoryCursorCol)
				{
					// 同じスロットを再決定したらアクティブ装備スロットを切り替え
					if (state.inventoryCursorRow == 0)
					{
						inventory.activeRightIndex = state.inventoryCursorCol;
					}
					else
					{
						inventory.activeLeftIndex = state.inventoryCursorCol;
					}
					state.inventorySelectedRow = -1;
					state.inventorySelectedCol = -1;
					PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_WEAPON_SWAP);
				}
				else
				{
					int& srcWeaponId = (state.inventorySelectedRow == 0)
						? inventory.rightSlots[state.inventorySelectedCol].weaponId
						: inventory.leftSlots[state.inventorySelectedCol].weaponId;
					int& dstWeaponId = (state.inventoryCursorRow == 0)
						? inventory.rightSlots[state.inventoryCursorCol].weaponId
						: inventory.leftSlots[state.inventoryCursorCol].weaponId;
					std::swap(srcWeaponId, dstWeaponId);
					state.inventorySelectedRow = -1;
					state.inventorySelectedCol = -1;
					PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_WEAPON_SWAP);
				}
			}
		}
		else if (state.currentMenuTab == PlayerStateComponent::MENU_TAB::SYSTEM)
		{
			constexpr int SYSTEM_ITEM_COUNT = 4; // 0:音量, 1:画面, 2:キー, 3:タイトルへ戻る
			if ((triggerMask & INPUT_BIT_UP) != 0)
			{
				state.systemMenuIndex =
					(state.systemMenuIndex - 1 + SYSTEM_ITEM_COUNT) % SYSTEM_ITEM_COUNT;
				PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
			}
			else if ((triggerMask & INPUT_BIT_DOWN) != 0)
			{
				state.systemMenuIndex = (state.systemMenuIndex + 1) % SYSTEM_ITEM_COUNT;
				PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_MOVE);
			}
			else if ((triggerMask & INPUT_BIT_CONFIRM) != 0)
			{
				PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_UI_SELECT);
				switch (state.systemMenuIndex)
				{
				case 0:
					// ステップ3で作成予定：SceneManager::GetInstance().PushScene(std::make_shared<SceneAudioConfig>());
					break;
				case 1:
					// ステップ4で作成予定：SceneManager::GetInstance().PushScene(std::make_shared<SceneDisplayConfig>());
					break;
				case 2:
					// ステップ4で作成予定：SceneManager::GetInstance().PushScene(std::make_shared<SceneKeyConfig>());
					break;
				case 3:
					state.isInventoryOpen = false;
					SceneManager::GetInstance().ChangeScene(std::make_shared<SceneTitle>());
					break;
				default:
					break;
				}
			}
		}
		return;
	}

	// 通常時のみホイール上下 / 十字キー左右で右手・左手武器を切り替え
	if (state.isBlessingMenuOpen || state.isRewardMenuOpen)
	{
		return;
	}

	const int wheelVol = GetMouseWheelRotVol();
	const bool dpadRight = hasPad && (xinputState.Buttons[XINPUT_BUTTON_DPAD_RIGHT] != 0);
	const bool dpadLeft = hasPad && (xinputState.Buttons[XINPUT_BUTTON_DPAD_LEFT] != 0);

	if (wheelVol > 0 || (dpadRight && !state.prevDpadRightPressed))
	{
		inventory.activeRightIndex =
			(inventory.activeRightIndex + 1) % WeaponInventoryComponent::SLOT_COUNT_PER_HAND;
		PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_WEAPON_SWAP);
	}
	if (wheelVol < 0 || (dpadLeft && !state.prevDpadLeftPressed))
	{
		inventory.activeLeftIndex =
			(inventory.activeLeftIndex + 1) % WeaponInventoryComponent::SLOT_COUNT_PER_HAND;
		PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_WEAPON_SWAP);
	}

	state.prevDpadRightPressed = dpadRight;
	state.prevDpadLeftPressed = dpadLeft;
}

void PlayerControlSystem::UpdateTitleConfirmUi(
	EcsRegistry& registry, Entity playerEntity)
{
	if (!registry.HasComponent<PlayerStateComponent>(playerEntity))
	{
		return;
	}

	PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);
	const bool isEscPressed = (CheckHitKey(KEY_INPUT_ESCAPE) != 0);
	const bool isEscTriggered = (isEscPressed && !state.prevEscPressed);
	state.prevEscPressed = isEscPressed;

	if (!state.isTitleConfirmOpen)
	{
		if (isEscTriggered)
		{
			if (state.isFullMapOpen)
			{
				state.isFullMapOpen = false;
			}
			else if (!state.isBlessingMenuOpen &&
				!state.isRewardMenuOpen &&
				!state.isInventoryOpen)
			{
				state.isTitleConfirmOpen = true;
				state.titleConfirmIndex = 1; // 誤操作防止のため初期選択は「いいえ」
			}
		}
		return;
	}

	const int currentMask = BuildBlessingInputMask();
	const int triggerMask = currentMask & (~state.prevTitleConfirmInputMask);
	state.prevTitleConfirmInputMask = currentMask;

	if (isEscTriggered || (triggerMask & INPUT_BIT_CANCEL) != 0)
	{
		state.isTitleConfirmOpen = false;
		return;
	}

	if ((triggerMask & INPUT_BIT_LEFT) != 0 ||
		(triggerMask & INPUT_BIT_RIGHT) != 0 ||
		(triggerMask & INPUT_BIT_UP) != 0 ||
		(triggerMask & INPUT_BIT_DOWN) != 0)
	{
		state.titleConfirmIndex = (state.titleConfirmIndex + 1) % 2;
	}

	if ((triggerMask & INPUT_BIT_CONFIRM) != 0)
	{
		if (state.titleConfirmIndex == 0)
		{
			state.isTitleConfirmOpen = false;
			SceneManager::GetInstance().ChangeScene(std::make_shared<SceneTitle>());
		}
		else
		{
			state.isTitleConfirmOpen = false;
		}
	}
}

void PlayerControlSystem::UpdateFlaskHeal(
	EcsRegistry& registry, Entity playerEntity, float deltaTime)
{
	if (!registry.HasComponent<PlayerStateComponent>(playerEntity) ||
		!registry.HasComponent<StatusComponent>(playerEntity))
	{
		return;
	}

	PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);

	if (state.flaskCooldownTimer > 0.0f)
	{
		state.flaskCooldownTimer -= deltaTime;

		if (state.flaskCooldownTimer < 0.0f)
		{
			state.flaskCooldownTimer = 0.0f;
		}
	}

	if (!KeyConfInputManager::GetInstance().IsTriggerDown(L"HEAL"))
	{
		return;
	}

	StatusComponent& status = registry.GetComponent<StatusComponent>(playerEntity);

	if (state.flaskCooldownTimer > 0.0f ||
		state.flaskCount <= 0 ||
		status.currentHp <= 0 ||
		status.currentHp >= status.maxHp)
	{
		return;
	}

	const int healAmount = (std::max)(MIN_FLASK_HEAL_AMOUNT, static_cast<int>(static_cast<float>(status.maxHp) * FLASK_HEAL_RATIO));

	status.currentHp = (std::min)(status.maxHp, status.currentHp + healAmount);
	state.flaskCount--;
	state.flaskCooldownTimer = FLASK_COOLDOWN_SEC;
	PlayPlayerSe(registry, playerEntity, SOUND_ID::SE_BLESSING_HEAL);
}

void PlayerControlSystem::UpdateBlessingEffects(EcsRegistry& registry)
{
	auto entities = registry.GetEntitiesWith<CollisionComponent, EffectComponent>();

	for (Entity entity : entities)
	{
		const auto& colComp = registry.GetComponent<CollisionComponent>(entity);
		bool isBlessing = false;

		for (const auto& col : colComp.colliders)
		{
			if (col != nullptr && col->GetCollisionTag() == ColliderBase::TAG::BLESSING)
			{
				isBlessing = true;
				break;
			}
		}

		if (!isBlessing)
		{
			continue;
		}

		bool hasAliveEnemy = false;

		for (Entity hitEntity : colComp.hitEntities)
		{
			if (registry.HasComponent<EnemyComponent>(hitEntity) &&
				registry.HasComponent<StatusComponent>(hitEntity) &&
				registry.GetComponent<StatusComponent>(hitEntity).currentHp > 0)
			{
				hasAliveEnemy = true;
				break;
			}
		}

		EffectComponent& effect = registry.GetComponent<EffectComponent>(entity);

		if (hasAliveEnemy)
		{
			effect.isLoop = false;
			effect.isPlayRequested = false;

			if (effect.playHandle != -1)
			{
				StopEffekseer3DEffect(effect.playHandle);
				effect.playHandle = -1;
			}
		}
		else if (!effect.isLoop)
		{
			effect.isLoop = true;
			effect.isPlayRequested = true;
		}
	}
}

int PlayerControlSystem::CalcIncomingEnemyWeaponDamage(
	EcsRegistry& registry, Entity playerEntity) const
{
	constexpr int NORMAL_ENEMY_DAMAGE = 10;
	constexpr int MINI_BOSS_DAMAGE = 20;
	constexpr int BOSS_DAMAGE = 35;
	constexpr float NEARBY_ATTACKER_RANGE_SQ = 260.0f * 260.0f;

	if (!registry.HasComponent<TransformComponent>(playerEntity))
	{
		return NORMAL_ENEMY_DAMAGE;
	}

	const VECTOR playerPos = registry.GetComponent<TransformComponent>(playerEntity).position;
	int maxDamage = NORMAL_ENEMY_DAMAGE;

	auto enemies = registry.GetEntitiesWith<EnemyComponent, TransformComponent, StatusComponent>();
	for (Entity enemy : enemies)
	{
		const auto& enemyStatus = registry.GetComponent<StatusComponent>(enemy);
		if (enemyStatus.currentHp <= 0)
		{
			continue;
		}

		const VECTOR& enemyPos = registry.GetComponent<TransformComponent>(enemy).position;
		const float dx = enemyPos.x - playerPos.x;
		const float dz = enemyPos.z - playerPos.z;

		if ((dx * dx) + (dz * dz) > NEARBY_ATTACKER_RANGE_SQ)
		{
			continue;
		}

		const auto& enemyComp = registry.GetComponent<EnemyComponent>(enemy);
		if (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS)
		{
			maxDamage = (std::max)(maxDamage, BOSS_DAMAGE);
		}
		else if (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS)
		{
			maxDamage = (std::max)(maxDamage, MINI_BOSS_DAMAGE);
		}
	}

	return maxDamage;
}
