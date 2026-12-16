#include "../../../../Pch.h"
#include "EnemyGrandBossReturnState.h"
#include "EnemyGrandBossIdleState.h"
#include "EnemyGrandBossChaseState.h"
#include "../EnemyActionFacade.h"

void EnemyGrandBossReturnState::EnterState(EnemyActionFacade& action)
{
	action.SetPlayerDetected(false);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::WALK, true);
}

std::shared_ptr<IEnemyState> EnemyGrandBossReturnState::UpdateState(
	EnemyActionFacade& action, const VECTOR& playerPosition, float /*deltaTime*/)
{
	if (action.CheckPlayerInSphericalAggro(playerPosition))
	{
		action.SetPlayerDetected(true);
		return std::make_shared<EnemyGrandBossChaseState>();
	}

	if (action.CheckArrivedAtHome())
	{
		action.StopHorizontalMovement();
		return std::make_shared<EnemyGrandBossIdleState>();
	}

	action.MoveTowardsHome();
	return nullptr;
}

void EnemyGrandBossReturnState::ExitState(EnemyActionFacade& /*action*/)
{
}
