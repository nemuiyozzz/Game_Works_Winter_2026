#include "../../../../Pch.h"
#include "EnemyGrandBossAttackState.h"
#include "EnemyGrandBossChaseState.h"
#include "../EnemyActionFacade.h"

namespace
{
	struct BossAttackSpec
	{
		EnemyComponent::ENEMY_ANIM prepAnim;
		EnemyComponent::ENEMY_ANIM attackAnim;
		bool hasPrep;
		float prepDuration;
		float attackFallbackDuration;
		float hitStartTime;
		float moveForwardSpeed;
		bool useRightWeaponCollider;
		bool useLeftWeaponCollider;
		bool spawnAreaAttack;
		float areaForwardOffset;
		float areaRadius;
		float areaDamageMultiplier;
		float cooldownAfter;
		EnemyGrandBossAttackState::ATTACK_PATTERN nextComboPattern;
	};

	constexpr float DEFAULT_ATTACK_BLEND = 0.12f;

	// 攻撃パターン定義テーブル（ATTACK_PATTERN の順序に対応）
	constexpr BossAttackSpec ATTACK_SPECS[] = {
		// MELEE_COMBO_1
		{ EnemyComponent::ENEMY_ANIM::BOSS_MELEE_COMBO_1, EnemyComponent::ENEMY_ANIM::BOSS_MELEE_COMBO_1, false, 0.0f, 1.1f, 0.55f, 45.0f, true, false, false, 0.0f, 0.0f, 1.0f, 0.4f, EnemyGrandBossAttackState::ATTACK_PATTERN::MELEE_COMBO_2 },
		// MELEE_COMBO_2
		{ EnemyComponent::ENEMY_ANIM::BOSS_MELEE_COMBO_2, EnemyComponent::ENEMY_ANIM::BOSS_MELEE_COMBO_2, false, 0.0f, 1.1f, 0.20f, 45.0f, true, false, false, 0.0f, 0.0f, 1.0f, 0.4f, EnemyGrandBossAttackState::ATTACK_PATTERN::MELEE_COMBO_3 },
		// MELEE_COMBO_3
		{ EnemyComponent::ENEMY_ANIM::BOSS_MELEE_COMBO_3, EnemyComponent::ENEMY_ANIM::BOSS_MELEE_COMBO_3, false, 0.0f, 1.4f, 0.30f, 55.0f, true, false, false, 0.0f, 0.0f, 1.0f, 1.1f, EnemyGrandBossAttackState::ATTACK_PATTERN::COUNT },
		// SLASH_DELAY
		{ EnemyComponent::ENEMY_ANIM::BOSS_SLASH_DELAY_PREP, EnemyComponent::ENEMY_ANIM::BOSS_SLASH_DELAY, true, 1.80f, 1.3f, 0.15f, 70.0f, true, false, false, 36.0f, 38.0f, 1.4f, 1.2f, EnemyGrandBossAttackState::ATTACK_PATTERN::COUNT },
		// THRUST
		{ EnemyComponent::ENEMY_ANIM::BOSS_THRUST_PREP, EnemyComponent::ENEMY_ANIM::BOSS_THRUST, true, 1.35f, 1.1f, 0.12f, 165.0f, true, false, false, 0.0f, 0.0f, 1.0f, 1.0f, EnemyGrandBossAttackState::ATTACK_PATTERN::COUNT },
		// TELEKINESIS_SLASH_1
		{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_SLASH_PREP, EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_SLASH_1, true, 1.35f, 1.9f, 0.22f, 0.0f, true, false, false, 60.0f, 52.0f, 1.15f, 0.3f, EnemyGrandBossAttackState::ATTACK_PATTERN::TELEKINESIS_SLASH_2 },
		// TELEKINESIS_SLASH_2
		{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_SLASH_2, EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_SLASH_2, false, 0.0f, 1.9f, 0.22f, 0.0f, true, false, false, 70.0f, 52.0f, 1.15f, 0.3f, EnemyGrandBossAttackState::ATTACK_PATTERN::TELEKINESIS_SLASH_3 },
		// TELEKINESIS_SLASH_3
		{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_SLASH_3, EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_SLASH_3, false, 0.0f, 2.2f, 0.30f, 0.0f, true, false, false, 75.0f, 64.0f, 1.35f, 1.3f, EnemyGrandBossAttackState::ATTACK_PATTERN::COUNT },
		// TELEKINESIS_DRILL
		{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_DRILL_PREP, EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_DRILL, true, 1.50f, 1.2f, 0.18f, 0.0f, true, false, false, 60.0f, 45.0f, 1.45f, 1.2f, EnemyGrandBossAttackState::ATTACK_PATTERN::COUNT },
		// TELEKINESIS_THROW
		{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_THROW, EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_THROW, false, 0.0f, 1.6f, 0.75f, 0.0f, true, false, false, 80.0f, 55.0f, 1.25f, 1.2f, EnemyGrandBossAttackState::ATTACK_PATTERN::COUNT },
		// SHIELD_SLAM
		{ EnemyComponent::ENEMY_ANIM::BOSS_SHIELD_SLAM_PREP, EnemyComponent::ENEMY_ANIM::BOSS_SHIELD_SLAM, true, 1.45f, 1.3f, 0.20f, 20.0f, false, true, false, 24.0f, 62.0f, 1.35f, 1.3f, EnemyGrandBossAttackState::ATTACK_PATTERN::COUNT },
		// SHOULDER_TACKLE
		{ EnemyComponent::ENEMY_ANIM::BOSS_SHOULDER_TACKLE_PREP, EnemyComponent::ENEMY_ANIM::BOSS_SHOULDER_TACKLE, true, 1.35f, 1.1f, 0.10f, 210.0f, false, true, false, 22.0f, 36.0f, 1.20f, 1.1f, EnemyGrandBossAttackState::ATTACK_PATTERN::COUNT },
		// GRAB
		{ EnemyComponent::ENEMY_ANIM::BOSS_GRAB_PREP, EnemyComponent::ENEMY_ANIM::BOSS_GRAB, true, 1.45f, 1.3f, 0.22f, 95.0f, false, true, false, 26.0f, 28.0f, 1.50f, 1.4f, EnemyGrandBossAttackState::ATTACK_PATTERN::COUNT },
	};
}

EnemyGrandBossAttackState::EnemyGrandBossAttackState(ATTACK_PATTERN pattern, bool skipPrep)
	: pattern_(pattern)
	, skipPrep_(skipPrep)
{
}

void EnemyGrandBossAttackState::EnterState(EnemyActionFacade& action)
{
	const int index = static_cast<int>(pattern_);
	const BossAttackSpec& spec = ATTACK_SPECS[index];

	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);
	action.SetWeaponActive(false, true);
	action.SetWeaponActive(false, false);

	hasSpawnedArea_ = false;
	hasPlayedSwingSe_ = false;
	phaseTimer_ = 0.0f;

	if (spec.hasPrep && !skipPrep_)
	{
		isInPrepPhase_ = true;
		action.PlayAnimation(spec.prepAnim, false, DEFAULT_ATTACK_BLEND);
	}
	else
	{
		BeginAttackPhase(action);
	}
}

void EnemyGrandBossAttackState::BeginAttackPhase(EnemyActionFacade& action)
{
	const int index = static_cast<int>(pattern_);
	const BossAttackSpec& spec = ATTACK_SPECS[index];

	isInPrepPhase_ = false;
	phaseTimer_ = 0.0f;
	hasSpawnedArea_ = false;
	hasPlayedSwingSe_ = false;
	action.PlayAnimation(spec.attackAnim, false, DEFAULT_ATTACK_BLEND);
}

std::shared_ptr<IEnemyState> EnemyGrandBossAttackState::UpdateState(
	EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime)
{
	const int index = static_cast<int>(pattern_);
	const BossAttackSpec& spec = ATTACK_SPECS[index];

	phaseTimer_ += deltaTime;
	action.SetPlayerDetected(true);

	if (isInPrepPhase_)
	{
		action.StopHorizontalMovement();
		action.FaceTarget(playerPosition);

		if (phaseTimer_ >= spec.prepDuration)
		{
			BeginAttackPhase(action);
		}
		return nullptr;
	}

	if (spec.moveForwardSpeed > 0.0f && phaseTimer_ <= spec.hitStartTime + 0.35f)
	{
		action.MoveForwardWithSpeed(spec.moveForwardSpeed);
	}
	else
	{
		action.StopHorizontalMovement();
	}

	const bool isAnimEnded = action.CheckAnimationEnded();
	const bool isTelekinesisSlash =
		(pattern_ >= ATTACK_PATTERN::TELEKINESIS_SLASH_1 &&
		 pattern_ <= ATTACK_PATTERN::TELEKINESIS_SLASH_3);
	const bool isHitWindow = (phaseTimer_ >= spec.hitStartTime && (isTelekinesisSlash || !isAnimEnded));

	constexpr float SWING_SE_LEAD_TIME = 0.04f;
	if (!hasPlayedSwingSe_ && phaseTimer_ >= (std::max)(0.0f, spec.hitStartTime - SWING_SE_LEAD_TIME))
	{
		hasPlayedSwingSe_ = true;
		const bool isTelekinesisAttack =
			(pattern_ >= ATTACK_PATTERN::TELEKINESIS_SLASH_1 &&
			 pattern_ <= ATTACK_PATTERN::TELEKINESIS_THROW);
		action.PlaySe3D(isTelekinesisAttack ? SOUND_ID::SE_MIND_SWORD : SOUND_ID::SE_HEAVY_SWORD, 500.0f);
	}

	action.SetWeaponActive(spec.useRightWeaponCollider && isHitWindow, true);
	action.SetWeaponActive(spec.useLeftWeaponCollider && isHitWindow, false);

	if (pattern_ >= ATTACK_PATTERN::TELEKINESIS_SLASH_1 &&
		pattern_ <= ATTACK_PATTERN::TELEKINESIS_THROW)
	{
		int motionType = 0;
		if (pattern_ == ATTACK_PATTERN::TELEKINESIS_DRILL)
		{
			motionType = 1;
		}
		else if (pattern_ == ATTACK_PATTERN::TELEKINESIS_THROW)
		{
			motionType = 2;
		}
		else if (pattern_ == ATTACK_PATTERN::TELEKINESIS_SLASH_2)
		{
			motionType = 3;
		}
		else if (pattern_ == ATTACK_PATTERN::TELEKINESIS_SLASH_3)
		{
			motionType = 4;
		}
		const float flightProgress = phaseTimer_ / spec.attackFallbackDuration;
		action.UpdateTelekinesisRightWeapon(flightProgress, spec.areaForwardOffset, motionType);
	}

	if (spec.spawnAreaAttack && !hasSpawnedArea_ && phaseTimer_ >= spec.hitStartTime)
	{
		hasSpawnedArea_ = true;
		action.SpawnBossAreaAttack(
			spec.areaForwardOffset, spec.areaRadius, spec.areaDamageMultiplier);
	}

	const bool isPhaseFinished = isTelekinesisSlash
		? (phaseTimer_ >= spec.attackFallbackDuration)
		: (isAnimEnded || phaseTimer_ >= spec.attackFallbackDuration);

	if (isPhaseFinished)
	{
		action.SetWeaponActive(false, true);
		action.SetWeaponActive(false, false);

		if (spec.nextComboPattern != ATTACK_PATTERN::COUNT)
		{
			return std::make_shared<EnemyGrandBossAttackState>(spec.nextComboPattern, true);
		}

		action.SetAttackCooldown(spec.cooldownAfter);
		return std::make_shared<EnemyGrandBossChaseState>();
	}

	return nullptr;
}

void EnemyGrandBossAttackState::ExitState(EnemyActionFacade& action)
{
	action.SetWeaponActive(false, true);
	action.SetWeaponActive(false, false);
	action.ResetRightWeaponAttachment();
}
