#include "../../../Pch.h"
#include "PlayerClawShotState.h"
#include "PlayerClawDashAttackState.h"
#include "PlayerJumpState.h"
#include "PlayerIdleState.h"
#include "PlayerMoveState.h"

namespace
{
	constexpr float CLAW_MAX_RANGE = 120.0f;          // クローショットの最大射程
	constexpr float CLAW_SHOOT_DELAY = 0.12f;         // 射出してから移動開始するまでの秒数
	constexpr float CLAW_DASH_SPEED = 240.0f;         // ワイヤー高速移動速度
	constexpr float CLAW_PULL_SPEED = 220.0f;         // 小型敵を引き寄せる速度
	constexpr float CLAW_ARRIVAL_DISTANCE = 15.0f;    // ターゲット到達とみなす距離
	constexpr float CLAW_MAX_DURATION = 0.65f;        // クロー状態の最大継続秒数
}

PlayerClawShotState::PlayerClawShotState(const PlayerActions::ClawShotTarget& presetTarget)
	: target_(presetTarget)
	, hasPresetTarget_(true)
{
}

void PlayerClawShotState::EnterState(PlayerActions& action)
{
	action.StartSkillCooldown();
	action.StopHorizontalMovement();
	action.PlayClawShotAnimation();

	if (!hasPresetTarget_)
	{
		target_ = action.FindClawShotTarget(CLAW_MAX_RANGE);
	}
	isMovingPhase_ = false;
	action.SetClawWireState(true, target_.targetPosition);
}

std::shared_ptr<IPlayerState> PlayerClawShotState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	const float timer = action.GetStateTimer();
	if (timer < CLAW_SHOOT_DELAY)
	{
		action.StopHorizontalMovement();
		return nullptr;
	}

	isMovingPhase_ = true;

	// 移動中の攻撃派生（クローダッシュ攻撃）
	if (action.CheckAttackTriggered() || action.CheckLeftAttackTriggered())
	{
		return std::make_shared<PlayerClawDashAttackState>();
	}

	// 移動中のジャンプ抜け（慣性ジャンプ）
	if (action.CheckJumpTriggered())
	{
		action.ExecuteClawJumpBoost();
		return std::make_shared<PlayerJumpState>();
	}

	bool isArrived = false;
	if (target_.hasEnemy && !target_.isLargeEnemy)
	{
		// 小型敵は引き寄せつつ少し前進する
		action.PullEnemyTowardsPlayer(
			target_.enemyEntity, CLAW_PULL_SPEED, CLAW_ARRIVAL_DISTANCE);
		action.ExecuteForwardStep(0.6f);
	}
	else
	{
		// 大型敵・地形方向へは自分が高速で飛び込む
		isArrived = action.MoveTowardsPoint(
			target_.targetPosition, CLAW_DASH_SPEED, CLAW_ARRIVAL_DISTANCE);
	}

	if (isArrived || timer >= CLAW_MAX_DURATION || action.CheckAnimationEnded())
	{
		if (action.CheckMoveInput())
		{
			return std::make_shared<PlayerMoveState>();
		}
		return std::make_shared<PlayerIdleState>();
	}

	return nullptr;
}

void PlayerClawShotState::ExitState(PlayerActions& action)
{
	action.SetClawWireState(false, VGet(0.0f, 0.0f, 0.0f));
}

IPlayerState::STATE_ID PlayerClawShotState::GetStateId(void) const
{
	return STATE_ID::CLAW_SHOT;
}
