#pragma once

#include "../IEnemyState.h"

/// @brief 中ボスエネミー：待機・索敵ステート（中ボス用ステートの起点）
class EnemyBossIdleState : public IEnemyState
{
public:

	void EnterState(EnemyActionFacade& action) override;
	std::shared_ptr<IEnemyState> UpdateState(
		EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime) override;
	void ExitState(EnemyActionFacade& action) override;
	EnemyComponent::AI_STATE GetStateId(void) const override { return EnemyComponent::AI_STATE::IDLE; }
};
