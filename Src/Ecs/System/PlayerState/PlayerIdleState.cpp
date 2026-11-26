#include "PlayerIdleState.h"
#include "PlayerMoveState.h"
#include "PlayerSprintState.h"
#include "PlayerJumpState.h"
#include "PlayerAttackComboState.h"
#include "PlayerEvadeState.h"

void PlayerIdleState::EnterState(PlayerActions& action)
{
	action.StopHorizontalMovement();
	action.PlayIdleAnimation();
}

std::shared_ptr<IPlayerState> PlayerIdleState::UpdateState(PlayerActions& action,
	float detaTime)
{
	action.StopHorizontalMovement();

	if (action.CheckEvadeTriggered())
	{
		if (action.TryConsumeStamina(PlayerActions::COST_EVADE))
		{
			return std::make_shared<PlayerEvadeState>();
		}
	}

	if (action.CheckLeftAttackTriggered())
	{
		if (action.TryConsumeStamina(PlayerActions::COST_ATTACK))
		{
			return std::make_shared<PlayerAttackComboState>(PlayerActions::ATTACK_HAND::LEFT, 0);
		}
	}

	if (action.CheckAttackTriggered())
	{
		if (action.TryConsumeStamina(PlayerActions::COST_ATTACK))
		{
			return std::make_shared<PlayerAttackComboState>(PlayerActions::ATTACK_HAND::RIGHT, 0);
		}
	}

	if (action.CheckGrounded() && action.CheckJumpTriggered())
	{
		if (action.TryConsumeStamina(PlayerActions::COST_JUMP))
		{
			return std::make_shared<PlayerJumpState>();
		}
	}

	if (action.CheckMoveInput())
	{
		if (action.CheckSprintHeld())
		{
			return std::make_shared<PlayerSprintState>();
		}
		return std::make_shared<PlayerMoveState>();
	}

	return nullptr;
}

void PlayerIdleState::ExitState(PlayerActions& action)
{
}

IPlayerState::STATE_ID PlayerIdleState::GetStateId(void) const
{
	return STATE_ID::IDLE;
}
