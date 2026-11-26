#pragma once

#include "../IEnemyState.h"

/// @brief 雑魚エネミー：初期位置への帰還ステート
class EnemyNormalReturnState : public IEnemyState
{
public:

	void EnterState(EnemyActionFacade& action) override;
	std::shared_ptr<IEnemyState> UpdateState(
		EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime) override;
	void ExitState(EnemyActionFacade& action) override;
	EnemyComponent::AI_STATE GetStateId(void) const override { return EnemyComponent::AI_STATE::RETURN; }
};
