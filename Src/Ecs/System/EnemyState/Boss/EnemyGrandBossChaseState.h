#pragma once

#include "../IEnemyState.h"

/// @brief 大ボス（鈴玉狩り）専用：追跡・距離別攻撃抽選ステート
class EnemyGrandBossChaseState : public IEnemyState
{
public:

	void EnterState(EnemyActionFacade& action) override;
	std::shared_ptr<IEnemyState> UpdateState(
		EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime) override;
	void ExitState(EnemyActionFacade& action) override;
	EnemyComponent::AI_STATE GetStateId(void) const override { return EnemyComponent::AI_STATE::CHASE; }

private:

	float attackDecisionTimer_ = 0.0f; // 攻撃抽選の間隔管理タイマー

	/// @brief プレイヤーとの距離に応じた攻撃パターンを抽選して遷移先を生成する
	std::shared_ptr<IEnemyState> SelectAttackByDistance(float distance) const;
};
