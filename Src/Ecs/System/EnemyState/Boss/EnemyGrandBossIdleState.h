#pragma once

#include "../IEnemyState.h"

/// @brief 大ボス（鈴玉狩り）専用：待機・索敵ステート
class EnemyGrandBossIdleState : public IEnemyState
{
public:

	void EnterState(EnemyActionFacade& action) override;
	std::shared_ptr<IEnemyState> UpdateState(
		EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime) override;
	void ExitState(EnemyActionFacade& action) override;
	EnemyComponent::AI_STATE GetStateId(void) const override { return EnemyComponent::AI_STATE::IDLE; }
};
