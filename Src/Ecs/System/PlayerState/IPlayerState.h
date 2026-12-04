#pragma once

#include <memory>

class PlayerActions;

/// @brief プレイヤーステートの基底インターフェースクラス
class IPlayerState
{
public:

	// プレイヤーのステート種別
	enum class STATE_ID
	{
		IDLE,             // 待機
		MOVE,             // 通常移動
		SPRINT,           // 疾走（ナイトレイン風ダッシュ）
		JUMP,             // ジャンプ（空中）
		JUMP_ATTACK,      // ジャンプ攻撃
		ATTACK_COMBO,     // 地上コンボ攻撃
		DUAL_ATTACK,      // 両手同時攻撃
		CRITICAL_HIT,     // 致命の一撃
		CLAW_AIM,         // スキル：クローショット長押し照準
		CLAW_SHOT,        // スキル：クローショット（鉤爪射出・移動）
		CLAW_DASH_ATTACK, // スキル派生：クローダッシュ攻撃
		ARTS_PREP,        // アーツ：襲撃の楔（タメ予備動作）
		ARTS,             // アーツ：襲撃の楔（発動）
		EVADE,            // 回避（無敵ステップ）
		DAMAGE            // 被ダメージ
	};

	/// @brief コンストラクタ
	IPlayerState(void) = default;

	/// @brief 仮想デストラクタ
	virtual ~IPlayerState(void) = default;

	/// @brief ステート開始時の処理を行う
	/// @param action プレイヤーアクション窓口Facade
	virtual void EnterState(PlayerActions& action) = 0;

	/// @brief ステート更新処理を行う
	/// @param action プレイヤーアクション窓口Facade
	/// @param deltaTime フレーム経過時間
	/// @return 遷移先のステート（継続時はnullptr）
	virtual std::shared_ptr<IPlayerState> UpdateState(
		PlayerActions& action, float deltaTime) = 0;

	/// @brief ステート終了時の処理を行う
	/// @param action プレイヤーアクション窓口Facade
	virtual void ExitState(PlayerActions& action) = 0;

	/// @brief ステートIDを取得する
	/// @return ステート種別ID
	virtual STATE_ID GetStateId(void) const = 0;
};