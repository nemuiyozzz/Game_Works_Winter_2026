#pragma once

#include "IPlayerState.h"

/// @brief プレイヤーの両手同時攻撃状態を表すステートクラス
class PlayerDualAttackState : public IPlayerState
{
public:

	/// @brief コンストラクタ
	PlayerDualAttackState(void) = default;

	/// @brief デストラクタ
	~PlayerDualAttackState(void) override = default;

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

	/// @brief ステート種別IDを取得する
	/// @return ステートID
	STATE_ID GetStateId(void) const override;

private:

	bool hasPlayedSwingSe_ = false; // 素振りSEを再生済みか
};
