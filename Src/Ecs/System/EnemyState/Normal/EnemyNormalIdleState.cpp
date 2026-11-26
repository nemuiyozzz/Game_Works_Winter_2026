#include "../../../../Pch.h"
#include "EnemyNormalIdleState.h"
#include "EnemyNormalChaseState.h"
#include "../EnemyActionFacade.h"

void EnemyNormalIdleState::EnterState(EnemyActionFacade& action)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(false);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::IDLE, true);
}

std::shared_ptr<IEnemyState> EnemyNormalIdleState::UpdateState(
	EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime)
{
	constexpr float SEARCH_ROTATE_SPEED_RAD = 0.8f; // 約45度/秒で周囲を見回す

	action.StopHorizontalMovement();
	action.SetPlayerDetected(false);
	action.RotateSearch(deltaTime, SEARCH_ROTATE_SPEED_RAD);

	if (action.CheckPlayerInConeVision(playerPosition))
	{
		action.SetPlayerDetected(true);
		return std::make_shared<EnemyNormalChaseState>();
	}

	return nullptr;
}

void EnemyNormalIdleState::ExitState(EnemyActionFacade& /*action*/)
{
}
