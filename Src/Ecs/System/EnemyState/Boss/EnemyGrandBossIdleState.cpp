#include "../../../../Pch.h"
#include "EnemyGrandBossIdleState.h"
#include "EnemyGrandBossChaseState.h"
#include "../EnemyActionFacade.h"

namespace
{
	constexpr float GRAND_BOSS_SEARCH_ROTATE_SPEED = 0.45f; // 威圧的な索敵回転速度
}

void EnemyGrandBossIdleState::EnterState(EnemyActionFacade& action)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(false);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::IDLE, true);
}

std::shared_ptr<IEnemyState> EnemyGrandBossIdleState::UpdateState(
	EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(false);
	action.RotateSearch(deltaTime, GRAND_BOSS_SEARCH_ROTATE_SPEED);

	if (action.CheckPlayerInConeVision(playerPosition) ||
		action.CheckPlayerInSphericalAggro(playerPosition))
	{
		action.SetPlayerDetected(true);
		return std::make_shared<EnemyGrandBossChaseState>();
	}

	return nullptr;
}

void EnemyGrandBossIdleState::ExitState(EnemyActionFacade& /*action*/)
{
}
