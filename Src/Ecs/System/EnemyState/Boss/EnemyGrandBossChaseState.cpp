#include "../../../../Pch.h"
#include "EnemyGrandBossChaseState.h"
#include "EnemyGrandBossAttackState.h"
#include "EnemyGrandBossReturnState.h"
#include "../EnemyActionFacade.h"
#include <cstdlib>

namespace
{
	constexpr float GRAND_BOSS_DASH_DISTANCE = 155.0f;       // この距離以上でDASHに切り替え
	constexpr float GRAND_BOSS_WALK_SPEED_RATE = 0.72f;      // 威圧歩行の速度倍率
	constexpr float GRAND_BOSS_DASH_SPEED_RATE = 1.45f;      // 重装ダッシュの速度倍率
	constexpr float GRAND_BOSS_MELEE_MAX_DIST = 75.0f;       // 近距離攻撃の最大距離
	constexpr float GRAND_BOSS_MID_MAX_DIST = 145.0f;        // 中距離攻撃の最大距離
	constexpr float GRAND_BOSS_RANGED_MAX_DIST = 260.0f;     // 念動遠隔攻撃の最大距離
	constexpr float ATTACK_DECISION_INTERVAL = 0.35f;        // 攻撃抽選のチェック間隔（秒）
}

void EnemyGrandBossChaseState::EnterState(EnemyActionFacade& action)
{
	action.SetPlayerDetected(true);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::WALK, true);
	attackDecisionTimer_ = 0.0f;
}

std::shared_ptr<IEnemyState> EnemyGrandBossChaseState::UpdateState(
	EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime)
{
	if (!action.CheckPlayerInSphericalAggro(playerPosition))
	{
		action.SetPlayerDetected(false);
		return std::make_shared<EnemyGrandBossReturnState>();
	}

	action.SetPlayerDetected(true);

	const float distance = action.GetDistanceToPlayer(playerPosition);
	attackDecisionTimer_ += deltaTime;

	// HPが半分以下になったら必ず1回は遠距離念動攻撃を発動する
	if (action.CheckAndConsumeHalfHpTelekinesisTrigger())
	{
		attackDecisionTimer_ = 0.0f;
		action.FaceTarget(playerPosition);
		return std::make_shared<EnemyGrandBossAttackState>(
			EnemyGrandBossAttackState::ATTACK_PATTERN::TELEKINESIS_SLASH_1);
	}

	if (attackDecisionTimer_ >= ATTACK_DECISION_INTERVAL &&
		distance <= GRAND_BOSS_RANGED_MAX_DIST &&
		action.CheckCanStartAttack(playerPosition))
	{
		attackDecisionTimer_ = 0.0f;

		if (auto nextAttack = SelectAttackByDistance(distance))
		{
			return nextAttack;
		}
	}

	if (distance <= GRAND_BOSS_MELEE_MAX_DIST * 0.85f)
	{
		action.StopHorizontalMovement();
		action.FaceTarget(playerPosition);
		action.PlayAnimationIfNotPlaying(EnemyComponent::ENEMY_ANIM::IDLE, true);
		return nullptr;
	}

	if (distance >= GRAND_BOSS_DASH_DISTANCE)
	{
		action.PlayAnimationIfNotPlaying(EnemyComponent::ENEMY_ANIM::BOSS_DASH, true);
		action.MoveTowardsPlayerWithMultiplier(playerPosition, GRAND_BOSS_DASH_SPEED_RATE);
	}
	else
	{
		action.PlayAnimationIfNotPlaying(EnemyComponent::ENEMY_ANIM::WALK, true);
		action.MoveTowardsPlayerWithMultiplier(playerPosition, GRAND_BOSS_WALK_SPEED_RATE);
	}

	return nullptr;
}

void EnemyGrandBossChaseState::ExitState(EnemyActionFacade& /*action*/)
{
}

std::shared_ptr<IEnemyState> EnemyGrandBossChaseState::SelectAttackByDistance(float distance) const
{
	const int roll = std::rand() % 100;

	if (distance <= GRAND_BOSS_MELEE_MAX_DIST)
	{
		if (roll < 35)
		{
			return std::make_shared<EnemyGrandBossAttackState>(
				EnemyGrandBossAttackState::ATTACK_PATTERN::MELEE_COMBO_1);
		}
		if (roll < 60)
		{
			return std::make_shared<EnemyGrandBossAttackState>(
				EnemyGrandBossAttackState::ATTACK_PATTERN::SLASH_DELAY);
		}
		if (roll < 82)
		{
			return std::make_shared<EnemyGrandBossAttackState>(
				EnemyGrandBossAttackState::ATTACK_PATTERN::SHIELD_SLAM);
		}
		return std::make_shared<EnemyGrandBossAttackState>(
			EnemyGrandBossAttackState::ATTACK_PATTERN::GRAB);
	}

	if (distance <= GRAND_BOSS_MID_MAX_DIST)
	{
		if (roll < 45)
		{
			return std::make_shared<EnemyGrandBossAttackState>(
				EnemyGrandBossAttackState::ATTACK_PATTERN::THRUST);
		}
		if (roll < 80)
		{
			return std::make_shared<EnemyGrandBossAttackState>(
				EnemyGrandBossAttackState::ATTACK_PATTERN::SHOULDER_TACKLE);
		}
		return std::make_shared<EnemyGrandBossAttackState>(
			EnemyGrandBossAttackState::ATTACK_PATTERN::TELEKINESIS_SLASH_1);
	}

	if (roll < 40)
	{
		return std::make_shared<EnemyGrandBossAttackState>(
			EnemyGrandBossAttackState::ATTACK_PATTERN::TELEKINESIS_SLASH_1);
	}
	if (roll < 72)
	{
		return std::make_shared<EnemyGrandBossAttackState>(
			EnemyGrandBossAttackState::ATTACK_PATTERN::TELEKINESIS_DRILL);
	}
	return std::make_shared<EnemyGrandBossAttackState>(
		EnemyGrandBossAttackState::ATTACK_PATTERN::TELEKINESIS_THROW);
}
