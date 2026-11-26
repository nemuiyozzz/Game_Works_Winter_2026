#include "../../Pch.h"
#include "CameraCullingSystem.h"
#include "../Component/TransformComponent.h"
#include "../Component/CameraCullingComponent.h"

void CameraCullingSystem::Update(EcsRegistry& registry)
{
	auto entities = registry.GetEntitiesWith<TransformComponent, CameraCullingComponent>();

	for (Entity entity : entities)
	{
		const auto& transform = registry.GetComponent<TransformComponent>(entity);
		auto& culling = registry.GetComponent<CameraCullingComponent>(entity);
		const float RADIUS = culling.boundsRadius;
		VECTOR minPos = VGet(transform.position.x - RADIUS, transform.position.y - RADIUS,
		transform.position.z - RADIUS);
		VECTOR maxPos = VGet(transform.position.x + RADIUS, transform.position.y + RADIUS,
			transform.position.z + RADIUS);

		culling.isInCameraView = (CheckCameraViewClip_Box(minPos, maxPos) == false);
	}
}
