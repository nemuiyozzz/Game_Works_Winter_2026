#pragma once

#include "IPlayerState.h"
#include "PlayerActions.h"

/// @brief スキル「クローショット（鉤爪）」の発射・高速移動ステート
class PlayerClawShotState : public IPlayerState
{
public:

	/// @brief コンストラクタ（短押し用：自動サーチ）
	PlayerClawShotState(void) = default;

	/// @brief コンストラクタ（長押しエイム選択用）
	/// @param presetTarget 選択済みターゲット情報
	explicit PlayerClawShotState(const PlayerActions::ClawShotTarget& presetTarget);

	/// @brief デストラクタ
	~PlayerClawShotState(void) override = default;

	/// @brief クローショット開始時のターゲット検索・クールダウン消費・アニメ再生を行う
	/// @param action プレイヤーアクション窓口Facade
	void EnterState(PlayerActions& action) override;

	/// @brief クロー引き寄せ・高速移動・派生入力判定を行う
	/// @param action プレイヤーアクション窓口Facade
	/// @param deltaTime フレーム経過時間
	/// @return 遷移先のステート（継続時はnullptr）
	std::shared_ptr<IPlayerState> UpdateState(
		PlayerActions& action, float deltaTime) override;

	/// @brief クローワイヤー表示を終了する
	/// @param action プレイヤーアクション窓口Facade
	void ExitState(PlayerActions& action) override;

	/// @brief ステートIDを取得する
	/// @return STATE_ID::CLAW_SHOT
	STATE_ID GetStateId(void) const override;

private:

	PlayerActions::ClawShotTarget target_{}; // ロック対象情報
	bool hasPresetTarget_ = false;           // 選択済みターゲットを使用するか
	bool isMovingPhase_ = false;             // ワイヤー移動・引き寄せフェーズ中か
};
