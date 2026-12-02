#include "../../../../Pch.h"
#include "EnemyBossAttackState.h"
#include "EnemyBossChaseState.h"
#include "../EnemyActionFacade.h"

namespace
{
	constexpr float BOSS_ATTACK_FALLBACK_DURATION = 2.0f; // 攻撃の保険秒数
	constexpr float BOSS_HIT_START_TIME = 0.15f;          // 武器コライダーをオンにする開始秒数
	constexpr float BOSS_ATTACK_COOLDOWN = 0.6f;          // 次攻撃までのクールダウン秒数
}

void EnemyBossAttackState::EnterState(EnemyActionFacade& action)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);
	action.SetWeaponActive(false, false);
	action.PlayAnimation(EnemyComponent::ENEMY_ANIM::BOSS_ATTACK, false);
}

std::shared_ptr<IEnemyState> EnemyBossAttackState::UpdateState(
	EnemyActionFacade& action, const VECTOR& /*playerPosition*/, float /*deltaTime*/)
{
	action.StopHorizontalMovement();
	action.SetPlayerDetected(true);

	const float currentTimer = action.GetStateTimer();
	const bool isAnimationEnded = action.CheckAnimationEnded();
	const bool isHitActiveWindow = (currentTimer >= BOSS_HIT_START_TIME && !isAnimationEnded);
	action.SetWeaponActive(isHitActiveWindow, false);

	if (isAnimationEnded || currentTimer >= BOSS_ATTACK_FALLBACK_DURATION)
	{
		action.SetAttackCooldown(BOSS_ATTACK_COOLDOWN);
		return std::make_shared<EnemyBossChaseState>();
	}

	return nullptr;
}

void EnemyBossAttackState::ExitState(EnemyActionFacade& action)
{
	action.SetWeaponActive(false, false);
}
