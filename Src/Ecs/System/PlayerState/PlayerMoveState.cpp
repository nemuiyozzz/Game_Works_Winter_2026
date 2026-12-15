#include "PlayerMoveState.h"
#include "PlayerIdleState.h"
#include "PlayerSprintState.h"
#include "PlayerJumpState.h"
#include "PlayerAttackComboState.h"
#include "PlayerDualAttackState.h"
#include "PlayerEvadeState.h"
#include "PlayerClawAimState.h"
#include "PlayerArtsPrepState.h"
#include "PlayerCriticalHitState.h"

void PlayerMoveState::EnterState(PlayerActions& action)
{
	action.PlayMoveAnimation();
}

std::shared_ptr<IPlayerState> PlayerMoveState::UpdateState(
	PlayerActions& action, float deltaTime)
{
	if (action.CheckArtsTriggered() && action.CanUseArts())
	{
		return std::make_shared<PlayerArtsPrepState>();
	}

	if (action.CheckSkillTriggered() && action.CanUseSkill())
	{
		return std::make_shared<PlayerClawAimState>();
	}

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
			if (action.CheckCanDualWield())
			{
				return std::make_shared<PlayerDualAttackState>();
			}
			return std::make_shared<PlayerAttackComboState>(PlayerActions::ATTACK_HAND::LEFT, 0);
		}
	}

	if (action.CheckAttackTriggered())
	{
		const Entity criticalTarget = action.FindCriticalTarget(32.0f);
		if (criticalTarget != NULL_ENTITY)
		{
			return std::make_shared<PlayerCriticalHitState>(criticalTarget);
		}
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

	if (action.CheckSprintTriggered())
	{
		action.SetSprinting(true);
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