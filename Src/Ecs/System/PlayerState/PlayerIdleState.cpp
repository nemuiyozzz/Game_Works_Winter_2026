#include "PlayerIdleState.h"
#include "PlayerMoveState.h"
#include "PlayerSprintState.h"
#include "PlayerJumpState.h"
#include "PlayerAttackComboState.h"
#include "PlayerDualAttackState.h"
#include "PlayerEvadeState.h"
#include "PlayerClawAimState.h"
#include "PlayerArtsPrepState.h"
#include "PlayerCriticalHitState.h"

void PlayerIdleState::EnterState(PlayerActions& action)
{
	action.SetSprinting(false);
	action.StopHorizontalMovement();
	action.PlayIdleAnimation();
}

std::shared_ptr<IPlayerState> PlayerIdleState::UpdateState(PlayerActions& action,
	float detaTime)
{
	action.StopHorizontalMovement();

	if (!action.CheckIsLobbyMode() && action.CanTutorialArts() && action.CheckArtsTriggered() && action.CanUseArts())
	{
		return std::make_shared<PlayerArtsPrepState>();
	}

	if (!action.CheckIsLobbyMode() && action.CanTutorialSkill() && action.CheckSkillTriggered() && action.CanUseSkill())
	{
		return std::make_shared<PlayerClawAimState>();
	}

	if (action.CanTutorialEvade() && action.CheckEvadeTriggered())
	{
		if (action.TryConsumeStamina(PlayerActions::COST_EVADE))
		{
			return std::make_shared<PlayerEvadeState>();
		}
	}

	if (!action.CheckIsLobbyMode() && action.CanTutorialAttack() && action.CheckLeftAttackTriggered())
	{
		if (action.TryConsumeStamina(action.GetWeaponStaminaCost(PlayerActions::ATTACK_HAND::LEFT)))
		{
			if (action.CheckCanDualWield())
			{
				return std::make_shared<PlayerDualAttackState>();
			}
			return std::make_shared<PlayerAttackComboState>(PlayerActions::ATTACK_HAND::LEFT, 0);
		}
	}

	if (!action.CheckIsLobbyMode() && action.CanTutorialAttack() && action.CheckAttackTriggered())
	{
		const Entity criticalTarget = action.FindCriticalTarget(32.0f);
		if (criticalTarget != NULL_ENTITY)
		{
			return std::make_shared<PlayerCriticalHitState>(criticalTarget);
		}
		if (action.TryConsumeStamina(action.GetWeaponStaminaCost(PlayerActions::ATTACK_HAND::RIGHT)))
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
