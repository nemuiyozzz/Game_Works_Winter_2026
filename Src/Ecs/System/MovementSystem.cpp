#include "MovementSystem.h"
#include "CollisionSystem.h"
#include "../Component/TransformComponent.h"
#include "../Component/VelocityComponent.h"
#include "../Component/PlayerInputComponent.h"
#include "../Component/CollisionComponent.h"
#include "../../Engine/Physics/Collider/ColliderModel.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "../Component/CameraCullingComponent.h"
#include <algorithm>

namespace
{
	constexpr float MAP_BOUND_HALF_SIZE = 3000.0f; // マップ端の最大XZ座標
}

void MovementSystem::Update(EcsRegistry& registry)
{
	auto players = registry.GetEntitiesWith<TransformComponent, PlayerInputComponent>();
	const bool hasPlayer = !players.empty();
	const VECTOR playerPos = hasPlayer
		? registry.GetComponent<TransformComponent>(players.front()).position
		: VGet(0.0f, 0.0f, 0.0f);

	auto entities = registry.GetEntitiesWith<TransformComponent, VelocityComponent>();

	for (Entity entity : entities)
	{
		if (!registry.HasComponent<PlayerInputComponent>(entity))
		{
			if (registry.HasComponent<CameraCullingComponent>(entity) &&
				!registry.GetComponent<CameraCullingComponent>(entity).isInCameraView)
			{
				continue;
			}

			if (hasPlayer)
			{
				const VECTOR& pos = registry.GetComponent<TransformComponent>(entity).position;
				const float diffX = pos.x - playerPos.x;
				const float diffY = pos.y - playerPos.y;
				const float diffZ = pos.z - playerPos.z;
				const float distSq = (diffX * diffX) + (diffY * diffY) + (diffZ * diffZ);
				if (distSq > CollisionSystem::CULLING_DISTANCE_SQ)
				{
					continue;
				}
			}
		}

		UpdatePosition(registry, entity);
	}
}
void MovementSystem::UpdatePosition(EcsRegistry& registry, Entity entity)
{
	if (!registry.HasComponent<TransformComponent>(entity) ||
		!registry.HasComponent<VelocityComponent>(entity))
	{
		return;
	}

	TransformComponent& transform = registry.GetComponent<TransformComponent>(entity);
	VelocityComponent& velocityData = registry.GetComponent<VelocityComponent>(entity);

	float deltaTime = TimeManager::GetInstance().GetDeltaTime();

	// 重力（ワールドスケールに合わせたアクションゲーム用の重力＋落下加速）
	constexpr float GRAVITY_FORCE = -110.0f;
	constexpr float FALL_GRAVITY_MULTIPLIER = 1.45f;
	constexpr float MAX_FALL_SPEED = -300.0f;

	const float appliedGravity = (velocityData.velocity.y < 0.0f)
		? (GRAVITY_FORCE * FALL_GRAVITY_MULTIPLIER)
		: GRAVITY_FORCE;
	velocityData.acceleration.y = appliedGravity;

	VECTOR deltaAcceleration = VScale(velocityData.acceleration, deltaTime);
	constexpr float MIN_LIMIT_SPEED = 0.0f;

	velocityData.velocity = VAdd(velocityData.velocity, deltaAcceleration);
	if (velocityData.velocity.y < MAX_FALL_SPEED)
	{
		velocityData.velocity.y = MAX_FALL_SPEED;
	}

	if (velocityData.maxSpeed >= MIN_LIMIT_SPEED)
	{
		float currentSpeed = VSize(velocityData.velocity);
		
		if (currentSpeed > velocityData.maxSpeed)
		{
			VECTOR normalizedVelocity = UtilityMath::VNormalize(velocityData.velocity);
			
			velocityData.velocity = VScale(normalizedVelocity, velocityData.maxSpeed);
		}
	}

	VECTOR moveDistance = VScale(velocityData.velocity, deltaTime);

	transform.position = VAdd(transform.position, moveDistance);

	if (registry.HasComponent<PlayerInputComponent>(entity))
	{
		ClampPlayerToMapBounds(transform.position);
	}
}

void MovementSystem::AddForce(EcsRegistry& registry, Entity entity, const VECTOR& force)
{
	if (!registry.HasComponent<VelocityComponent>(entity))
	{
		return;
	}

	VelocityComponent& velocityData = registry.GetComponent<VelocityComponent>(entity);

	velocityData.acceleration = VAdd(velocityData.acceleration, force);
}

void MovementSystem::SetVelocity(EcsRegistry& registry, Entity entity, const VECTOR& velocity)
{
	if (!registry.HasComponent<VelocityComponent>(entity))
	{
		return;
	}

	VelocityComponent& velocityData = registry.GetComponent<VelocityComponent>(entity);

	velocityData.velocity = velocity;
}

void MovementSystem::ClampPlayerToMapBounds(VECTOR& position) const
{
	position.x = std::clamp(position.x, -MAP_BOUND_HALF_SIZE, MAP_BOUND_HALF_SIZE);
	position.z = std::clamp(position.z, -MAP_BOUND_HALF_SIZE, MAP_BOUND_HALF_SIZE);
}
