#include "../../../../Pch.h"
#include "EnemyNormalChaseState.h"
#include "EnemyNormalAttackState.h"
#include "EnemyNormalReturnState.h"
#include "../EnemyActionFacade.h"

void EnemyNormalChaseState::EnterState(EnemyActionFacade& action)
{
	action.SetPlayerDetected(true);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::RUN, true);
}

std::shared_ptr<IEnemyState> EnemyNormalChaseState::UpdateState(
	EnemyActionFacade& action, const VECTOR& playerPosition, float /*deltaTime*/)
{
	// 発見後は球状（360度）範囲内にいる限り回り込まれても見失わず追跡する
	if (!action.CheckPlayerInSphericalAggro(playerPosition))
	{
		action.SetPlayerDetected(false);
		return std::make_shared<EnemyNormalReturnState>();
	}

	action.SetPlayerDetected(true);

	if (action.CheckCanStartAttack(playerPosition))
	{
		return std::make_shared<EnemyNormalAttackState>();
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

void EnemyNormalChaseState::ExitState(EnemyActionFacade& /*action*/)
{
}
