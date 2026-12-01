#include "../../../../Pch.h"
#include "EnemyNormalAttackState.h"
#include "EnemyNormalChaseState.h"
#include "../EnemyActionFacade.h"

namespace
{
	constexpr float ATTACK_DURATION = 0.8f; // 攻撃モーションの持続秒数
	constexpr float ATTACK_COOLDOWN = 1.5f; // 次の攻撃までのクールダウン秒数
}

void EnemyNormalAttackState::EnterState(EnemyActionFacade& action)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);
	action.SetWeaponActive(true, false);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::ATTACK_SLASH, false);
}

std::shared_ptr<IEnemyState> EnemyNormalAttackState::UpdateState(
	EnemyActionFacade& action, const VECTOR& /*playerPosition*/, float /*deltaTime*/)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);

	if (action.GetStateTimer() >= ATTACK_DURATION)
	{
		action.SetAttackCooldown(ATTACK_COOLDOWN);
		return std::make_shared<EnemyNormalChaseState>();
	}

	return nullptr;
}

void EnemyNormalAttackState::ExitState(EnemyActionFacade& action)
{
	action.SetWeaponActive(false, false);
}
