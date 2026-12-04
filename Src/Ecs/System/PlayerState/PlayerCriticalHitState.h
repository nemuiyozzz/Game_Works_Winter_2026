#pragma once

#include "IPlayerState.h"
#include "../../Entity.h"

/// @brief 体勢を崩した敵への致命の一撃ステート（無敵＆カメラズーム演出）
class PlayerCriticalHitState : public IPlayerState
{
public:

	/// @brief コンストラクタ
	/// @param targetEnemy 致命の一撃を与える対象エネミー
	explicit PlayerCriticalHitState(Entity targetEnemy);

	/// @brief デストラクタ
	~PlayerCriticalHitState(void) override = default;

	/// @brief 位置整列・無敵付与・カメラズーム・致命アニメ再生を行う
	/// @param action プレイヤーアクション窓口Facade
	void EnterState(PlayerActions& action) override;

	/// @brief 無敵維持と確定ダメージタイミング・終了判定を行う
	/// @param action プレイヤーアクション窓口Facade
	/// @param deltaTime フレーム経過時間
	/// @return 遷移先のステート（継続時はnullptr）
	std::shared_ptr<IPlayerState> UpdateState(
		PlayerActions& action, float deltaTime) override;

	/// @brief カメラズームを元に戻して終了する
	/// @param action プレイヤーアクション窓口Facade
	void ExitState(PlayerActions& action) override;

	/// @brief ステートIDを取得する
	/// @return STATE_ID::CRITICAL_HIT
	STATE_ID GetStateId(void) const override;

private:

	Entity targetEnemy_ = NULL_ENTITY; // 致命対象エネミー
	bool hasDealtDamage_ = false;      // 致命ダメージを適用済みか
};
