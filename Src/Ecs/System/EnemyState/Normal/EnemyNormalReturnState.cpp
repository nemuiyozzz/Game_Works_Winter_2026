#include "../../../../Pch.h"
#include "EnemyNormalReturnState.h"
#include "EnemyNormalIdleState.h"
#include "EnemyNormalChaseState.h"
#include "../EnemyActionFacade.h"

void EnemyNormalReturnState::EnterState(EnemyActionFacade& action)
{
	action.SetPlayerDetected(false);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::WALK, true);
}

std::shared_ptr<IEnemyState> EnemyNormalReturnState::UpdateState(
	EnemyActionFacade& action, const VECTOR& playerPosition, float /*deltaTime*/)
{
	action.SetPlayerDetected(false);

	if (action.CheckPlayerInConeVision(playerPosition))
	{
		action.SetPlayerDetected(true);
		return std::make_shared<EnemyNormalChaseState>();
	}

	if (action.CheckArrivedAtHome())
	{
		action.StopHorizontalMovement();
		return std::make_shared<EnemyNormalIdleState>();
	}

	action.MoveTowardsHome();
	return nullptr;
}

void EnemyNormalReturnState::ExitState(EnemyActionFacade& /*action*/)
{
}
