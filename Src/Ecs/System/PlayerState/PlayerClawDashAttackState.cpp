#include "../../../Pch.h"
#include "PlayerClawDashAttackState.h"
#include "PlayerIdleState.h"
#include "PlayerMoveState.h"
#include "PlayerEvadeState.h"
#include "PlayerActions.h"

namespace
{
	constexpr float CLAW_DASH_STEP_RATIO = 2.0f;         // 踏み込み速度倍率
	constexpr float CLAW_DASH_DECELERATION = 0.88f;      // 減速率
	constexpr float CLAW_DASH_HIT_START_TIME = 0.08f;    // 攻撃判定開始時間
	constexpr float CLAW_DASH_FALLBACK_DURATION = 1.6f;  // 保険終了時間
}

void PlayerClawDashAttackState::EnterState(PlayerActions& action)
{
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, false);
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, false);
	action.ExecuteForwardStep(CLAW_DASH_STEP_RATIO);
	action.PlayClawDashAttackAnimation();
}

std::shared_ptr<IPlayerState> PlayerClawDashAttackState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	action.DecelerateHorizontalMovement(CLAW_DASH_DECELERATION);

	const float currentTimer = action.GetStateTimer();
	const bool isAnimationEnded = action.CheckAnimationEnded();
	const bool isHitActive = (currentTimer >= CLAW_DASH_HIT_START_TIME && !isAnimationEnded);

	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, isHitActive);
	if (action.CheckCanDualWield())
	{
		action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, isHitActive);
	}

	if (isAnimationEnded && action.CheckEvadeTriggered())
	{
		if (action.TryConsumeStamina(PlayerActions::COST_EVADE))
		{
			return std::make_shared<PlayerEvadeState>();
		}
	}

	if (isAnimationEnded || currentTimer >= CLAW_DASH_FALLBACK_DURATION)
	{
		if (action.CheckMoveInput())
		{
			return std::make_shared<PlayerMoveState>();
		}
		return std::make_shared<PlayerIdleState>();
	}

	return nullptr;
}

void PlayerClawDashAttackState::ExitState(PlayerActions& action)
{
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, false);
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, false);
}

IPlayerState::STATE_ID PlayerClawDashAttackState::GetStateId(void) const
{
	return STATE_ID::CLAW_DASH_ATTACK;
}
