#include "../../../../Pch.h"
#include "EnemyBossAttackPrepState.h"
#include "EnemyBossAttackState.h"
#include "../EnemyActionFacade.h"

namespace
{
	constexpr float PREP_FALLBACK_DURATION = 1.2f; // 予備動作の保険秒数
}

void EnemyBossAttackPrepState::EnterState(EnemyActionFacade& action)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::BOSS_ATTACK_PREP, false);
}

std::shared_ptr<IEnemyState> EnemyBossAttackPrepState::UpdateState(
	EnemyActionFacade& action, const VECTOR& /*playerPosition*/, float /*deltaTime*/)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);

	if (action.CheckAnimationEnded() || action.GetStateTimer() >= PREP_FALLBACK_DURATION)
	{
		return std::make_shared<EnemyBossAttackState>();
	}

	return nullptr;
}

void EnemyBossAttackPrepState::ExitState(EnemyActionFacade& /*action*/)
{
}
