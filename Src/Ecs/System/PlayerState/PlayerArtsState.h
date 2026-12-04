#pragma once

#include "IPlayerState.h"

/// @brief アーツ「襲撃の楔（鉄杭）」の発動ステート（無敵＆広範囲高火力＋怯み）
class PlayerArtsState : public IPlayerState
{
public:

	/// @brief コンストラクタ
	/// @param isFullCharge フルタメ発動ならtrue（即撃ちならfalse）
	explicit PlayerArtsState(bool isFullCharge = false);

	/// @brief デストラクタ
	~PlayerArtsState(void) override = default;

	/// @brief ゲージ消費・踏み込み・発動アニメーション再生を行う
	/// @param action プレイヤーアクション窓口Facade
	void EnterState(PlayerActions& action) override;

	/// @brief 発動タイミングでの範囲爆発実行と無敵維持・終了判定を行う
	/// @param action プレイヤーアクション窓口Facade
	/// @param deltaTime フレーム経過時間
	/// @return 遷移先のステート（継続時はnullptr）
	std::shared_ptr<IPlayerState> UpdateState(
		PlayerActions& action, float deltaTime) override;

	/// @brief 後処理を行う
	/// @param action プレイヤーアクション窓口Facade
	void ExitState(PlayerActions& action) override;

	/// @brief ステートIDを取得する
	/// @return STATE_ID::ARTS
	STATE_ID GetStateId(void) const override;

private:

	bool isFullCharge_ = false;     // フルタメ発動フラグ
	bool hasTriggeredBlast_ = false;// 鉄杭爆発を実行済みか
};
