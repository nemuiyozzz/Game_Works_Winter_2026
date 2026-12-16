#include "CollisionSystem.h"
#include "../Component/TransformComponent.h"
#include "../Component/VelocityComponent.h"
#include "../Component/CollisionComponent.h"
#include "../Component/PlayerInputComponent.h"
#include "../../Engine/Physics/Collision/CollisionCapsule.h"
#include "../../Engine/Physics/Collision/CollisionLine.h"
#include "../../Engine/Physics/Collision/CollisionSphere.h"
#include "../../Engine/Physics/Collider/ColliderBase.h"
#include "../../Engine/Physics/Collision/CollisionBox3D.h"
#include "../Component/CameraCullingComponent.h"

namespace
{
	// 押し戻し関連
	constexpr float PUSH_BACK_STATIC_RATIO = 1.0f;  // 静的オブジェクトに対する押し戻し率
	constexpr float PUSH_BACK_DYNAMIC_RATIO = 0.5f; // 動的オブジェクト同士の押し戻し率
	constexpr float GROUND_NORMAL_Y = 0.5f;         // 地面と判定する法線Yのしきい値
}

void CollisionSystem::Update(EcsRegistry& registry)
{
	auto entities = registry.GetEntitiesWith<TransformComponent, CollisionComponent>();

	// ポインタ更新と履歴の初期化
	UpdateCollidersTarget(registry, entities);

	// 距離に応じてコライダーの状態を切り替える
	ApplyDistanceCulling(registry, entities);

	// 総当たり判定と押し戻しの実行
	CheckAllCollisions(registry, entities);
}

bool CollisionSystem::CheckHitByTag(EcsRegistry& registry, 
	Entity targetEntity, ColliderBase::TAG targetTag)
{
	if (!registry.HasComponent<CollisionComponent>(targetEntity))
	{
		return false;
	}
	
	const CollisionComponent& collision =
		registry.GetComponent<CollisionComponent>(targetEntity);

	for (Entity hitEntity : collision.hitEntities)
	{
		if (!registry.HasComponent<CollisionComponent>(hitEntity))
		{
			continue;
		}
		
		const CollisionComponent& hitCollision =
			registry.GetComponent<CollisionComponent>(hitEntity);

		for (const auto& collider : hitCollision.colliders)
		{
			if (collider != nullptr && collider->GetCollisionTag() == targetTag)
			{
				return true;
			}
		}
	}

	return false;
}

void CollisionSystem::UpdateCollidersTarget(EcsRegistry& registry, 
	const std::vector<Entity>& entities)
{
	for (Entity entity : entities)
	{
		TransformComponent& transform = registry.GetComponent<TransformComponent>(entity);
		CollisionComponent& collision = registry.GetComponent<CollisionComponent>(entity);

		collision.hitEntities.clear();

		for (auto& collider : collision.colliders)
		{
			collider->SetFollowTarget(&transform);
		}
	}
}

void CollisionSystem::ApplyDistanceCulling(EcsRegistry& registry, 
	const std::vector<Entity>& entities)
{
	auto players = registry.GetEntitiesWith<TransformComponent, PlayerInputComponent>();

	if (players.empty()) { return; }

	const VECTOR playerPos = registry.GetComponent<TransformComponent>(players.front()).position;

	for (Entity entity : entities)
	{
		const TransformComponent& transform = registry.GetComponent<TransformComponent>(entity);
		CollisionComponent& collision = registry.GetComponent<CollisionComponent>(entity);
		float diffX = transform.position.x - playerPos.x;
		float diffY = transform.position.y - playerPos.y;
		float diffZ = transform.position.z - playerPos.z;
		float distSq = (diffX * diffX) + (diffY * diffY) + (diffZ * diffZ);
		bool isActive = distSq <= CULLING_DISTANCE_SQ;

		if (registry.HasComponent<CameraCullingComponent>(entity))
		{
			isActive = isActive && registry.GetComponent<CameraCullingComponent>(entity).isInCameraView;
		}

		if (registry.HasComponent<PlayerInputComponent>(entity))
		{
			isActive = true;
		}

		for (auto& collider : collision.colliders)
		{
			if (collider == nullptr) { continue; }

			if (collider->GetCollisionTag() == ColliderBase::TAG::PLAYER_WEAPON ||
				collider->GetCollisionTag() == ColliderBase::TAG::ENEMY_WEAPON)
			{
				continue;
			}

			if ((collider->GetCollisionTag() == ColliderBase::TAG::STAGE ||
				collider->GetCollisionTag() == ColliderBase::TAG::BUILDING) &&
				collider->GetShapeType() == ColliderBase::SHAPE::MODEL)
			{
				collider->SetActive(true);
			}
			else
			{
				collider->SetActive(isActive);
			}
		}
	}
}

void CollisionSystem::CheckAllCollisions(EcsRegistry& registry,
	const std::vector<Entity>& entities)
{
	struct Entry
	{
		Entity entity;
		CollisionComponent* collision;
		VECTOR pos;
		bool hasActiveNonStatic;
		bool isGlobalGround;
	};

	std::vector<Entry> entries;
	entries.reserve(entities.size());

	for (Entity entity : entities)
	{
		CollisionComponent& col = registry.GetComponent<CollisionComponent>(entity);
		bool hasAnyActive = false;
		bool hasNonStaticActive = false;
		bool hasStageModel = false;

		for (const auto& c : col.colliders)
		{
			if (c == nullptr || !c->IsActive())
			{
				continue;
			}

			hasAnyActive = true;

			if ((c->GetCollisionTag() == ColliderBase::TAG::STAGE ||
				c->GetCollisionTag() == ColliderBase::TAG::BUILDING) &&
				c->GetShapeType() == ColliderBase::SHAPE::MODEL)
			{
				hasStageModel = true;
			}
			else
			{
				hasNonStaticActive = true;
			}
		}

		if (hasAnyActive)
		{
			const VECTOR pos = registry.HasComponent<TransformComponent>(entity)
				? registry.GetComponent<TransformComponent>(entity).position
				: VGet(0.0f, 0.0f, 0.0f);
			const bool isGlobalGround = hasStageModel && !hasNonStaticActive;
			entries.push_back({ entity, &col, pos, hasNonStaticActive, isGlobalGround });
		}
	}

	constexpr float PAIR_CHECK_RANGE_SQ = 450.0f * 450.0f;

	for (size_t i = 0; i < entries.size(); ++i)
	{
		for (size_t j = i + 1; j < entries.size(); ++j)
		{
			if (!entries[i].hasActiveNonStatic && !entries[j].hasActiveNonStatic)
			{
				continue;
			}

			if (!entries[i].isGlobalGround && !entries[j].isGlobalGround)
			{
				const VECTOR diff = VSub(entries[i].pos, entries[j].pos);
				const float distSq = (diff.x * diff.x) + (diff.y * diff.y) + (diff.z * diff.z);
				if (distSq > PAIR_CHECK_RANGE_SQ)
				{
					continue;
				}
			}

			for (auto& colliderA : entries[i].collision->colliders)
			{
				if (colliderA == nullptr || !colliderA->IsActive()) { continue; }

				for (auto& colliderB : entries[j].collision->colliders)
				{
					if (colliderB == nullptr || !colliderB->IsActive()) { continue; }

					if (!colliderA->IsTargetTag(colliderB->GetCollisionTag()) &&
						!colliderB->IsTargetTag(colliderA->GetCollisionTag()))
					{
						continue;
					}

					ProcessCollisionPair(
						registry, entries[i].entity, entries[j].entity, colliderA, colliderB);
				}
			}
		}
	}
}

void CollisionSystem::ProcessCollisionPair(EcsRegistry& registry, Entity entityA, Entity entityB,
	std::shared_ptr<ColliderBase>& colliderA, std::shared_ptr<ColliderBase>& colliderB)
{
	CollisionInfo info;
	bool isHit = false;

	const auto SHAPE_A = colliderA->GetShapeType();
	const auto SHAPE_B = colliderB->GetShapeType();

	if (SHAPE_A == ColliderBase::SHAPE::CAPSULE &&
		SHAPE_B == ColliderBase::SHAPE::MODEL)
	{
		isHit = CollisionCapsule::CheckCapsuleVsModel(
			colliderA.get(), colliderB.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::MODEL &&
		SHAPE_B == ColliderBase::SHAPE::CAPSULE)
	{
		isHit = CollisionCapsule::CheckCapsuleVsModel(
			colliderB.get(), colliderA.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::CAPSULE &&
		SHAPE_B == ColliderBase::SHAPE::CAPSULE)
	{
		isHit = CollisionCapsule::CheckCapsuleVsCapsule(
			colliderA.get(), colliderB.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::CAPSULE &&
		SHAPE_B == ColliderBase::SHAPE::CAPSULE)
	{
		isHit = CollisionCapsule::CheckCapsuleVsCapsule(
			colliderB.get(), colliderA.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::SPHERE &&
		SHAPE_B == ColliderBase::SHAPE::SPHERE)
	{
		isHit = CollisionSphere::CheckSphereVsSphere(
			colliderA.get(), colliderB.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::CAPSULE &&
		SHAPE_B == ColliderBase::SHAPE::SPHERE)
	{
		isHit = CollisionCapsule::CheckCapsuleVsSphere(
			colliderA.get(), colliderB.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::SPHERE &&
		SHAPE_B == ColliderBase::SHAPE::CAPSULE)
	{
		isHit = CollisionCapsule::CheckCapsuleVsSphere(
			colliderB.get(), colliderA.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::LINE &&
		SHAPE_B == ColliderBase::SHAPE::MODEL)
	{
		isHit = CollisionLine::CheckLineVsModel(
			colliderA.get(), colliderB.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::MODEL &&
		SHAPE_B == ColliderBase::SHAPE::LINE)
	{
		isHit = CollisionLine::CheckLineVsModel(
			colliderB.get(), colliderA.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::BOX &&
		SHAPE_B == ColliderBase::SHAPE::BOX)
	{
		isHit = CollisionBox3D::CheckBoxVsBox(
			colliderA.get(), colliderB.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::BOX &&
		SHAPE_B == ColliderBase::SHAPE::SPHERE)
	{
		isHit = CollisionBox3D::CheckBoxVsSphere(
			colliderA.get(), colliderB.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::SPHERE &&
		SHAPE_B == ColliderBase::SHAPE::BOX)
	{
		isHit = CollisionBox3D::CheckBoxVsSphere(
			colliderB.get(), colliderA.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::BOX &&
		SHAPE_B == ColliderBase::SHAPE::CAPSULE)
	{
		isHit = CollisionBox3D::CheckBoxVsCapsule(
			colliderA.get(), colliderB.get(), info);
	}
	else if (SHAPE_A == ColliderBase::SHAPE::CAPSULE &&
		SHAPE_B == ColliderBase::SHAPE::BOX)
	{
		isHit = CollisionBox3D::CheckBoxVsCapsule(
			colliderB.get(), colliderA.get(), info);
	}

	if (isHit)
	{
		CollisionComponent& collisionA = registry.GetComponent<CollisionComponent>(entityA);
		CollisionComponent& collisionB = registry.GetComponent<CollisionComponent>(entityB);

		collisionA.hitEntities.push_back(entityB);
		collisionB.hitEntities.push_back(entityA);

		if (colliderA->IsTrigger() && colliderB->IsTrigger())
		{
			ResolvePenetration(registry, entityA, entityB, info);
		}
	}
}

void CollisionSystem::ResolvePenetration(EcsRegistry& registry, Entity entityA,
	Entity entityB, const CollisionInfo& info)
{
	TransformComponent& transformA = registry.GetComponent<TransformComponent>(entityA);
	TransformComponent& transformB = registry.GetComponent<TransformComponent>(entityB);

	const bool IS_STATIC_A = !registry.HasComponent<VelocityComponent>(entityA);
	const bool IS_STATIC_B = !registry.HasComponent<VelocityComponent>(entityB);

	if (IS_STATIC_A && IS_STATIC_B)
	{
		return;
	}

	VECTOR pushVector = VScale(info.hitNormal, info.penetration);

	if (!IS_STATIC_A && IS_STATIC_B)
	{
		if (info.hitNormal.y > GROUND_NORMAL_Y)
		{
			// 坂道で後ろ方向へ押し戻されてガタつかないよう垂直（Y軸）方向のみ押し上げる
			const float verticalPush = info.penetration / info.hitNormal.y;
			transformA.position.y += verticalPush;
			transformA.localPosition = transformA.position;
			registry.GetComponent<VelocityComponent>(entityA).velocity.y = 0.0f;
		}
		else
		{
			pushVector.y = 0.0f;
			transformA.position = VAdd(transformA.position, pushVector);
			transformA.localPosition = transformA.position;
		}
	}
	else if (IS_STATIC_A && !IS_STATIC_B)
	{
		if (info.hitNormal.y > GROUND_NORMAL_Y)
		{
			const float verticalPush = info.penetration / info.hitNormal.y;
			transformB.position.y += verticalPush;
			transformB.localPosition = transformB.position;
			registry.GetComponent<VelocityComponent>(entityB).velocity.y = 0.0f;
		}
		else
		{
			pushVector.y = 0.0f;
			transformB.position = VAdd(transformB.position, pushVector);
			transformB.localPosition = transformB.position;
		}
	}
	else
	{
		VECTOR halfPush = VScale(pushVector, PUSH_BACK_DYNAMIC_RATIO);
		transformA.position = VAdd(transformA.position, halfPush);
		transformA.localPosition = transformA.position;

		transformB.position = VSub(transformB.position, halfPush);
		transformB.localPosition = transformB.position;
	}
}