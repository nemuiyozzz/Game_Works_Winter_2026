#pragma once

#include "StageBase.h"

/// @brief ゲーム本番ステージクラス
class StageBattle : public StageBase
{
public:

	/// @brief 収縮ゾーンの進行フェーズ
	enum class ZONE_PHASE
	{
		WAIT,      // 収縮開始前の待機（猶予時間）
		SHRINK,    // 収縮中
		COMPLETED, // 最小半径へ到達済み
	};

	// プレイヤーの初期スポーン座標
	static constexpr VECTOR SPAWN_POSITION = { 0.0f, 0.0f, 0.0f };

	/// @brief コンストラクタ
	/// @param registry ECSデータベースの参照
	StageBattle(EcsRegistry& registry);

	/// @brief デストラクタ
	~StageBattle(void) override = default;

	/// @brief 非同期ロード処理
	void Load(void) override;

	/// @brief 初期化処理
	void Initialize(void) override;

	/// @brief 更新処理
	void Update(void) override;

	/// @brief 描画処理
	void Draw(void) override;

	/// @brief プレイヤーの初期スポーン座標を取得する
	/// @return 初期スポーン座標
	VECTOR GetPlayerSpawnPosition(void) const override;

private:

	// 収縮ゾーン関連
	float currentZoneRadius_; // バトロワエリアの現在の半径
	float zonePhaseTimer_;    // 現在フェーズの残り時間（秒）
	ZONE_PHASE zonePhase_;    // 現在の収縮フェーズ
	Entity zoneDamageEntity_; // 収縮ゾーンのダメージエリアエンティティ

	/// @brief 収縮ゾーンのタイマーと半径を更新する
	/// @param deltaTime フレーム経過時間（秒）
	void UpdateZoneTimer(float deltaTime);

	/// @brief 収縮ゾーンのタイマー状態を画面上部に描画する
	void DrawZoneTimer(void) const;

	/// @brief ステージ地形モデルから指定(X, Z)の地面Y座標をレイキャストで取得する
	float SampleStageGroundY(
		EcsRegistry& registry, float x, float z, float fallbackY) const;
};