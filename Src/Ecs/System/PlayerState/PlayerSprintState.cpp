#include "PlayerSprintState.h"
#include "PlayerIdleState.h"
#include "PlayerMoveState.h"
#include "PlayerJumpState.h"
#include "PlayerAttackComboState.h"
#include "PlayerDualAttackState.h"
#include "PlayerEvadeState.h"
#include "PlayerClawAimState.h"
#include "PlayerArtsPrepState.h"
#include "PlayerCriticalHitState.h"

void PlayerSprintState::EnterState(PlayerActions& action)
{
	action.SetSprinting(true);
	action.PlaySprintAnimation();
	prevAnimProgress_ = 0.0f;
}

std::shared_ptr<IPlayerState> PlayerSprintState::UpdateState(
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

	if (action.CheckSprintTriggered())
	{
		action.SetSprinting(false);
		return std::make_shared<PlayerMoveState>();
	}

	// 交戦中のみスタミナを消費する
	if (action.CheckInCombat())
	{
		float sprintStaminaCost =
			PlayerActions::COST_SPRINT_PER_SECOND * deltaTime; 
		if (!action.TryConsumeStamina(sprintStaminaCost))
		{
			action.SetSprinting(false);
			return std::make_shared<PlayerMoveState>();
		}
	}

	if (!action.MoveSprint())
	{
		action.SetSprinting(false);
		return std::make_shared<PlayerIdleState>();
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

void PlayerSprintState::ExitState(PlayerActions& action)
{
}

IPlayerState::STATE_ID PlayerSprintState::GetStateId(void) const
{
	return STATE_ID::SPRINT;
}