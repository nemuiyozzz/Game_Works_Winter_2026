#pragma once

#include "../IEnemyState.h"

/// @brief 中ボス：発見時の咆哮ステート
class EnemyBossRoarState : public IEnemyState
{
public:

	void EnterState(EnemyActionFacade& action) override;
	std::shared_ptr<IEnemyState> UpdateState(
		EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime) override;
	void ExitState(EnemyActionFacade& action) override;
	EnemyComponent::AI_STATE GetStateId(void) const override { return EnemyComponent::AI_STATE::CHASE; }
};
