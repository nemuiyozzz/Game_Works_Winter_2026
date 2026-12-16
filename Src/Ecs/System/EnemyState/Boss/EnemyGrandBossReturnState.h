#pragma once

#include "../IEnemyState.h"

/// @brief 大ボス（鈴玉狩り）専用：初期位置への帰還ステート
class EnemyGrandBossReturnState : public IEnemyState
{
public:

	void EnterState(EnemyActionFacade& action) override;
	std::shared_ptr<IEnemyState> UpdateState(
		EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime) override;
	void ExitState(EnemyActionFacade& action) override;
	EnemyComponent::AI_STATE GetStateId(void) const override { return EnemyComponent::AI_STATE::RETURN; }
};
