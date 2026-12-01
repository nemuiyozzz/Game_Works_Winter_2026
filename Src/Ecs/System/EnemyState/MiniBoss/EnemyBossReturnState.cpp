#include "../../../../Pch.h"
#include "EnemyBossReturnState.h"
#include "EnemyBossIdleState.h"
#include "EnemyBossRoarState.h"
#include "../EnemyActionFacade.h"

void EnemyBossReturnState::EnterState(EnemyActionFacade& action)
{
	action.SetPlayerDetected(false);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::WALK, true);
}

std::shared_ptr<IEnemyState> EnemyBossReturnState::UpdateState(
	EnemyActionFacade& action, const VECTOR& playerPosition, float /*deltaTime*/)
{
	action.SetPlayerDetected(false);

	if (action.CheckPlayerInConeVision(playerPosition))
	{
		action.SetPlayerDetected(true);
		return std::make_shared<EnemyBossRoarState>();
	}

	if (action.CheckArrivedAtHome())
	{
		action.StopHorizontalMovement();
		return std::make_shared<EnemyBossIdleState>();
	}

	action.MoveTowardsHome();
	return nullptr;
}

void EnemyBossReturnState::ExitState(EnemyActionFacade& /*action*/)
{
}
