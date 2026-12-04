#pragma once

#include "IPlayerState.h"
#include "PlayerActions.h"

/// @brief スキルボタン長押し中に敵・地面・オブジェクトを選択する照準ステート
class PlayerClawAimState : public IPlayerState
{
public:

	/// @brief コンストラクタ
	PlayerClawAimState(void) = default;

	/// @brief デストラクタ
	~PlayerClawAimState(void) override = default;

	/// @brief 照準開始時のターゲット初期検索と待機アニメ再生を行う
	/// @param action プレイヤーアクション窓口Facade
	void EnterState(PlayerActions& action) override;

	/// @brief 長押し中は照準ターゲットを更新し、離した瞬間にクローショットを発射する
	/// @param action プレイヤーアクション窓口Facade
	/// @param deltaTime フレーム経過時間
	/// @return 遷移先のステート（継続時はnullptr）
	std::shared_ptr<IPlayerState> UpdateState(
		PlayerActions& action, float deltaTime) override;

	/// @brief エイム表示フラグを解除する
	/// @param action プレイヤーアクション窓口Facade
	void ExitState(PlayerActions& action) override;

	/// @brief ステートIDを取得する
	/// @return STATE_ID::CLAW_AIM
	STATE_ID GetStateId(void) const override;

private:

	PlayerActions::ClawShotTarget aimTarget_{}; // 現在の照準ターゲット情報
};
