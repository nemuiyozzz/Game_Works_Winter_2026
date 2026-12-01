#include "../../../../Pch.h"
#include "EnemyBossRoarState.h"
#include "EnemyBossChaseState.h"
#include "../EnemyActionFacade.h"

namespace
{
	constexpr float ROAR_FALLBACK_DURATION = 2.0f; // アニメ終了判定の保険秒数
}

void EnemyBossRoarState::EnterState(EnemyActionFacade& action)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::ROAR, false);
}

std::shared_ptr<IEnemyState> EnemyBossRoarState::UpdateState(
	EnemyActionFacade& action, const VECTOR& /*playerPosition*/, float /*deltaTime*/)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);

	if (action.CheckAnimationEnded() || action.GetStateTimer() >= ROAR_FALLBACK_DURATION)
	{
		return std::make_shared<EnemyBossChaseState>();
	}

	return nullptr;
}

void EnemyBossRoarState::ExitState(EnemyActionFacade& /*action*/)
{
}
