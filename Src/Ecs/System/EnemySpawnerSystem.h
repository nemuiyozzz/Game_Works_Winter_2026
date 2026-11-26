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
};
