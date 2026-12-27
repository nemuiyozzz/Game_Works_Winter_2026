#include "../../../Pch.h"
#include "PlayerActions.h"
#include <cmath>
#include "../../../Engine/System/Input/KeyConfInputManager.h"
#include "../../../Engine/Utility/UtilityMath.h"
#include "../../../Common/Quaternion.h"
#include "../../Component/TransformComponent.h"
#include "../../Component/VelocityComponent.h"
#include "../../Component/CameraComponent.h"
#include "../../Component/StatusComponent.h"
#include "../../Component/PlayerInputComponent.h"
#include "../../Component/PlayerStateComponent.h"
#include "../../Component/EnemyComponent.h"
#include "../../Component/CollisionComponent.h"
#include "../AnimationSystem.h"
#include "../PlayerControlSystem.h"
#include "../CollisionSystem.h"
#include "../../Component/SoundComponent.h"
#include "../../Component/WeaponInventoryComponent.h"
#include "../../Component/WeaponComponent.h"
#include "../../Component/ModelComponent.h"
#include "../../Component/DamageAreaComponent.h"
#include "../../Component/HierarchyComponent.h"
#include "../StatusSystem.h"
#include "../EffectSystem.h"
#include "../../../Engine/Physics/Collider/ColliderModel.h"
#include "../../../Engine/Physics/Collider/ColliderBox.h"
#include "../../../Engine/System/Time/TimeManager.h"
#include <algorithm>

namespace
{
	// 移動倍率・物理判定関連定数
	constexpr float SPRINT_SPEED_MULTIPLIER = 1.75f; // 通常移動に対する疾走速度倍率
	constexpr float EVADE_SPEED_MULTIPLIER = 0.75f;  // 通常移動に対する回避ステップ倍率
	constexpr float ROTATION_SMOOTHNESS = 0.2f;      // 回転補間の滑らかさ
	constexpr float GROUNDED_VELOCITY_EPSILON = 0.5f;// 接地とみなすY速度の許容誤差
	constexpr float STAMINA_RECOVERY_DELAY = 0.8f;   // スタミナ消費後の回復待機秒数

	// アニメーションブレンド時間関連
	constexpr float BLEND_TIME_IDLE = 0.15f;         // 待機アニメーションのブレンド値
	constexpr float BLEND_TIME_MOVE = 0.15f;         // 移動アニメーションのブレンド値
	constexpr float BLEND_TIME_SPRINT = 0.10f;       // 疾走アニメーションのブレンド値
	constexpr float BLEND_TIME_JUMP = 0.20f;         // ジャンプアニメーションのブレンド値
	constexpr float BLEND_TIME_EVADE = 0.15f;        // 回避アニメーションのブレンド値
	constexpr float BLEND_TIME_ATTACK = 0.10f;       // 攻撃アニメーションのブレンド値
	constexpr float BLEND_TIME_DAMAGE = 0.10f;       // ダメージアニメーションのブレンド値
}

PlayerActions::PlayerActions(EcsRegistry& registry, Entity entity)
	: registry_(registry)
	, entity_(entity)
{
}

bool PlayerActions::CheckMoveInput(void) const
{
	VECTOR moveDirection = GetInputMoveDirection(); // 入力方向ベクトル
	return (VSize(moveDirection) > 0.0f);
}

bool PlayerActions::CheckSprintHeld(void) const
{
	return IsSprinting();
}

bool PlayerActions::CheckSprintTriggered(void) const
{
	return KeyConfInputManager::GetInstance().IsTriggerDown(L"SPRINT");
}

void PlayerActions::SetSprinting(bool isSprinting)
{
	if (registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		registry_.GetComponent<PlayerStateComponent>(entity_).isSprinting = isSprinting;
	}
}

bool PlayerActions::IsSprinting(void) const
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return false;
	}
	return registry_.GetComponent<PlayerStateComponent>(entity_).isSprinting;
}

bool PlayerActions::CheckJumpTriggered(void) const
{
	return KeyConfInputManager::GetInstance().IsTriggerDown(L"JUMP");
}

bool PlayerActions::CheckAttackTriggered(void) const
{
	return KeyConfInputManager::GetInstance().IsTriggerDown(L"ATTACK_RIGHT");
}

bool PlayerActions::CheckLeftAttackTriggered(void) const
{
	return KeyConfInputManager::GetInstance().IsTriggerDown(L"ATTACK_LEFT");
}

bool PlayerActions::CheckEvadeTriggered(void) const
{
	return KeyConfInputManager::GetInstance().IsTriggerDown(L"DODGE");
}

bool PlayerActions::CheckSkillTriggered(void) const
{
	return KeyConfInputManager::GetInstance().IsTriggerDown(L"SKILL");
}

bool PlayerActions::CheckSkillHeld(void) const
{
	return KeyConfInputManager::GetInstance().IsPressed(L"SKILL");
}

bool PlayerActions::CheckArtsTriggered(void) const
{
	return KeyConfInputManager::GetInstance().IsTriggerDown(L"ARTS");
}

bool PlayerActions::CheckArtsHeld(void) const
{
	return KeyConfInputManager::GetInstance().IsPressed(L"ARTS");
}

bool PlayerActions::CanUseSkill(void) const
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return false;
	}
	return registry_.GetComponent<PlayerStateComponent>(entity_).skillCooldownTimer <= 0.0f;
}

void PlayerActions::StartSkillCooldown(void)
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return;
	}
	PlayerStateComponent& state = registry_.GetComponent<PlayerStateComponent>(entity_);
	state.skillCooldownTimer = state.skillMaxCooldown;
}

bool PlayerActions::CanUseArts(void) const
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return false;
	}
	const PlayerStateComponent& state = registry_.GetComponent<PlayerStateComponent>(entity_);
	return state.artsGauge >= state.maxArtsGauge;
}

void PlayerActions::ConsumeArtsGauge(float consumeRatio)
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return;
	}
	PlayerStateComponent& state = registry_.GetComponent<PlayerStateComponent>(entity_);
	state.artsGauge -= state.maxArtsGauge * std::clamp(consumeRatio, 0.0f, 1.0f);
	if (state.artsGauge < 0.0f)
	{
		state.artsGauge = 0.0f;
	}
}

bool PlayerActions::MoveNormal(void)
{
	if (!registry_.HasComponent<PlayerInputComponent>(entity_))
	{
		return false;
	}
	const PlayerInputComponent& inputInfo =
		registry_.GetComponent<PlayerInputComponent>(entity_);
	return ApplyCameraRelativeMovement(inputInfo.moveSpeed);
}

bool PlayerActions::MoveSprint(void)
{
	if (!registry_.HasComponent<PlayerInputComponent>(entity_))
	{
		return false;
	}
	const PlayerInputComponent& inputInfo =
		registry_.GetComponent<PlayerInputComponent>(entity_);
	return ApplyCameraRelativeMovement(inputInfo.moveSpeed * SPRINT_SPEED_MULTIPLIER);
}

void PlayerActions::MoveInAir(void)
{
	if (!registry_.HasComponent<PlayerInputComponent>(entity_))
	{
		return;
	}
	const PlayerInputComponent& inputInfo =
		registry_.GetComponent<PlayerInputComponent>(entity_);
	float speedMultiplier = CheckSprintHeld() ? SPRINT_SPEED_MULTIPLIER : 1.0f; // 速度倍率
	ApplyCameraRelativeMovement(inputInfo.moveSpeed * speedMultiplier);
}

void PlayerActions::ExecuteEvadeStep(void)
{
	if (!registry_.HasComponent<PlayerInputComponent>(entity_))
	{
		return;
	}
	const PlayerInputComponent& inputInfo =
		registry_.GetComponent<PlayerInputComponent>(entity_);
	float evadeSpeed = inputInfo.moveSpeed * EVADE_SPEED_MULTIPLIER; // 回避ステップ速度

	if (!ApplyCameraRelativeMovement(evadeSpeed))
	{
		ExecuteForwardStep(EVADE_SPEED_MULTIPLIER);
	}
	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_EVADE);
	}
}

void PlayerActions::ExecuteForwardStep(float forwardSpeedRatio)
{
	if (!registry_.HasComponent<TransformComponent>(entity_) ||
		!registry_.HasComponent<VelocityComponent>(entity_) ||
		!registry_.HasComponent<PlayerInputComponent>(entity_))
	{
		return;
	}

	const TransformComponent& transform =
		registry_.GetComponent<TransformComponent>(entity_);
	const PlayerInputComponent& inputInfo =
		registry_.GetComponent<PlayerInputComponent>(entity_);
	VelocityComponent& velocityData =
		registry_.GetComponent<VelocityComponent>(entity_);

	float stepSpeed = inputInfo.moveSpeed * forwardSpeedRatio; // 踏み込み速度
	float forwardAngle = transform.rotationEuler.y - DX_PI_F;  // モデルの正面角度
	velocityData.velocity.x = std::sinf(forwardAngle) * stepSpeed;
	velocityData.velocity.z = std::cosf(forwardAngle) * stepSpeed;
}

void PlayerActions::DecelerateHorizontalMovement(float decelerationRate)
{
	if (!registry_.HasComponent<VelocityComponent>(entity_))
	{
		return;
	}

	VelocityComponent& velocityData =
		registry_.GetComponent<VelocityComponent>(entity_);
	velocityData.velocity.x *= decelerationRate;
	velocityData.velocity.z *= decelerationRate;
}

void PlayerActions::StopHorizontalMovement(void)
{
	if (!registry_.HasComponent<VelocityComponent>(entity_))
	{
		return;
	}

	VelocityComponent& velocityData =
		registry_.GetComponent<VelocityComponent>(entity_);
	velocityData.velocity.x = 0.0f;
	velocityData.velocity.z = 0.0f;
}

void PlayerActions::ExecuteJumpVelocity(void)
{
	if (!registry_.HasComponent<PlayerInputComponent>(entity_) ||
		!registry_.HasComponent<VelocityComponent>(entity_))
	{
		return;
	}

	const PlayerInputComponent& inputInfo =
		registry_.GetComponent<PlayerInputComponent>(entity_);
	VelocityComponent& velocityData =
		registry_.GetComponent<VelocityComponent>(entity_);

	velocityData.velocity.y = inputInfo.jumpPower;
	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_JUMP);
	}
}

void PlayerActions::ExecuteDownwardDive(float downwardSpeedRatio)
{
	if (!registry_.HasComponent<PlayerInputComponent>(entity_) ||
		!registry_.HasComponent<VelocityComponent>(entity_))
	{
		return;
	}

	const PlayerInputComponent& inputInfo =
		registry_.GetComponent<PlayerInputComponent>(entity_);
	VelocityComponent& velocityData =
		registry_.GetComponent<VelocityComponent>(entity_);

	velocityData.velocity.y = -std::abs(inputInfo.jumpPower * downwardSpeedRatio);
}

bool PlayerActions::CheckGrounded(void) const
{
	if (!registry_.HasComponent<VelocityComponent>(entity_))
	{
		return true;
	}

	const VelocityComponent& velocityData =
		registry_.GetComponent<VelocityComponent>(entity_);
	if (std::abs(velocityData.velocity.y) <= GROUNDED_VELOCITY_EPSILON)
	{
		return true;
	}

	// 地面・地形モデル(TAG::STAGE)に触れていれば壁登りジャンプ可能とする（建物BUILDINGは除外）
	return CollisionSystem::CheckHitByTag(registry_, entity_, ColliderBase::TAG::STAGE);
}

bool PlayerActions::TryConsumeStamina(float cost)
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return true;
	}

	PlayerStateComponent& stateComponent =
		registry_.GetComponent<PlayerStateComponent>(entity_);
	if (stateComponent.stamina < cost)
	{
		return false;
	}

	stateComponent.stamina -= cost;
	if (stateComponent.stamina < 0.0f)
	{
		stateComponent.stamina = 0.0f;
	}
	stateComponent.staminaRecoveryDelayTimer = STAMINA_RECOVERY_DELAY;
	return true;
}

bool PlayerActions::CheckInCombat(void) const
{
	std::vector<Entity> enemies =
		registry_.GetEntitiesWith<EnemyComponent>();
	for (Entity enemyEntity : enemies)
	{
		const EnemyComponent& enemyAi =
			registry_.GetComponent<EnemyComponent>(enemyEntity);
		if (enemyAi.isPlayerDetected)
		{
			return true;
		}
	}
	return false;
}

bool PlayerActions::CheckIsLobbyMode(void) const
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return false;
	}
	return registry_.GetComponent<PlayerStateComponent>(entity_).isLobbyMode;
}

bool PlayerActions::CanTutorialEvade(void) const
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return true;
	}
	const auto& state = registry_.GetComponent<PlayerStateComponent>(entity_);
	return !state.isTutorialMode ||
		state.tutorialStep == PlayerStateComponent::TUTORIAL_STEP::EVADE ||
		state.tutorialStep >= PlayerStateComponent::TUTORIAL_STEP::DEFEAT_ENEMY;
}

bool PlayerActions::CanTutorialAttack(void) const
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return true;
	}
	const auto& state = registry_.GetComponent<PlayerStateComponent>(entity_);
	return !state.isTutorialMode ||
		state.tutorialStep == PlayerStateComponent::TUTORIAL_STEP::ATTACK ||
		state.tutorialStep >= PlayerStateComponent::TUTORIAL_STEP::DEFEAT_ENEMY;
}

bool PlayerActions::CanTutorialSkill(void) const
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return true;
	}
	const auto& state = registry_.GetComponent<PlayerStateComponent>(entity_);
	return !state.isTutorialMode ||
		state.tutorialStep == PlayerStateComponent::TUTORIAL_STEP::SKILL ||
		state.tutorialStep >= PlayerStateComponent::TUTORIAL_STEP::DEFEAT_ENEMY;
}

bool PlayerActions::CanTutorialArts(void) const
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return true;
	}
	const auto& state = registry_.GetComponent<PlayerStateComponent>(entity_);
	return !state.isTutorialMode ||
		state.tutorialStep == PlayerStateComponent::TUTORIAL_STEP::ARTS ||
		state.tutorialStep >= PlayerStateComponent::TUTORIAL_STEP::DEFEAT_ENEMY;
}

void PlayerActions::SetInvincibleTimer(float invincibleTime)
{
	if (registry_.HasComponent<StatusComponent>(entity_))
	{
		StatusComponent& status =
			registry_.GetComponent<StatusComponent>(entity_);
		status.invincibleTimer = invincibleTime;
	}
}

void PlayerActions::SetWeaponColliderActive(ATTACK_HAND hand, bool isActive)
{
	if (isActive && registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		registry_.GetComponent<PlayerStateComponent>(entity_).isLeftHandAttacking =
			(hand == ATTACK_HAND::LEFT);
	}

	Entity targetEntity = entity_;
	if (registry_.HasComponent<WeaponInventoryComponent>(entity_))
	{
		const auto& inventory = registry_.GetComponent<WeaponInventoryComponent>(entity_);
		Entity weaponEntity = (hand == ATTACK_HAND::RIGHT)
			? inventory.rightSlots[inventory.activeRightIndex].weaponEntity
			: inventory.leftSlots[inventory.activeLeftIndex].weaponEntity;
		if (weaponEntity != NULL_ENTITY)
		{
			targetEntity = weaponEntity;
		}
	}

	if (!registry_.HasComponent<CollisionComponent>(targetEntity))
	{
		return;
	}

	CollisionComponent& collision = registry_.GetComponent<CollisionComponent>(targetEntity);
	for (auto& collider : collision.colliders)
	{
		if (collider != nullptr && collider->GetCollisionTag() == ColliderBase::TAG::PLAYER_WEAPON)
		{
			collider->SetActive(isActive);
		}
	}
}

float PlayerActions::GetWeaponStaminaCost(ATTACK_HAND hand) const
{
	if (!registry_.HasComponent<WeaponInventoryComponent>(entity_))
	{
		return COST_ATTACK;
	}

	const auto& inventory = registry_.GetComponent<WeaponInventoryComponent>(entity_);
	const Entity weaponEntity = (hand == ATTACK_HAND::RIGHT)
		? inventory.rightSlots[inventory.activeRightIndex].weaponEntity
		: inventory.leftSlots[inventory.activeLeftIndex].weaponEntity;

	if (weaponEntity != NULL_ENTITY && registry_.HasComponent<WeaponComponent>(weaponEntity))
	{
		const float cost = registry_.GetComponent<WeaponComponent>(weaponEntity).staminaCost;
		if (cost > 0.0f)
		{
			return cost;
		}
	}

	return COST_ATTACK;
}

float PlayerActions::GetStateTimer(void) const
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return 0.0f;
	}
	return registry_.GetComponent<PlayerStateComponent>(entity_).stateTimer;
}

void PlayerActions::SetupComboStep(int comboStep)
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return;
	}
	PlayerStateComponent& stateComponent =
		registry_.GetComponent<PlayerStateComponent>(entity_);
	stateComponent.comboStep = comboStep;
	stateComponent.isNextComboBuffered = false;
}

void PlayerActions::SetNextComboBuffered(bool isBuffered)
{
	if (registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		registry_.GetComponent<PlayerStateComponent>(entity_).isNextComboBuffered = isBuffered;
	}
}

bool PlayerActions::CheckNextComboBuffered(void) const
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return false;
	}
	return registry_.GetComponent<PlayerStateComponent>(entity_).isNextComboBuffered;
}

bool PlayerActions::CheckAnimationEnded(void) const
{
	return AnimationSystem::IsEnd(registry_, entity_);
}

bool PlayerActions::CheckCanDualWield(void) const
{
	if (!registry_.HasComponent<WeaponInventoryComponent>(entity_))
	{
		return false;
	}

	const auto& inventory = registry_.GetComponent<WeaponInventoryComponent>(entity_);
	const Entity rightWeapon = inventory.rightSlots[inventory.activeRightIndex].weaponEntity;
	const Entity leftWeapon = inventory.leftSlots[inventory.activeLeftIndex].weaponEntity;

	if (rightWeapon == NULL_ENTITY || leftWeapon == NULL_ENTITY)
	{
		return false;
	}

	if (!registry_.HasComponent<WeaponComponent>(rightWeapon) ||
		!registry_.HasComponent<WeaponComponent>(leftWeapon))
	{
		return false;
	}

	const auto& rightComp = registry_.GetComponent<WeaponComponent>(rightWeapon);
	const auto& leftComp = registry_.GetComponent<WeaponComponent>(leftWeapon);
	return rightComp.weaponType == leftComp.weaponType;
}

void PlayerActions::PlayIdleAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::IDLE),
		true,
		BLEND_TIME_IDLE);
}

void PlayerActions::PlayMoveAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::RUN),
		true,
		BLEND_TIME_MOVE);
}

void PlayerActions::PlaySprintAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::SPRINT),
		true,
		BLEND_TIME_SPRINT);
}

void PlayerActions::PlayJumpAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::JUMP),
		false,
		BLEND_TIME_JUMP);
}

void PlayerActions::PlayJumpAttackAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::JUMP_ATTACK),
		false,
		BLEND_TIME_ATTACK
	);

	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_SWORD_SWING);
	}
}

void PlayerActions::PlayEvadeAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::DODGE_ROLL),
		false,
		BLEND_TIME_EVADE);
}

void PlayerActions::PlayAttackComboAnimation(ATTACK_HAND hand, int comboStep)
{
	int animType = static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ATTACK_COMBO_1);
	if (hand == ATTACK_HAND::LEFT)
	{
		animType = static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ATTACK_LEFT_COMBO_1);
		if (comboStep == 1)
		{
			animType = static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ATTACK_LEFT_COMBO_2);
		}
		else if (comboStep >= 2)
		{
			animType = static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ATTACK_LEFT_COMBO_3);
		}
	}
	else
	{
		if (comboStep == 1)
		{
			animType = static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ATTACK_COMBO_2);
		}
		else if (comboStep >= 2)
		{
			animType = static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ATTACK_COMBO_3);
		}
	}

	AnimationSystem::Play(
		registry_,
		entity_,
		animType,
		false,
		BLEND_TIME_ATTACK
	);
}

void PlayerActions::PlayDualSlashAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::DUAL_SLASH),
		false,
		BLEND_TIME_ATTACK
	);
}

void PlayerActions::PlayClawShotAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::CLAW_SHOT),
		false,
		BLEND_TIME_ATTACK);

	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_SKILL_CLAW);
	}
}

void PlayerActions::PlayClawDashAttackAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::CLAW_DASH_ATTACK),
		false,
		BLEND_TIME_ATTACK);

	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_SWORD_SWING);
	}
}

void PlayerActions::PlayUltimateArtsPrepAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ULTIMATE_ARTS_PREP),
		false,
		BLEND_TIME_ATTACK);

	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_ARTS_CHARGE);
	}
}

void PlayerActions::PlayUltimateArtsLockSound(void)
{
	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_ARTS_LOCK);
	}
}

void PlayerActions::PlayFootstepSound(void)
{
	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_FOOTSTEP);
	}
}

void PlayerActions::PlaySwordSwingSound(void)
{
	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_SWORD_SWING);
	}
}

float PlayerActions::GetAnimationProgress(void) const
{
	const float totalTime = AnimationSystem::GetTotalPlayTime(registry_, entity_);

	if (totalTime <= 0.0f)
	{
		return 0.0f;
	}

	const float playTime = AnimationSystem::GetPlayTime(registry_, entity_);
	return std::fmodf(playTime / totalTime, 1.0f);
}

void PlayerActions::PlayUltimateArtsAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ULTIMATE_ARTS),
		false,
		BLEND_TIME_ATTACK);
}

void PlayerActions::PlayCriticalHitAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::CRITICAL_HIT),
		false,
		BLEND_TIME_ATTACK);
}

VECTOR PlayerActions::GetForwardDirection(void) const
{
	if (!registry_.HasComponent<TransformComponent>(entity_))
	{
		return VGet(0.0f, 0.0f, 1.0f);
	}
	const TransformComponent& transform = registry_.GetComponent<TransformComponent>(entity_);
	const float forwardAngle = transform.rotationEuler.y - DX_PI_F;
	return UtilityMath::VNormalize(VGet(std::sinf(forwardAngle), 0.0f, std::cosf(forwardAngle)));
}

PlayerActions::ClawShotTarget PlayerActions::FindClawShotTarget(float maxRange) const
{
	ClawShotTarget result{};
	if (!registry_.HasComponent<TransformComponent>(entity_))
	{
		return result;
	}

	const VECTOR playerPos = registry_.GetComponent<TransformComponent>(entity_).position;

	// ロックオン中の敵が有効かつ射程内であれば最優先ターゲットにする
	auto lockOnCameras = registry_.GetEntitiesWith<CameraComponent>();
	if (!lockOnCameras.empty())
	{
		const Entity lockedEntity = registry_.GetComponent<CameraComponent>(lockOnCameras[0]).lockOnTarget;
		if (lockedEntity != NULL_ENTITY &&
			registry_.HasComponent<EnemyComponent>(lockedEntity) &&
			registry_.HasComponent<TransformComponent>(lockedEntity) &&
			registry_.HasComponent<StatusComponent>(lockedEntity) &&
			registry_.GetComponent<StatusComponent>(lockedEntity).currentHp > 0)
		{
			const VECTOR lockedPos = registry_.GetComponent<TransformComponent>(lockedEntity).position;
			if (VSize(VSub(lockedPos, playerPos)) <= maxRange)
			{
				const auto& enemyComp = registry_.GetComponent<EnemyComponent>(lockedEntity);
				result.targetType = ClawShotTarget::TARGET_TYPE::ENEMY;
				result.hasEnemy = true;
				result.isLargeEnemy =
					(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS) ||
					(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
				result.enemyEntity = lockedEntity;
				result.targetPosition = VAdd(lockedPos, VGet(0.0f, result.isLargeEnemy ? 14.0f : 7.0f, 0.0f));
				return result;
			}
		}
	}

	VECTOR searchDir = GetForwardDirection();

	// カメラ基準の移動入力があればその方向へ向けて撃つ
	VECTOR inputDir = GetInputMoveDirection();
	if (VSize(inputDir) > 0.0f)
	{
		auto cameras = registry_.GetEntitiesWith<CameraComponent>();
		float cameraAngleH = !cameras.empty()
			? registry_.GetComponent<CameraComponent>(cameras[0]).angleH
			: 0.0f;
		float cosH = std::cosf(cameraAngleH);
		float sinH = std::sinf(cameraAngleH);
		searchDir = UtilityMath::VNormalize(VGet(
			(inputDir.x * cosH) - (inputDir.z * sinH),
			0.0f,
			(inputDir.x * sinH) + (inputDir.z * cosH)));
	}

	result.targetPosition = VAdd(playerPos, VScale(searchDir, maxRange * 0.7f));

	constexpr float MIN_TARGET_COS = 0.5f; // 前方約60度以内をロック対象にする
	float bestScore = maxRange * maxRange;

	auto enemies = registry_.GetEntitiesWith<EnemyComponent, TransformComponent, StatusComponent>();
	for (Entity enemyEntity : enemies)
	{
		const StatusComponent& enemyStatus = registry_.GetComponent<StatusComponent>(enemyEntity);
		if (enemyStatus.currentHp <= 0)
		{
			continue;
		}

		const VECTOR enemyPos = registry_.GetComponent<TransformComponent>(enemyEntity).position;
		VECTOR toEnemy = VSub(enemyPos, playerPos);
		toEnemy.y = 0.0f;
		const float distSq = VDot(toEnemy, toEnemy);
		if (distSq <= 1.0f || distSq > maxRange * maxRange)
		{
			continue;
		}

		const VECTOR dirToEnemy = UtilityMath::VNormalize(toEnemy);
		if (VDot(searchDir, dirToEnemy) < MIN_TARGET_COS)
		{
			continue;
		}

		if (distSq < bestScore)
		{
			bestScore = distSq;
			const auto& enemyComp = registry_.GetComponent<EnemyComponent>(enemyEntity);
			result.targetType = ClawShotTarget::TARGET_TYPE::ENEMY;
			result.hasEnemy = true;
			result.isLargeEnemy =
				(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS) ||
				(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
			result.enemyEntity = enemyEntity;
			result.targetPosition = VAdd(enemyPos, VGet(0.0f, result.isLargeEnemy ? 14.0f : 7.0f, 0.0f));
		}
	}

	if (result.targetType == ClawShotTarget::TARGET_TYPE::NONE)
	{
		// 敵がいなければカメラ正面レイ、次にプレイヤー前方のステージ・建物との交点を検索する（短押しはなるべく遠くに刺す）
		constexpr float QUICK_STAGE_MIN_DIST = 55.0f;
		VECTOR stageHitPos{};
		float stageRayDist = 0.0f;
		VECTOR camPos{};
		VECTOR camRayDir{};
		if (CalcCameraAimRay(camPos, camRayDir))
		{
			const float camToPlayerDist = VSize(VSub(playerPos, camPos));
			const VECTOR rayStart = VAdd(camPos, VScale(camRayDir, camToPlayerDist + 4.0f));
			const VECTOR camRayEnd = VAdd(camPos, VScale(camRayDir, camToPlayerDist + maxRange));
			if (FindStageRayHit(rayStart, camRayEnd, playerPos, QUICK_STAGE_MIN_DIST, maxRange, stageHitPos, stageRayDist))
			{
				result.targetType = ClawShotTarget::TARGET_TYPE::STAGE_OBJECT;
				result.targetPosition = stageHitPos;
			}
		}

		if (result.targetType == ClawShotTarget::TARGET_TYPE::NONE)
		{
			const VECTOR chestPos = VAdd(playerPos, VGet(0.0f, 10.0f, 0.0f));
			const VECTOR forwardEnd = VAdd(chestPos, VScale(searchDir, maxRange));
			if (FindStageRayHit(chestPos, forwardEnd, playerPos, QUICK_STAGE_MIN_DIST, maxRange, stageHitPos, stageRayDist))
			{
				result.targetType = ClawShotTarget::TARGET_TYPE::STAGE_OBJECT;
				result.targetPosition = stageHitPos;
			}
		}

		if (result.targetType == ClawShotTarget::TARGET_TYPE::NONE)
		{
			const VECTOR chestPos = VAdd(playerPos, VGet(0.0f, 10.0f, 0.0f));
			const VECTOR downDir = UtilityMath::VNormalize(VAdd(searchDir, VGet(0.0f, -0.35f, 0.0f)));
			const VECTOR downEnd = VAdd(chestPos, VScale(downDir, maxRange));
			if (FindStageRayHit(chestPos, downEnd, playerPos, QUICK_STAGE_MIN_DIST, maxRange, stageHitPos, stageRayDist))
			{
				result.targetType = ClawShotTarget::TARGET_TYPE::STAGE_OBJECT;
				result.targetPosition = stageHitPos;
			}
		}
		if (result.targetType == ClawShotTarget::TARGET_TYPE::NONE)
		{
			// どのレイも直接当たらない場合は、前方140m地点の真下へレイを飛ばして必ず地面表面に吸着させる（空中には刺さない）
			const VECTOR probeCenter = VAdd(playerPos, VScale(searchDir, 140.0f));
			const VECTOR groundRayStart = VGet(probeCenter.x, playerPos.y + 150.0f, probeCenter.z);
			const VECTOR groundRayEnd = VGet(probeCenter.x, playerPos.y - 300.0f, probeCenter.z);
			if (FindStageRayHit(groundRayStart, groundRayEnd, playerPos, 10.0f, maxRange, stageHitPos, stageRayDist))
			{
				result.targetType = ClawShotTarget::TARGET_TYPE::STAGE_OBJECT;
				result.targetPosition = stageHitPos;
			}
		}
	}

	return result;
}

PlayerActions::ClawShotTarget PlayerActions::FindClawShotAimTarget(float maxRange) const
{
	ClawShotTarget result{};
	if (!registry_.HasComponent<TransformComponent>(entity_))
	{
		return result;
	}

	const VECTOR playerPos = registry_.GetComponent<TransformComponent>(entity_).position;
	VECTOR camPos = playerPos;
	VECTOR rayDir = GetForwardDirection();
	if (!CalcCameraAimRay(camPos, rayDir))
	{
		camPos = VAdd(playerPos, VScale(rayDir, -30.0f));
	}

	// カメラから前方へ飛ばすレイ（プレイヤーの背後にある地形・敵を拾わないようプレイヤー位置より前から開始）
	const float camToPlayerDist = VSize(VSub(playerPos, camPos));
	const VECTOR rayStart = VAdd(camPos, VScale(rayDir, camToPlayerDist + 4.0f));
	const float rayLength = maxRange;
	const VECTOR rayEnd = VAdd(rayStart, VScale(rayDir, rayLength));

	// カメラの水平方向を算出し、ターゲット初期値にも使う（原点0,0,0のままにしない）
	VECTOR fallbackDir = VGet(rayDir.x, 0.0f, rayDir.z);
	if (VSize(fallbackDir) <= 0.001f)
	{
		fallbackDir = GetForwardDirection();
	}
	else
	{
		fallbackDir = UtilityMath::VNormalize(fallbackDir);
	}
	result.targetPosition = VAdd(playerPos, VScale(fallbackDir, maxRange * 0.6f));

	// 地面・壁・ステージオブジェクトとの交点を検索（長押し時は近距離も狙える）
	constexpr float AIM_STAGE_MIN_DIST = 5.0f;
	float bestStageCamDist = rayLength + 1.0f;
	VECTOR stageHitPos{};
	if (FindStageRayHit(rayStart, rayEnd, playerPos, AIM_STAGE_MIN_DIST, maxRange, stageHitPos, bestStageCamDist))
	{
		result.targetType = ClawShotTarget::TARGET_TYPE::STAGE_OBJECT;
		result.targetPosition = stageHitPos;
	}
	else
	{
		// カメラ方向で直接当たらない場合は、カメラ上下角に応じた距離の地面表面へ吸着させる（空中に刺さない）
		const float probeDist = (std::max)(40.0f, (std::min)(maxRange * 0.9f, 160.0f + (rayDir.y * 200.0f)));
		const VECTOR probePos = VAdd(playerPos, VScale(fallbackDir, probeDist));
		const VECTOR groundStart = VGet(probePos.x, playerPos.y + 150.0f, probePos.z);
		const VECTOR groundEnd = VGet(probePos.x, playerPos.y - 300.0f, probePos.z);
		float dummyDist = 0.0f;
		if (FindStageRayHit(groundStart, groundEnd, playerPos, AIM_STAGE_MIN_DIST, maxRange, stageHitPos, dummyDist))
		{
			result.targetType = ClawShotTarget::TARGET_TYPE::STAGE_OBJECT;
			result.targetPosition = stageHitPos;
			bestStageCamDist = VSize(VSub(stageHitPos, rayStart));
		}
		else
		{
			bestStageCamDist = rayLength + 1.0f;
		}
	}

	// カメラレイ付近にいる敵を検索（プレイヤーより前方にいて地形ヒット点より手前なら敵を優先選択）
	float bestEnemyCamDist = bestStageCamDist;
	auto enemies = registry_.GetEntitiesWith<EnemyComponent, TransformComponent, StatusComponent>();

	for (Entity enemyEntity : enemies)
	{
		const StatusComponent& enemyStatus = registry_.GetComponent<StatusComponent>(enemyEntity);
		if (enemyStatus.currentHp <= 0)
		{
			continue;
		}

		const auto& enemyComp = registry_.GetComponent<EnemyComponent>(enemyEntity);
		const bool isLarge =
			(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS) ||
			(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
		const VECTOR enemyPos = registry_.GetComponent<TransformComponent>(enemyEntity).position;
		const VECTOR enemyCenter = VAdd(enemyPos, VGet(0.0f, isLarge ? 14.0f : 7.0f, 0.0f));

		if (VSize(VSub(enemyCenter, playerPos)) > maxRange)
		{
			continue;
		}

		const VECTOR toEnemyFromStart = VSub(enemyCenter, rayStart);
		const float proj = VDot(toEnemyFromStart, rayDir);
		if (proj <= 0.0f || proj >= bestEnemyCamDist)
		{
			continue;
		}

		const VECTOR closestOnRay = VAdd(rayStart, VScale(rayDir, proj));
		const float perpDist = VSize(VSub(enemyCenter, closestOnRay));
		const float hitRadius = isLarge ? 20.0f : 13.0f;
		if (perpDist <= hitRadius)
		{
			bestEnemyCamDist = proj;
			result.targetType = ClawShotTarget::TARGET_TYPE::ENEMY;
			result.hasEnemy = true;
			result.isLargeEnemy = isLarge;
			result.enemyEntity = enemyEntity;
			result.targetPosition = VAdd(enemyPos, VGet(0.0f, result.isLargeEnemy ? 14.0f : 7.0f, 0.0f));
		}
	}

	return result;
}

void PlayerActions::SetClawAimState(bool isAiming, const ClawShotTarget& target)
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return;
	}
	PlayerStateComponent& state = registry_.GetComponent<PlayerStateComponent>(entity_);
	state.isClawAiming = isAiming;
	state.clawAimTargetType = static_cast<int>(target.targetType);
	state.clawAimTargetPos = target.targetPosition;
}

void PlayerActions::FaceTowardsPoint(const VECTOR& targetPos)
{
	if (!registry_.HasComponent<TransformComponent>(entity_))
	{
		return;
	}
	TransformComponent& transform = registry_.GetComponent<TransformComponent>(entity_);
	VECTOR diff = VSub(targetPos, transform.position);
	diff.y = 0.0f;
	if (VSize(diff) <= 0.001f)
	{
		return;
	}

	const VECTOR dir = UtilityMath::VNormalize(diff);
	const float targetAngle = std::atan2f(dir.x, dir.z) + DX_PI_F;
	const float diffAngle = targetAngle - transform.rotationEuler.y;
	const float shortestAngle = std::atan2f(std::sinf(diffAngle), std::cosf(diffAngle));
	const float newAngle = transform.rotationEuler.y + (shortestAngle * ROTATION_SMOOTHNESS);

	transform.rotationEuler = VGet(0.0f, newAngle, 0.0f);
	transform.rotation_ = Quaternion::CreateEuler(0.0f, newAngle, 0.0f);
}

void PlayerActions::FaceCameraForward(float smoothness)
{
	if (!registry_.HasComponent<TransformComponent>(entity_))
	{
		return;
	}

	auto cameras = registry_.GetEntitiesWith<CameraComponent>();

	if (cameras.empty())
	{
		return;
	}

	const float cameraAngleH = registry_.GetComponent<CameraComponent>(cameras[0]).angleH;
	const VECTOR camDir = VGet(-std::sinf(cameraAngleH), 0.0f, std::cosf(cameraAngleH));

	TransformComponent& transform = registry_.GetComponent<TransformComponent>(entity_);
	const float targetAngle = std::atan2f(camDir.x, camDir.z) + DX_PI_F;
	const float diffAngle = targetAngle - transform.rotationEuler.y;
	const float shortestAngle = std::atan2f(std::sinf(diffAngle), std::cosf(diffAngle));
	const float clampedSmooth = (std::max)(0.0f, (std::min)(1.0f, smoothness));
	const float newAngle = transform.rotationEuler.y + (shortestAngle * clampedSmooth);

	transform.rotationEuler = VGet(0.0f, newAngle, 0.0f);
	transform.rotation_ = Quaternion::CreateEuler(0.0f, newAngle, 0.0f);
}

void PlayerActions::SetClawWireState(bool isActive, const VECTOR& targetPos)
{
	if (!registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		return;
	}
	PlayerStateComponent& state = registry_.GetComponent<PlayerStateComponent>(entity_);
	state.isClawWireActive = isActive;
	state.clawWireTargetPos = targetPos;
}

bool PlayerActions::MoveTowardsPoint(
	const VECTOR& targetPos, float moveSpeed, float arrivalDistance)
{
	if (!registry_.HasComponent<TransformComponent>(entity_) ||
		!registry_.HasComponent<VelocityComponent>(entity_))
	{
		return true;
	}

	TransformComponent& transform = registry_.GetComponent<TransformComponent>(entity_);
	VelocityComponent& velocityData = registry_.GetComponent<VelocityComponent>(entity_);

	VECTOR diff = VSub(targetPos, transform.position);
	const float diffY = diff.y;
	diff.y = 0.0f;
	const float dist = VSize(diff);
	if (dist <= arrivalDistance && std::fabsf(diffY) <= arrivalDistance)
	{
		return true;
	}

	if (dist > 0.001f)
	{
		const VECTOR dir = UtilityMath::VNormalize(diff);
		velocityData.velocity.x = dir.x * moveSpeed;
		velocityData.velocity.z = dir.z * moveSpeed;

		const float targetAngle = std::atan2f(dir.x, dir.z) + DX_PI_F;
		transform.rotationEuler = VGet(0.0f, targetAngle, 0.0f);
		transform.rotation_ = Quaternion::CreateEuler(0.0f, targetAngle, 0.0f);
	}

	if (diffY > 3.0f)
	{
		velocityData.velocity.y = (std::min)(diffY * 3.0f, moveSpeed * 0.45f);
	}
	return false;
}

void PlayerActions::PullEnemyTowardsPlayer(
	Entity enemyEntity, float pullSpeed, float stopDistance)
{
	if (enemyEntity == NULL_ENTITY ||
		!registry_.HasComponent<TransformComponent>(entity_) ||
		!registry_.HasComponent<TransformComponent>(enemyEntity))
	{
		return;
	}

	const VECTOR playerPos = registry_.GetComponent<TransformComponent>(entity_).position;
	TransformComponent& enemyTransform = registry_.GetComponent<TransformComponent>(enemyEntity);
	VECTOR diff = VSub(playerPos, enemyTransform.position);
	diff.y = 0.0f;
	const float dist = VSize(diff);
	if (dist <= stopDistance)
	{
		return;
	}

	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();
	const float step = (std::min)(pullSpeed * deltaTime, dist - stopDistance);
	const VECTOR dir = UtilityMath::VNormalize(diff);
	enemyTransform.position = VAdd(enemyTransform.position, VScale(dir, step));
	enemyTransform.localPosition = enemyTransform.position;

	// 引き寄せ中もフックショットの先端座標が敵の胴体中心に追従するように更新
	if (registry_.HasComponent<PlayerStateComponent>(entity_))
	{
		registry_.GetComponent<PlayerStateComponent>(entity_).clawWireTargetPos =
			VAdd(enemyTransform.position, VGet(0.0f, 7.0f, 0.0f));
	}
}

void PlayerActions::ExecuteClawJumpBoost(void)
{
	if (!registry_.HasComponent<VelocityComponent>(entity_) ||
		!registry_.HasComponent<PlayerInputComponent>(entity_))
	{
		return;
	}

	VelocityComponent& velocityData = registry_.GetComponent<VelocityComponent>(entity_);
	const PlayerInputComponent& inputInfo = registry_.GetComponent<PlayerInputComponent>(entity_);
	velocityData.velocity.y = inputInfo.jumpPower * 1.1f;
}

void PlayerActions::ExecuteUltimateArtsBlast(
	float radius, float damageMultiplier, float forwardOffset)
{
	if (!registry_.HasComponent<TransformComponent>(entity_) ||
		!registry_.HasComponent<StatusComponent>(entity_))
	{
		return;
	}

	const TransformComponent& playerTransform = registry_.GetComponent<TransformComponent>(entity_);
	const VECTOR playerPos = playerTransform.position;
	const VECTOR forward = GetForwardDirection();
	const VECTOR blastCenter = VAdd(playerPos, VScale(forward, forwardOffset));
	const StatusComponent& playerStatus = registry_.GetComponent<StatusComponent>(entity_);
	const int blastDamage = (std::max)(
		1, static_cast<int>(static_cast<float>(playerStatus.attackPower) * damageMultiplier));

	// 既存ダメージエリアシステムを活用して範囲内の敵へ一斉ヒット・撃破処理を行う
	Entity blastEntity = registry_.CreateEntity();
	TransformComponent blastTransform{};
	blastTransform.position = VAdd(blastCenter, VGet(0.0f, 6.0f, 0.0f));
	blastTransform.localPosition = blastTransform.position;
	const float blastAngleY = playerTransform.rotationEuler.y - DX_PI_F;
	blastTransform.rotationEuler = VGet(0.0f, blastAngleY, 0.0f);
	blastTransform.rotation_ = Quaternion::CreateEuler(0.0f, blastAngleY, 0.0f);
	registry_.AddComponent<TransformComponent>(blastEntity, blastTransform);

	// パイルバンカー爆発エフェクト再生（半径に応じてスケールも調整）
	const float effectScale = radius * 0.25f;
	EffectSystem::RequestPlayEffect(
		registry_,
		blastEntity,
		L"EFFECT_PILE_BUNKER",
		VGet(effectScale, effectScale, effectScale),
		1.0f);

	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_ARTS_EXPLOSION);
	}

	DamageAreaComponent blastArea{};
	blastArea.areaMode = DamageAreaComponent::AREA_MODE::DAMAGE_INSIDE;
	blastArea.targetTag = ColliderBase::TAG::ENEMY;
	blastArea.ownerEntity = entity_;
	blastArea.radius = radius;
	blastArea.useCylinderXz = true;
	blastArea.fixedDamage = blastDamage;
	blastArea.damageInterval = 0.0f;
	blastArea.causesInstantStagger = true;
	blastArea.isPermanent = false;
	blastArea.isActive = true;
	blastArea.activeTimer = 0.1f;
	registry_.AddComponent<DamageAreaComponent>(blastEntity, blastArea);

	// 範囲内の敵に確定怯み（体勢崩し＆攻撃キャンセル）を与える
	auto enemies = registry_.GetEntitiesWith<EnemyComponent, TransformComponent, StatusComponent>();
	for (Entity enemyEntity : enemies)
	{
		StatusComponent& enemyStatus = registry_.GetComponent<StatusComponent>(enemyEntity);
		if (enemyStatus.currentHp <= 0)
		{
			continue;
		}
		const VECTOR enemyPos = registry_.GetComponent<TransformComponent>(enemyEntity).position;
		const float dx = enemyPos.x - blastCenter.x;
		const float dz = enemyPos.z - blastCenter.z;
		if ((dx * dx) + (dz * dz) <= (radius * radius))
		{
			enemyStatus.invincibleTimer = 0.0f;
			EnemyComponent& enemyComp = registry_.GetComponent<EnemyComponent>(enemyEntity);
			enemyComp.attackCooldownTimer = 1.5f;
			enemyComp.poise = 0.0f;
			enemyComp.staggerTimer = 4.5f;
			StatusSystem::ApplyKnockback(registry_, enemyEntity, playerPos, 180.0f, 0.28f);

			if (registry_.HasComponent<SoundComponent>(entity_))
			{
				RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_ENEMY_STAGGER);
			}
		}
	}
}

void PlayerActions::SetCameraZoomScale(float distanceScale, float lerpSpeed)
{
	auto cameras = registry_.GetEntitiesWith<CameraComponent>();
	for (Entity cameraEntity : cameras)
	{
		CameraComponent& camera = registry_.GetComponent<CameraComponent>(cameraEntity);
		camera.targetDistanceScale = distanceScale;
		camera.distanceLerpSpeed = lerpSpeed;
	}
}

void PlayerActions::SetCameraAimOffset(const VECTOR& localOffset, float lerpSpeed)
{
	auto cameras = registry_.GetEntitiesWith<CameraComponent>();
	for (Entity cameraEntity : cameras)
	{
		CameraComponent& camera = registry_.GetComponent<CameraComponent>(cameraEntity);
		camera.targetAimOffset = localOffset;
		camera.aimOffsetLerpSpeed = lerpSpeed;
	}
}

void PlayerActions::SetWeaponsVisible(bool isVisible)
{
	if (!registry_.HasComponent<WeaponInventoryComponent>(entity_))
	{
		return;
	}

	const auto& inventory = registry_.GetComponent<WeaponInventoryComponent>(entity_);
	const Entity weaponEntities[2] = {
		inventory.rightSlots[inventory.activeRightIndex].weaponEntity,
		inventory.leftSlots[inventory.activeLeftIndex].weaponEntity
	};

	for (Entity weaponEntity : weaponEntities)
	{
		if (weaponEntity != NULL_ENTITY && registry_.HasComponent<ModelComponent>(weaponEntity))
		{
			registry_.GetComponent<ModelComponent>(weaponEntity).isVisible = isVisible;
		}
	}
}

Entity PlayerActions::FindCriticalTarget(float maxDistance) const
{
	if (!registry_.HasComponent<TransformComponent>(entity_))
	{
		return NULL_ENTITY;
	}

	const VECTOR playerPos = registry_.GetComponent<TransformComponent>(entity_).position;
	const float maxDistSq = maxDistance * maxDistance;
	float bestDistSq = maxDistSq;
	Entity bestTarget = NULL_ENTITY;

	auto enemies = registry_.GetEntitiesWith<EnemyComponent, TransformComponent, StatusComponent>();
	for (Entity enemyEntity : enemies)
	{
		const EnemyComponent& enemyComp = registry_.GetComponent<EnemyComponent>(enemyEntity);
		const StatusComponent& enemyStatus = registry_.GetComponent<StatusComponent>(enemyEntity);
		if (enemyComp.staggerTimer <= 0.0f || enemyStatus.currentHp <= 0)
		{
			continue;
		}

		const VECTOR enemyPos = registry_.GetComponent<TransformComponent>(enemyEntity).position;
		const float dx = enemyPos.x - playerPos.x;
		const float dz = enemyPos.z - playerPos.z;
		const float distSq = (dx * dx) + (dz * dz);
		if (distSq <= bestDistSq)
		{
			bestDistSq = distSq;
			bestTarget = enemyEntity;
		}
	}

	return bestTarget;
}

void PlayerActions::AlignToCriticalTarget(Entity enemyEntity, float approachDistance)
{
	if (enemyEntity == NULL_ENTITY ||
		!registry_.HasComponent<TransformComponent>(entity_) ||
		!registry_.HasComponent<TransformComponent>(enemyEntity))
	{
		return;
	}

	TransformComponent& playerTransform = registry_.GetComponent<TransformComponent>(entity_);
	const VECTOR enemyPos = registry_.GetComponent<TransformComponent>(enemyEntity).position;

	VECTOR fromEnemy = VSub(playerTransform.position, enemyPos);
	fromEnemy.y = 0.0f;
	if (VSize(fromEnemy) <= 0.001f)
	{
		fromEnemy = VScale(GetForwardDirection(), -1.0f);
	}
	else
	{
		fromEnemy = UtilityMath::VNormalize(fromEnemy);
	}

	// 敵の手前（approachDistance）へ整列し、敵の方を向く
	playerTransform.position.x = enemyPos.x + (fromEnemy.x * approachDistance);
	playerTransform.position.z = enemyPos.z + (fromEnemy.z * approachDistance);
	playerTransform.localPosition = playerTransform.position;

	const VECTOR toEnemy = VScale(fromEnemy, -1.0f);
	const float targetAngle = std::atan2f(toEnemy.x, toEnemy.z) + DX_PI_F;
	playerTransform.rotationEuler = VGet(0.0f, targetAngle, 0.0f);
	playerTransform.rotation_ = Quaternion::CreateEuler(0.0f, targetAngle, 0.0f);
}

void PlayerActions::ExecuteCriticalHitDamage(Entity enemyEntity, float damageMultiplier)
{
	if (enemyEntity == NULL_ENTITY ||
		!registry_.HasComponent<StatusComponent>(entity_) ||
		!registry_.HasComponent<StatusComponent>(enemyEntity))
	{
		return;
	}

	StatusComponent& enemyStatus = registry_.GetComponent<StatusComponent>(enemyEntity);
	if (enemyStatus.currentHp <= 0)
	{
		return;
	}

	const StatusComponent& playerStatus = registry_.GetComponent<StatusComponent>(entity_);
	int damage = static_cast<int>(static_cast<float>(playerStatus.attackPower) * damageMultiplier) -
		enemyStatus.defensePower;
	if (damage < 1)
	{
		damage = 1;
	}

	enemyStatus.currentHp -= damage;
	enemyStatus.invincibleTimer = enemyStatus.invincibleDuration;

	if (registry_.HasComponent<TransformComponent>(enemyEntity))
	{
		constexpr float CRITICAL_BLOOD_OFFSET_Y = 10.0f;
		constexpr float CRITICAL_BLOOD_SCALE = 14.0f;
		const VECTOR enemyPos = registry_.GetComponent<TransformComponent>(enemyEntity).position;
		const VECTOR hitPos = VAdd(enemyPos, VGet(0.0f, CRITICAL_BLOOD_OFFSET_Y, 0.0f));
		EffectSystem::PlayOneShotAtPosition(
			L"EFFECT_BLOOD_HIT", hitPos, VGet(CRITICAL_BLOOD_SCALE, CRITICAL_BLOOD_SCALE, CRITICAL_BLOOD_SCALE), 1.0f);
	}

	if (registry_.HasComponent<SoundComponent>(entity_))
	{
		RequestSoundPlay(registry_.GetComponent<SoundComponent>(entity_), SOUND_ID::SE_CRITICAL_HIT);
	}

	if (registry_.HasComponent<EnemyComponent>(enemyEntity))
	{
		EnemyComponent& enemyComp = registry_.GetComponent<EnemyComponent>(enemyEntity);
		enemyComp.hpBarDisplayTimer = 5.0f;
		enemyComp.staggerTimer = 0.0f;
		enemyComp.poise = enemyComp.maxPoise;
	}

	if (enemyStatus.currentHp <= 0)
	{
		enemyStatus.currentHp = 0;
		const bool isBossDefeated =
			registry_.HasComponent<EnemyComponent>(enemyEntity) &&
			(registry_.GetComponent<EnemyComponent>(enemyEntity).enemyType == EnemyComponent::ENEMY_TYPE::BOSS);

		if (registry_.HasComponent<EnemyComponent>(enemyEntity))
		{
			auto& enemyComp = registry_.GetComponent<EnemyComponent>(enemyEntity);
			if (!enemyComp.isDeathRewardGranted)
			{
				if (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS &&
					registry_.HasComponent<TransformComponent>(enemyEntity))
				{
					StatusSystem::SpawnMiniBossRewardOrb(
						registry_,
						registry_.GetComponent<TransformComponent>(enemyEntity).position);
				}
				StatusSystem::AddExperience(registry_, entity_, enemyStatus.rewardExperience);
				enemyComp.isDeathRewardGranted = true;
			}
		}

		// 死亡アニメーション再生と消滅は SceneGame の更新ループで一元管理する
		if (isBossDefeated)
		{
			StatusSystem::TriggerGameResult(registry_, PlayerStateComponent::RESULT_STATE::VICTORY);
		}
	}
	else
	{
		if (registry_.HasComponent<TransformComponent>(entity_))
		{
			const VECTOR playerPos = registry_.GetComponent<TransformComponent>(entity_).position;
			StatusSystem::ApplyKnockback(registry_, enemyEntity, playerPos, 160.0f, 0.26f);
		}
		AnimationSystem::Play(
			registry_,
			enemyEntity,
			static_cast<int>(EnemyComponent::ENEMY_ANIM::DAMAGED),
			false,
			0.05f);
	}
}

void PlayerActions::KeepEnemyStaggered(Entity enemyEntity, float minDuration)
{
	if (enemyEntity != NULL_ENTITY && registry_.HasComponent<EnemyComponent>(enemyEntity))
	{
		EnemyComponent& enemyComp = registry_.GetComponent<EnemyComponent>(enemyEntity);
		enemyComp.staggerTimer = (std::max)(enemyComp.staggerTimer, minDuration);
	}
}

void PlayerActions::ClearEnemyStagger(Entity enemyEntity)
{
	if (enemyEntity != NULL_ENTITY && registry_.HasComponent<EnemyComponent>(enemyEntity))
	{
		EnemyComponent& enemyComp = registry_.GetComponent<EnemyComponent>(enemyEntity);
		enemyComp.staggerTimer = 0.0f;
		AnimationSystem::Resume(registry_, enemyEntity);
		AnimationSystem::Play(
			registry_,
			enemyEntity,
			static_cast<int>(EnemyComponent::ENEMY_ANIM::IDLE),
			true,
			0.25f);
	}
}

void PlayerActions::PlayDamageAnimation(void)
{
	AnimationSystem::Play(
		registry_,
		entity_,
		static_cast<int>(PlayerControlSystem::PLAYER_ANIM::DAMAGED),
		false,
		BLEND_TIME_DAMAGE
	);
}

bool PlayerActions::ApplyCameraRelativeMovement(float moveSpeed)
{
	if (!registry_.HasComponent<TransformComponent>(entity_) ||
		!registry_.HasComponent<VelocityComponent>(entity_))
	{
		return false;
	}

	VECTOR moveDirection = GetInputMoveDirection(); // 入力方向ベクトル
	if (VSize(moveDirection) <= 0.0f)
	{
		return false;
	}

	float cameraAngleH = 0.0f; // カメラの水平角度
	std::vector<Entity> cameras =
		registry_.GetEntitiesWith<CameraComponent>();

	if (!cameras.empty())
	{
		const CameraComponent& camera =
			registry_.GetComponent<CameraComponent>(cameras[0]);
		cameraAngleH = camera.angleH;
	}

	float cosH = std::cosf(cameraAngleH); // 水平角コサイン
	float sinH = std::sinf(cameraAngleH); // 水平角サイン

	VECTOR rotatedDir{}; // カメラ基準の移動方向ベクトル
	rotatedDir.x = (moveDirection.x * cosH) - (moveDirection.z * sinH);
	rotatedDir.y = 0.0f;
	rotatedDir.z = (moveDirection.x * sinH) + (moveDirection.z * cosH);
	rotatedDir = UtilityMath::VNormalize(rotatedDir);

	VelocityComponent& velocityData =
		registry_.GetComponent<VelocityComponent>(entity_);
	VECTOR moveVelocity = VScale(rotatedDir, moveSpeed);    // 移動速度ベクトル
	velocityData.velocity.x = moveVelocity.x;
	velocityData.velocity.z = moveVelocity.z;

	TransformComponent& transform =
		registry_.GetComponent<TransformComponent>(entity_);
	float targetAngle = std::atan2f(rotatedDir.x, rotatedDir.z) + DX_PI_F; // 目標角度
	float currentAngle = transform.rotationEuler.y; // 現在角度
	float diffAngle = targetAngle - currentAngle;   // 角度差分
	float shortestAngle = std::atan2f(std::sinf(diffAngle), std::cosf(diffAngle)); // 最短回転角
	float newAngle = currentAngle + (shortestAngle * ROTATION_SMOOTHNESS); // 補間後角度

	transform.rotationEuler = VGet(0.0f, newAngle, 0.0f);
	transform.rotation_ = Quaternion::CreateEuler(0.0f, newAngle, 0.0f);

	return true;
}

VECTOR PlayerActions::GetInputMoveDirection(void) const
{
	KeyConfInputManager& input = KeyConfInputManager::GetInstance(); // 入力管理参照
	VECTOR moveDirection = input.GetLeftStickDirection(); // スティック入力方向

	if (VSize(moveDirection) == 0.0f)
	{
		float inputX = 0.0f; // 左右入力
		float inputZ = 0.0f; // 前後入力

		if (input.IsPressed(L"UP"))
		{
			inputZ += 1.0f;
		}
		if (input.IsPressed(L"DOWN"))
		{
			inputZ -= 1.0f;
		}
		if (input.IsPressed(L"RIGHT"))
		{
			inputX += 1.0f;
		}
		if (input.IsPressed(L"LEFT"))
		{
			inputX -= 1.0f;
		}

		VECTOR wasdDirection = VGet(inputX, 0.0f, inputZ); // キー入力ベクトル
		if (VSize(wasdDirection) > 0.0f)
		{
			moveDirection = UtilityMath::VNormalize(wasdDirection);
		}
	}

	return moveDirection;
}

bool PlayerActions::FindStageRayHit(
	const VECTOR& rayStart,
	const VECTOR& rayEnd,
	const VECTOR& playerPos,
	float minRange,
	float maxRange,
	VECTOR& outHitPos,
	float& outRayDist) const
{
	bool hasHit = false;
	const VECTOR rayDelta = VSub(rayEnd, rayStart);
	float bestRayDist = VSize(rayDelta) + 1.0f;
	auto colEntities = registry_.GetEntitiesWith<CollisionComponent>();

	auto tryUpdateHit = [&](const VECTOR& hitPos)
	{
		const float distFromPlayer = VSize(VSub(hitPos, playerPos));
		if (distFromPlayer < minRange || distFromPlayer > maxRange)
		{
			return;
		}
		const float distFromRayStart = VSize(VSub(hitPos, rayStart));
		if (distFromRayStart < bestRayDist)
		{
			bestRayDist = distFromRayStart;
			outHitPos = hitPos;
			outRayDist = bestRayDist;
			hasHit = true;
		}
	};

	for (Entity colEntity : colEntities)
	{
		const auto& colComp = registry_.GetComponent<CollisionComponent>(colEntity);
		for (const auto& collider : colComp.colliders)
		{
			if (collider == nullptr)
			{
				continue;
			}
			const auto tag = collider->GetCollisionTag();
			if (tag != ColliderBase::TAG::STAGE &&
				tag != ColliderBase::TAG::BUILDING &&
				tag != ColliderBase::TAG::WALL)
			{
				continue;
			}

			if (collider->GetShapeType() == ColliderBase::SHAPE::MODEL)
			{
				const auto* modelCol = static_cast<const ColliderModel*>(collider.get());
				const int modelHandle = modelCol->GetModelHandle();
				if (modelHandle == -1)
				{
					continue;
				}

				const auto& subFrames = modelCol->GetSubFrames();
				if (subFrames.empty())
				{
					const MV1_COLL_RESULT_POLY hitPoly =
						MV1CollCheck_Line(modelHandle, -1, rayStart, rayEnd);
					if (hitPoly.HitFlag != 0 && !modelCol->IsExcludedFrame(hitPoly.FrameIndex))
					{
						tryUpdateHit(hitPoly.HitPosition);
					}
				}
				else
				{
					for (const auto& subFrame : subFrames)
					{
						if (modelCol->IsExcludedFrame(subFrame.frameIndex))
						{
							continue;
						}
						const MV1_COLL_RESULT_POLY hitPoly =
							MV1CollCheck_Line(modelHandle, subFrame.frameIndex, rayStart, rayEnd);
						if (hitPoly.HitFlag != 0)
						{
							tryUpdateHit(hitPoly.HitPosition);
						}
					}
				}
			}
			else if (collider->GetShapeType() == ColliderBase::SHAPE::BOX)
			{
				const auto* boxCol = static_cast<const ColliderBox*>(collider.get());
				VECTOR center = boxCol->GetWorldCenter();
				if (registry_.HasComponent<TransformComponent>(colEntity))
				{
					const auto& colTransform = registry_.GetComponent<TransformComponent>(colEntity);
					center = VTransform(boxCol->GetLocalCenter(), colTransform.combinedMatrix);
				}
				const VECTOR half = VScale(boxCol->GetSize(), 0.5f);

				// スラブ法で線分(rayStart -> rayEnd)とAABBの最小交点t(0..1)を求める
				float tMin = 0.0f;
				float tMax = 1.0f;
				const float starts[3] = { rayStart.x, rayStart.y, rayStart.z };
				const float dirs[3] = { rayDelta.x, rayDelta.y, rayDelta.z };
				const float mins[3] = { center.x - half.x, center.y - half.y, center.z - half.z };
				const float maxs[3] = { center.x + half.x, center.y + half.y, center.z + half.z };
				bool hitBox = true;

				for (int axis = 0; axis < 3; ++axis)
				{
					if (std::fabsf(dirs[axis]) < 1e-6f)
					{
						if (starts[axis] < mins[axis] || starts[axis] > maxs[axis])
						{
							hitBox = false;
							break;
						}
					}
					else
					{
						const float invD = 1.0f / dirs[axis];
						float t1 = (mins[axis] - starts[axis]) * invD;
						float t2 = (maxs[axis] - starts[axis]) * invD;
						if (t1 > t2)
						{
							std::swap(t1, t2);
						}
						tMin = (std::max)(tMin, t1);
						tMax = (std::min)(tMax, t2);
						if (tMin > tMax)
						{
							hitBox = false;
							break;
						}
					}
				}

				if (hitBox)
				{
					tryUpdateHit(VAdd(rayStart, VScale(rayDelta, tMin)));
				}
			}
		}
	}

	return hasHit;
}

bool PlayerActions::CalcCameraAimRay(VECTOR& outCamPos, VECTOR& outRayDir) const
{
	auto cameras = registry_.GetEntitiesWith<TransformComponent, CameraComponent>();
	if (cameras.empty())
	{
		return false;
	}

	const Entity camEntity = cameras[0];
	const auto& camTransform = registry_.GetComponent<TransformComponent>(camEntity);
	const auto& camera = registry_.GetComponent<CameraComponent>(camEntity);

	const float cosV = std::cosf(camera.angleV);
	const float sinV = std::sinf(camera.angleV);
	const float cosH = std::cosf(camera.angleH);
	const float sinH = std::sinf(camera.angleH);

	// CameraSystem::UpdateTrackingCamera のカメラオフセット（lookAt->cam）と逆向きが視線方向
	outRayDir = UtilityMath::VNormalize(VGet(-cosV * sinH, -sinV, cosV * cosH));
	outCamPos = camTransform.position;
	return true;
}
