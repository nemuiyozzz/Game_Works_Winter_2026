#include "PlayerSprintState.h"
#include "PlayerIdleState.h"
#include "PlayerMoveState.h"
#include "PlayerJumpState.h"
#include "PlayerAttackComboState.h"
#include "PlayerEvadeState.h"

void PlayerSprintState::EnterState(PlayerActions& action)
{
	action.PlaySprintAnimation();
}

std::shared_ptr<IPlayerState> PlayerSprintState::UpdateState(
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

	if (!action.CheckSprintHeld())
	{
		return std::make_shared<PlayerMoveState>();
	}

	// 交戦中のみスタミナを消費する
	if (action.CheckInCombat())
	{
		float sprintStaminaCost =
			PlayerActions::COST_SPRINT_PER_SECOND * deltaTime; 
		if (!action.TryConsumeStamina(sprintStaminaCost))
		{
			return std::make_shared<PlayerMoveState>();
		}
	}

	if (!action.MoveSprint())
	{
		return std::make_shared<PlayerIdleState>();
	}

	return nullptr;
}

void PlayerSprintState::ExitState(PlayerActions& action)
{
}

IPlayerState::STATE_ID PlayerSprintState::GetStateId(void) const
{
	return STATE_ID::SPRINT;
}