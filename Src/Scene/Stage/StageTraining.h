#pragma once

#include "StageBase.h"

/// @brief チュートリアル（訓練場）ステージクラス
class StageTraining : public StageBase
{
public:

	// プレイヤーの初期スポーン座標（フォールバック用）
	static constexpr VECTOR SPAWN_POSITION = { 0.0f, 220.0f, -120.0f };

	/// @brief コンストラクタ
	/// @param registry ECSデータベースの参照
	StageTraining(EcsRegistry& registry);

	/// @brief デストラクタ
	~StageTraining(void) override = default;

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

	Entity tutorialEnemyEntity_ = NULL_ENTITY; // チュートリアル用雑魚敵エンティティ
	Entity zoneDamageEntity_ = NULL_ENTITY;    // 急速収縮ダメージエリアエンティティ
	float currentZoneRadius_ = 320.0f;         // 現在の安全地帯半径
	bool hasSpawnedEnemy_ = false;             // 雑魚敵を出現済みか
	bool hasStartedZone_ = false;              // ダメージエリアを開始済みか

	/// @brief 村内の地面高さを取得する
	float SampleGroundY(float x, float z, float fallbackY) const;
};
