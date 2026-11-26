#include "../../../../Pch.h"
#include "EnemyBossIdleState.h"
#include "../Normal/EnemyNormalChaseState.h"
#include "../EnemyActionFacade.h"

void EnemyBossIdleState::EnterState(EnemyActionFacade& action)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(false);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::IDLE, true);
}

std::shared_ptr<IEnemyState> EnemyBossIdleState::UpdateState(
	EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime)
{
	constexpr float SEARCH_ROTATE_SPEED_RAD = 0.6f; // 約35度/秒で周囲を見回す

	action.StopHorizontalMovement();
	action.SetPlayerDetected(false);
	action.RotateSearch(deltaTime, SEARCH_ROTATE_SPEED_RAD);

	if (action.CheckPlayerInConeVision(playerPosition))
	{
		action.SetPlayerDetected(true);
		// TODO: 中ボス用の追跡・攻撃ステートを追加したらここを差し替える
		return std::make_shared<EnemyNormalChaseState>();
	}

	return nullptr;
}

void EnemyBossIdleState::ExitState(EnemyActionFacade& /*action*/)
{
}
