#include "../../Pch.h"
#include "EnemySpawnerSystem.h"
#include "../ActorFactory.h"
#include "../Component/TransformComponent.h"
#include "../Component/EnemyComponent.h"
#include "../Component/EnemySpawnerComponent.h"
#include "../Component/CollisionComponent.h"
#include "../../Engine/Physics/Collider/ColliderBase.h"
#include "../../Engine/Physics/Collider/ColliderModel.h"
#include "../../Engine/System/Time/TimeManager.h"
#include <algorithm>
#include <cmath>
#include "../Component/PlayerInputComponent.h"
#include "../Component/SoundComponent.h"

namespace
{
	constexpr float SPAWN_GROUND_OFFSET_Y = 2.0f;         // 地面からのわずかな浮き（めり込み防止）
	constexpr float GROUND_RAY_TOP_Y = 2000.0f;           // 地面判定用レイの開始高さ
	constexpr float GROUND_RAY_BOTTOM_Y = -1000.0f;       // 地面判定用レイの終了高さ
	constexpr float NORMAL_ACTIVATION_DISTANCE = 180.0f;  // 通常敵・中ボススポナーの起動距離
	constexpr float BOSS_ACTIVATION_DISTANCE = 85.0f;     // 大ボススポナーの起動距離（接近時のみ出現）
}

VECTOR EnemySpawnerSystem::GetRandomPositionInCircle(const VECTOR& center, float radius) const
{
	float randR = static_cast<float>(GetRand(10000)) / 10000.0f;
	float randTheta = static_cast<float>(GetRand(10000)) / 10000.0f;

	float r = radius * std::sqrt(randR);
	float theta = randTheta * DX_PI_F * 2.0f;

	return VAdd(center, VGet(r * std::cos(theta), 0.0f, r * std::sin(theta)));
}

float EnemySpawnerSystem::SampleGroundY(
	EcsRegistry& registry, float x, float z, float fallbackY) const
{
	const VECTOR rayStart = VGet(x, GROUND_RAY_TOP_Y, z);
	const VECTOR rayEnd = VGet(x, GROUND_RAY_BOTTOM_Y, z);
	float bestY = fallbackY;
	bool foundHit = false;

	auto entities = registry.GetEntitiesWith<CollisionComponent>();
	for (Entity entity : entities)
	{
		const auto& colComp = registry.GetComponent<CollisionComponent>(entity);
		for (const auto& collider : colComp.colliders)
		{
			if (collider == nullptr || collider->GetShapeType() != ColliderBase::SHAPE::MODEL)
			{
				continue;
			}

			const auto tag = collider->GetCollisionTag();
			if (tag != ColliderBase::TAG::STAGE && tag != ColliderBase::TAG::BUILDING)
			{
				continue;
			}

			const auto* modelCol = static_cast<const ColliderModel*>(collider.get());
			const int modelHandle = modelCol->GetModelHandle();
			if (modelHandle == -1)
			{
				continue;
			}

			const MV1_COLL_RESULT_POLY hit =
				MV1CollCheck_Line(modelHandle, -1, rayStart, rayEnd);
			if (hit.HitFlag != 0 && (!foundHit || hit.HitPosition.y > bestY))
			{
				bestY = hit.HitPosition.y;
				foundHit = true;
			}
		}
	}

	return bestY;
}

void EnemySpawnerSystem::Update(EcsRegistry& registry)
{
	auto players = registry.GetEntitiesWith<TransformComponent, PlayerInputComponent>();
	const bool hasPlayer = !players.empty();
	const VECTOR playerPos = hasPlayer
		? registry.GetComponent<TransformComponent>(players.front()).position
		: VGet(0.0f, 0.0f, 0.0f);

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

		if (hasPlayer)
		{
			const float activationDistance = (spawner.actorRecipeName == L"Boss")
				? BOSS_ACTIVATION_DISTANCE
				: NORMAL_ACTIVATION_DISTANCE;
			const float diffX = centerPos.x - playerPos.x;
			const float diffY = centerPos.y - playerPos.y;
			const float diffZ = centerPos.z - playerPos.z;
			const float distSq = (diffX * diffX) + (diffY * diffY) + (diffZ * diffZ);
			if (distSq > (activationDistance * activationDistance))
			{
				continue;
			}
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
		spawnPos.y = SampleGroundY(registry, spawnPos.x, spawnPos.z, centerPosition.y) + SPAWN_GROUND_OFFSET_Y;

		transform.position = spawnPos;
		transform.localPosition = spawnPos;
		transform.previousPosition = spawnPos;
	}

	spawner.spawnedEntities.push_back(enemy);

	// ボス出現時は専用SEを再生する
	if (spawner.actorRecipeName == L"Boss" && registry.HasComponent<SoundComponent>(enemy))
	{
		registry.GetComponent<SoundComponent>(enemy).playRequests.push_back(
			SoundRequest{ SOUND_ID::SE_BOSS_APPEAR, false, 0.0f });
	}
}
