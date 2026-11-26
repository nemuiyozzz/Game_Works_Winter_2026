#pragma once

#include <string>
#include <vector>
#include "../Entity.h"

/// @brief エネミーのスポーン条件と生成済みエンティティを保持するコンポーネント
struct EnemySpawnerComponent
{
	std::wstring actorRecipeName = L"Enemy"; // 生成するアクターのレシピ名
	float spawnRadius = 70.0f;               // スポーン中心からの配置半径
	int maxCount = 1;                       // 最大同時スポーン数
	float spawnInterval = 0.0f;              // 補充間隔（0以下なら初回に一括生成）
	float spawnTimer = 0.0f;                 // 経過タイマー
	bool isLoopSpawn = false;                // 撃破後に再スポーンするか
	bool isInitialSpawnDone = false;         // 初回スポーン完了フラグ
	std::vector<Entity> spawnedEntities;     // このスポナーが生成したエンティティ一覧
};
