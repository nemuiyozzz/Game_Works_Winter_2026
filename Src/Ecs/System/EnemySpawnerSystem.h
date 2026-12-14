#pragma once

#include "ISystem.h"

/// @brief EnemySpawnerComponent に基づきエネミーを生成・管理するシステム
class EnemySpawnerSystem : public ISystem
{
public:

	EnemySpawnerSystem(void) = default;
	~EnemySpawnerSystem(void) override = default;

	/// @brief 毎フレームのスポーン判定とエネミー生成
	void Update(EcsRegistry& registry) override;

private:

	

	/// @brief 指定スポナーの位置周囲にエネミーを1体生成する
	void SpawnOne(
		EcsRegistry& registry,
		const VECTOR& centerPosition,
		struct EnemySpawnerComponent& spawner);

	/// @brief 中心座標と半径から円周内のランダムなX-Z座標を算出する
	VECTOR GetRandomPositionInCircle(const VECTOR& center, float radius) const;

	/// @brief 指定X-Z座標の直下にあるステージ/建物の地面Y座標を取得する
	float SampleGroundY(EcsRegistry& registry, float x, float z, float fallbackY) const;
};
