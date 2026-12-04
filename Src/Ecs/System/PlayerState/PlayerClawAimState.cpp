#include "../../../Pch.h"
#include "PlayerClawAimState.h"
#include "PlayerClawShotState.h"
#include "PlayerEvadeState.h"
#include "PlayerIdleState.h"

namespace
{
	constexpr float CLAW_AIM_MAX_RANGE = 160.0f;    // 長押しエイムの最大射程
	constexpr float CLAW_QUICK_TAP_TIME = 0.16f;   // 短押しと判定する最大保持秒数
	constexpr float CLAW_AIM_DECELERATION = 0.85f; // エイム中の減速率
}

void PlayerClawAimState::EnterState(PlayerActions& action)
{
	action.PlayIdleAnimation();
	aimTarget_ = action.FindClawShotAimTarget(CLAW_AIM_MAX_RANGE);
	action.SetClawAimState(false, aimTarget_);
}

std::shared_ptr<IPlayerState> PlayerClawAimState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	action.DecelerateHorizontalMovement(CLAW_AIM_DECELERATION);

	const float timer = action.GetStateTimer();
	const bool isLongHold = (timer >= CLAW_QUICK_TAP_TIME);

	if (isLongHold)
	{
		aimTarget_ = action.FindClawShotAimTarget(CLAW_AIM_MAX_RANGE);
		action.SetClawAimState(true, aimTarget_);
		action.FaceTowardsPoint(aimTarget_.targetPosition);

		// 長押しエイム中に回避入力でキャンセル（クールタイム消費なし）
		if (action.CheckEvadeTriggered())
		{
			if (action.TryConsumeStamina(PlayerActions::COST_EVADE))
			{
				return std::make_shared<PlayerEvadeState>();
			}
			return std::make_shared<PlayerIdleState>();
		}
	}

	if (!action.CheckSkillHeld())
	{
		if (isLongHold)
		{
			return std::make_shared<PlayerClawShotState>(aimTarget_);
		}
		return std::make_shared<PlayerClawShotState>();
	}

	return nullptr;
}

void PlayerClawAimState::ExitState(PlayerActions& action)
{
	PlayerActions::ClawShotTarget emptyTarget{};
	action.SetClawAimState(false, emptyTarget);
}

IPlayerState::STATE_ID PlayerClawAimState::GetStateId(void) const
{
	return STATE_ID::CLAW_AIM;
}
