#pragma once

#include "IPlayerState.h"
#include "PlayerActions.h"

/// @brief プレイヤーの回避（無敵ステップ）状態を表すステートクラス
class PlayerEvadeState : public IPlayerState
{
public:

	/// @brief コンストラクタ
	PlayerEvadeState(void) = default;

	/// @brief デストラクタ
	~PlayerEvadeState(void) override = default;

	/// @brief ステート開始時の処理を行う
	/// @param action プレイヤーアクション窓口Facade
	void EnterState(PlayerActions& action) override;

	/// @brief ステート更新処理を行う
	/// @param action プレイヤーアクション窓口Facade
	/// @param deltaTime フレーム経過時間
	/// @return 遷移先のステート（継続時はnullptr）
	std::shared_ptr<IPlayerState> UpdateState(
		PlayerActions& action, float deltaTime) override;

	/// @brief ステート終了時の処理を行う
	/// @param action プレイヤーアクション窓口Facade
	void ExitState(PlayerActions& action) override;

	/// @brief ステートIDを取得する
	/// @return STATE_ID::EVADE
	STATE_ID GetStateId(void) const override;
};