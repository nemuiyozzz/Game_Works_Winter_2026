#include "PlayerJumpState.h"
#include "PlayerIdleState.h"
#include "PlayerMoveState.h"
#include "PlayerSprintState.h"
#include "PlayerJumpAttackState.h"
#include "PlayerClawAimState.h"

void PlayerJumpState::EnterState(PlayerActions& action)
{
	action.ExecuteJumpVelocity();
	action.PlayJumpAnimation();
}

std::shared_ptr<IPlayerState> PlayerJumpState::UpdateState(
	PlayerActions& action, float deltaTime)
{
	// 離陸直後の着地誤判定を防ぐ最低滞空秒数
	constexpr float MIN_AIR_TIME = 0.1f;

	action.MoveInAir();

	if (!action.CheckIsLobbyMode() && action.CanTutorialSkill() && action.CheckSkillTriggered() && action.CanUseSkill())
	{
		return std::make_shared<PlayerClawAimState>();
	}

	if (!action.CheckIsLobbyMode() && action.CanTutorialAttack() && action.CheckAttackTriggered())
	{
		if (action.TryConsumeStamina(PlayerActions::COST_JUMP_ATTACK))
		{
			return std::make_shared<PlayerJumpAttackState>();
		}
	}

	if (action.GetStateTimer() > MIN_AIR_TIME && action.CheckGrounded())
	{
		if (action.CheckJumpTriggered())
		{
			if (action.TryConsumeStamina(PlayerActions::COST_JUMP))
			{
				return std::make_shared<PlayerJumpState>();
			}
		}
		if (action.CheckMoveInput())
		{
			if (action.IsSprinting())
			{
				return std::make_shared<PlayerSprintState>();
			}
			return std::make_shared<PlayerMoveState>();
		}
		return std::make_shared<PlayerIdleState>();
	}

	return nullptr;
}

void PlayerJumpState::ExitState(PlayerActions& action)
{
}

IPlayerState::STATE_ID PlayerJumpState::GetStateId(void) const
{
	return STATE_ID::JUMP;
}