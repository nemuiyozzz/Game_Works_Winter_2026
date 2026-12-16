#pragma once

#include "../IEnemyState.h"

/// @brief 大ボス（鈴玉狩り）専用：予備動作・攻撃・連撃遷移ステート
class EnemyGrandBossAttackState : public IEnemyState
{
public:

	/// @brief 大ボスの攻撃パターン一覧
	enum class ATTACK_PATTERN
	{
		MELEE_COMBO_1,
		MELEE_COMBO_2,
		MELEE_COMBO_3,
		SLASH_DELAY,
		THRUST,
		TELEKINESIS_SLASH_1,
		TELEKINESIS_SLASH_2,
		TELEKINESIS_SLASH_3,
		TELEKINESIS_DRILL,
		TELEKINESIS_THROW,
		SHIELD_SLAM,
		SHOULDER_TACKLE,
		GRAB,
		COUNT
	};

	/// @brief コンストラクタ
	explicit EnemyGrandBossAttackState(ATTACK_PATTERN pattern, bool skipPrep = false);

	void EnterState(EnemyActionFacade& action) override;
	std::shared_ptr<IEnemyState> UpdateState(
		EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime) override;
	void ExitState(EnemyActionFacade& action) override;
	EnemyComponent::AI_STATE GetStateId(void) const override { return EnemyComponent::AI_STATE::ATTACK; }

private:

	ATTACK_PATTERN pattern_;        // 実行中の攻撃パターン
	bool skipPrep_ = false;         // 連撃2段目以降で予備動作を省略するか
	bool isInPrepPhase_ = false;    // 現在予備動作フェーズ中か
	bool hasSpawnedArea_ = false;   // 遠隔・衝撃波判定を発生済みか
	bool hasPlayedSwingSe_ = false; // 素振りSEを再生済みか
	float phaseTimer_ = 0.0f;       // 現フェーズ内の経過時間（秒）

	/// @brief 攻撃フェーズへ移行する
	void BeginAttackPhase(EnemyActionFacade& action);
};
