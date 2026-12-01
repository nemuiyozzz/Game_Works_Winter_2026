#pragma once

#include "../IEnemyState.h"

/// @brief 中ボス：攻撃予備動作（溜め）ステート
class EnemyBossAttackPrepState : public IEnemyState
{
public:

	void EnterState(EnemyActionFacade& action) override;
	std::shared_ptr<IEnemyState> UpdateState(
		EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime) override;
	void ExitState(EnemyActionFacade& action) override;
	EnemyComponent::AI_STATE GetStateId(void) const override { return EnemyComponent::AI_STATE::ATTACK; }
};
