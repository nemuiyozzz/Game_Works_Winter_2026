#include "PlayerMoveState.h"
#include "PlayerIdleState.h"
#include "PlayerSprintState.h"
#include "PlayerJumpState.h"
#include "PlayerAttackComboState.h"
#include "PlayerEvadeState.h"

void PlayerMoveState::EnterState(PlayerActions& action)
{
	action.PlayMoveAnimation();
}

std::shared_ptr<IPlayerState> PlayerMoveState::UpdateState(
	PlayerActions& action, float deltaTime)
{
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

	if (!action.MoveNormal())
	{
		return std::make_shared<PlayerIdleState>();
	}

	if (action.CheckSprintHeld())
	{
		return std::make_shared<PlayerSprintState>();
	}

	return nullptr;
}

void PlayerMoveState::ExitState(PlayerActions& action)
{
}

IPlayerState::STATE_ID PlayerMoveState::GetStateId(void) const
{
	return STATE_ID::MOVE;
}