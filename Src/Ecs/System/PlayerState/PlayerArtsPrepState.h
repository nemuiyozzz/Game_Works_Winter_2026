#pragma once

#include "IPlayerState.h"

/// @brief アーツ「襲撃の楔」のタメ予備動作ステート（無敵あり）
class PlayerArtsPrepState : public IPlayerState
{
public:

	/// @brief コンストラクタ
	PlayerArtsPrepState(void) = default;

	/// @brief デストラクタ
	~PlayerArtsPrepState(void) override = default;

	/// @brief 予備動作アニメーション再生と無敵状態の開始を行う
	/// @param action プレイヤーアクション窓口Facade
	void EnterState(PlayerActions& action) override;

	/// @brief タメ入力保持を監視し、解放または最大タメでアーツ発動へ遷移する
	/// @param action プレイヤーアクション窓口Facade
	/// @param deltaTime フレーム経過時間
	/// @return 遷移先のステート（継続時はnullptr）
	std::shared_ptr<IPlayerState> UpdateState(
		PlayerActions& action, float deltaTime) override;

	/// @brief ステート終了時の後処理を行う
	/// @param action プレイヤーアクション窓口Facade
	void ExitState(PlayerActions& action) override;

	/// @brief ステートIDを取得する
	/// @return STATE_ID::ARTS_PREP
	STATE_ID GetStateId(void) const override;

private:

	bool hasPlayedLockSound_ = false; // 2段階目（フルタメ成立）カチッ音再生済みフラグ
};
