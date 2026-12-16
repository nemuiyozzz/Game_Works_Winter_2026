#pragma once

#include "IPlayerState.h"
#include "PlayerActions.h"

/// @brief プレイヤーの通常移動状態を表すステートクラス
class PlayerMoveState : public IPlayerState
{
public:

	/// @brief コンストラクタ
	PlayerMoveState(void) = default;

	/// @brief デストラクタ
	~PlayerMoveState(void) override = default;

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
	/// @return STATE_ID::MOVE
	STATE_ID GetStateId(void) const override;

private:

	float prevAnimProgress_ = 0.0f; // 前フレームのアニメーション進行割合（0.0〜1.0）
};