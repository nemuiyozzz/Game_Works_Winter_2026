#include "../../Pch.h"
#include "EnemySpawnerSystem.h"
#include "../ActorFactory.h"
#include "../Component/TransformComponent.h"
#include "../Component/EnemyComponent.h"
#include "../Component/EnemySpawnerComponent.h"
#include "../../Engine/System/Time/TimeManager.h"
#include <algorithm>
#include <cmath>

namespace
{
	/// @brief 中心座標と半径から円周内のランダムなX-Z座標を算出する
	VECTOR GetRandomPositionInCircle(const VECTOR& center, float radius)
	{
		float randR = static_cast<float>(GetRand(10000)) / 10000.0f;
		float randTheta = static_cast<float>(GetRand(10000)) / 10000.0f;

		float r = radius * std::sqrt(randR);
		float theta = randTheta * DX_PI_F * 2.0f;

		return VAdd(center, VGet(r * std::cos(theta), 0.0f, r * std::sin(theta)));
	}
}

void EnemySpawnerSystem::Update(EcsRegistry& registry)
{
	auto spawners = registry.GetEntitiesWith<TransformComponent, EnemySpawnerComponent>();
	float deltaTime = TimeManager::GetInstance().GetDeltaTime();

	for (Entity spawnerEntity : spawners)
	{
		const VECTOR centerPos = registry.GetComponent<TransformComponent>(spawnerEntity).position;
		EnemySpawnerComponent& spawner = registry.GetComponent<EnemySpawnerComponent>(spawnerEntity);

		// すでに破棄された（倒された）エンティティを管理リストから除外する
		spawner.spawnedEntities.erase(
			std::remove_if(
				spawner.spawnedEntities.begin(),
				spawner.spawnedEntities.end(),
				[&registry](Entity e)
				{
					return !registry.HasComponent<EnemyComponent>(e);
				}),
			spawner.spawnedEntities.end());

		if (!spawner.isLoopSpawn && spawner.isInitialSpawnDone)
		{
			continue;
		}

		if (static_cast<int>(spawner.spawnedEntities.size()) >= spawner.maxCount)
		{
			spawner.spawnTimer = 0.0f;
			continue;
		}

		// 間隔0以下なら上限まで一括生成する
		if (spawner.spawnInterval <= 0.0f)
		{
			while (static_cast<int>(spawner.spawnedEntities.size()) < spawner.maxCount)
			{
				SpawnOne(registry, centerPos, spawner);
			}
			spawner.isInitialSpawnDone = true;
			continue;
		}

		spawner.spawnTimer += deltaTime;
		if (spawner.spawnTimer >= spawner.spawnInterval)
		{
			spawner.spawnTimer = 0.0f;
			SpawnOne(registry, centerPos, spawner);
			if (static_cast<int>(spawner.spawnedEntities.size()) >= spawner.maxCount)
			{
				spawner.isInitialSpawnDone = true;
			}
		}
	}
}

void EnemySpawnerSystem::SpawnOne(
	EcsRegistry& registry,
	const VECTOR& centerPosition,
	EnemySpawnerComponent& spawner)
{
	Entity enemy = ActorFactory::CreateActor(registry, spawner.actorRecipeName);
	if (enemy == NULL_ENTITY)
	{
		return;
	}

	if (registry.HasComponent<TransformComponent>(enemy))
	{
		TransformComponent& transform = registry.GetComponent<TransformComponent>(enemy);
		VECTOR spawnPos = GetRandomPositionInCircle(centerPosition, spawner.spawnRadius);

		transform.position = spawnPos;
		transform.localPosition = spawnPos;
		transform.previousPosition = spawnPos;
	}

	spawner.spawnedEntities.push_back(enemy);
}
