#pragma once

#include "IPlayerState.h"
#include "PlayerActions.h"

/// @brief プレイヤーの地上コンボ攻撃状態を表すステートクラス
class PlayerAttackComboState : public IPlayerState
{
public:

	// 最大コンボ段数インデックス
	static constexpr int MAX_COMBO_STEP = 2;

	/// @brief コンストラクタ
	/// @param comboStep コンボ段数
	explicit PlayerAttackComboState(PlayerActions::ATTACK_HAND hand, int comboStep = 0);

	/// @brief デストラクタ
	~PlayerAttackComboState(void) override = default;

	/// @brief ステート開始時の処理を行う
	/// @param action プレイヤーアクション窓口Facade
	void EnterState(PlayerActions& action) override;

	/// @brief ステート更新処理を行う
	/// @param action プレイヤーアクション窓口Facade
	/// @param deltaTime フレーム経過時間
	/// @return 遷移先のステート
	std::shared_ptr<IPlayerState> UpdateState(
		PlayerActions& action, float deltaTime) override;

	/// @brief ステート終了時の処理を行う
	/// @param action プレイヤーアクション窓口Facade
	void ExitState(PlayerActions& action) override;

	/// @brief ステートIDを取得する
	/// @return STATE_ID::ATTACK_COMBO
	STATE_ID GetStateId(void) const override;

private:

	// どしらの手で攻撃しているか
	PlayerActions::ATTACK_HAND hand_; 

	// 現在のコンボ段数
	int currentStep_ = 0;

	// 素振りSEを再生済みか
	bool hasPlayedSwingSe_ = false;
};
	int currentStep_;
};