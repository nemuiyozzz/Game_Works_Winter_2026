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
	prevAnimProgress_ = 0.0f;
}

std::shared_ptr<IPlayerState> PlayerMoveState::UpdateState(
	PlayerActions& action, float deltaTime)
{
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

	if (!action.MoveNormal())
	{
		return std::make_shared<PlayerIdleState>();
	}

	if (action.CheckSprintTriggered())
	{
		action.SetSprinting(true);
		return std::make_shared<PlayerSprintState>();
	}

	if (action.CheckGrounded())
	{
		constexpr float STEP_PHASE_1 = 0.25f;
		constexpr float STEP_PHASE_2 = 0.75f;
		const float currentProgress = action.GetAnimationProgress();
		const bool crossedStep1 = (prevAnimProgress_ < STEP_PHASE_1 && currentProgress >= STEP_PHASE_1);
		const bool crossedStep2 = (prevAnimProgress_ < STEP_PHASE_2 && currentProgress >= STEP_PHASE_2);

		if (crossedStep1 || crossedStep2)
		{
			action.PlayFootstepSound();
		}

		prevAnimProgress_ = currentProgress;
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