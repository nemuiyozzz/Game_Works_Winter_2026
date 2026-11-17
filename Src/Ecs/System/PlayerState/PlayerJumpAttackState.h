#pragma once

#include "IPlayerState.h"
#include "PlayerActions.h"

/// @brief プレイヤーのジャンプ攻撃状態を表すステートクラス
class PlayerJumpAttackState : public IPlayerState
{
public:

	/// @brief コンストラクタ
	PlayerJumpAttackState(void) = default;

	/// @brief デストラクタ
	~PlayerJumpAttackState(void) override = default;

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
	/// @return STATE_ID::JUMP_ATTACK
	STATE_ID GetStateId(void) const override;
};