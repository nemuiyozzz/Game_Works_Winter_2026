#include "../../../../Pch.h"
#include "EnemyBossChaseState.h"
#include "EnemyBossAttackPrepState.h"
#include "EnemyBossReturnState.h"
#include "../EnemyActionFacade.h"

void EnemyBossChaseState::EnterState(EnemyActionFacade& action)
{
	action.SetPlayerDetected(true);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::RUN, true);
}

std::shared_ptr<IEnemyState> EnemyBossChaseState::UpdateState(
	EnemyActionFacade& action, const VECTOR& playerPosition, float /*deltaTime*/)
{
	if (!action.CheckPlayerInSphericalAggro(playerPosition))
	{
		action.SetPlayerDetected(false);
		return std::make_shared<EnemyBossReturnState>();
	}

	action.SetPlayerDetected(true);

	if (action.CheckCanStartAttack(playerPosition))
	{
		return std::make_shared<EnemyBossAttackPrepState>();
	}

	// 攻撃範囲内にいる間は走り続けず、その場でプレイヤーの方を向いて構える
	if (action.CheckInAttackRange(playerPosition))
	{
		action.StopHorizontalMovement();
		action.FaceTarget(playerPosition);
		action.PlayAnimationIfNotPlaying(EnemyComponent::ENEMY_ANIM::IDLE, true);
		return nullptr;
	}

	action.PlayAnimationIfNotPlaying(EnemyComponent::ENEMY_ANIM::RUN, true);
	action.MoveTowardsPlayer(playerPosition);
	return nullptr;
}

void EnemyBossChaseState::ExitState(EnemyActionFacade& /*action*/)
{
}
