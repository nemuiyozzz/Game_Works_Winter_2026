#pragma once

#include "IPlayerState.h"

/// @brief クローショット移動からの派生ダッシュ攻撃ステート
class PlayerClawDashAttackState : public IPlayerState
{
public:

	/// @brief コンストラクタ
	PlayerClawDashAttackState(void) = default;

	/// @brief デストラクタ
	~PlayerClawDashAttackState(void) override = default;

	/// @brief クローダッシュ攻撃開始時の踏み込みとアニメ再生を行う
	/// @param action プレイヤーアクション窓口Facade
	void EnterState(PlayerActions& action) override;

	/// @brief 攻撃判定の有効化と終了判定を行う
	/// @param action プレイヤーアクション窓口Facade
	/// @param deltaTime フレーム経過時間
	/// @return 遷移先のステート（継続時はnullptr）
	std::shared_ptr<IPlayerState> UpdateState(
		PlayerActions& action, float deltaTime) override;

	/// @brief 武器コライダーを無効化して終了する
	/// @param action プレイヤーアクション窓口Facade
	void ExitState(PlayerActions& action) override;

	/// @brief ステートIDを取得する
	/// @return STATE_ID::CLAW_DASH_ATTACK
	STATE_ID GetStateId(void) const override;
};
