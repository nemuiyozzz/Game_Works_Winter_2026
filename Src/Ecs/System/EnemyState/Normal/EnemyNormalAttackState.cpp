#include "../../../../Pch.h"
#include "EnemyNormalAttackState.h"
#include "EnemyNormalChaseState.h"
#include "../EnemyActionFacade.h"

namespace
{
	constexpr float ATTACK_FALLBACK_DURATION = 2.0f; // アニメ終了判定の保険秒数
	constexpr float ATTACK_HIT_START_TIME = 0.15f;   // 武器コライダーをオンにする開始秒数
	constexpr float ATTACK_COOLDOWN = 1.5f;          // 次の攻撃までのクールダウン秒数
}

void EnemyNormalAttackState::EnterState(EnemyActionFacade& action)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);
	action.SetWeaponActive(false, false);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::ATTACK_SLASH, false);
}

std::shared_ptr<IEnemyState> EnemyNormalAttackState::UpdateState(
	EnemyActionFacade& action, const VECTOR& /*playerPosition*/, float /*deltaTime*/)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);

	const float currentTimer = action.GetStateTimer();
	const bool isAnimationEnded = action.CheckAnimationEnded();
	const bool isHitActiveWindow = (currentTimer >= ATTACK_HIT_START_TIME && !isAnimationEnded);
	action.SetWeaponActive(isHitActiveWindow, false);

	if (isAnimationEnded || currentTimer >= ATTACK_FALLBACK_DURATION)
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
