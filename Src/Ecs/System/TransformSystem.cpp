#include "../../Pch.h"
#include "TransformSystem.h"
#include "../Component/TransformComponent.h"
#include "../Component/HierarchyComponent.h"
#include "../Component/ModelComponent.h"
#include "../../Engine/Utility/UtilityMath.h"

namespace
{
	constexpr float MIN_AXIS_SCALE = 0.001f;           // ボーン行列軸の有効最小スケール
	constexpr float BONE_ROTATION_SMOOTH_RATE = 0.6f;  // 手ボーン回転のSlerp補間率
}

void TransformSystem::Update(EcsRegistry& registry)
{
	auto entities = registry.GetEntitiesWith<TransformComponent>();

	for (Entity entity : entities)
	{
		UpdateTransform(registry, entity);
	}

	auto hierarchyEntities = registry.GetEntitiesWith<TransformComponent, HierarchyComponent>();

	for (Entity entity : hierarchyEntities)
	{
		HierarchyComponent& hierarchy = registry.GetComponent<HierarchyComponent>(entity);

		if (hierarchy.parent != NULL_ENTITY &&
			registry.HasComponent<TransformComponent>(hierarchy.parent))
		{
			TransformComponent& transform = registry.GetComponent<TransformComponent>(entity);

			if (!hierarchy.attachBoneName.empty() &&
				registry.HasComponent<ModelComponent>(hierarchy.parent))
			{
				ModelComponent& parentModel = registry.GetComponent<ModelComponent>(hierarchy.parent);

				if (hierarchy.attachFrameIndex == -1)
				{
					hierarchy.attachFrameIndex = MV1SearchFrame(
						parentModel.modelHandle, hierarchy.attachBoneName.c_str());
				}

				if (hierarchy.attachFrameIndex != -1)
				{
					const TransformComponent& parentTransform =
						registry.GetComponent<TransformComponent>(hierarchy.parent);
					MV1SetMatrix(parentModel.modelHandle, parentTransform.combinedMatrix);

					MATRIX boneMatrix = MV1GetFrameLocalWorldMatrix(
						parentModel.modelHandle, hierarchy.attachFrameIndex);

					if (!hierarchy.elbowBoneName.empty())
					{
						boneMatrix = BuildSmoothedHandMatrix(hierarchy, boneMatrix);
					}

					transform.combinedMatrix = MMult(transform.combinedMatrix, boneMatrix);
					transform.position = VTransform(VGet(0.0f, 0.0f, 0.0f), transform.combinedMatrix);
				}
			}
			else
			{
				const TransformComponent& parentTransform =
					registry.GetComponent<TransformComponent>(hierarchy.parent);

				transform.combinedMatrix = MMult(transform.combinedMatrix,
					parentTransform.combinedMatrix);

				transform.position = VTransform(VGet(0.0f, 0.0f, 0.0f), transform.combinedMatrix);
			}
		}
	}
}

void TransformSystem::UpdateTransform(EcsRegistry& registry, Entity entity)
{
	if (!registry.HasComponent<TransformComponent>(entity))
	{
		return;
	}

	TransformComponent& transform = registry.GetComponent<TransformComponent>(entity);
	transform.previousPosition = transform.position;
	transform.scaleMatrix = MGetScale(transform.scale);
	transform.rotationEuler = transform.rotation_.ConvertToEuler();
	transform.rotationMatrix = transform.rotation_.ConvertToMatrix();

	bool hasParent = false;
	if (registry.HasComponent<HierarchyComponent>(entity))
	{
		if (registry.GetComponent<HierarchyComponent>(entity).parent != NULL_ENTITY)
		{
			hasParent = true;
		}
	}

	if (hasParent)
	{
		transform.positionMatrix = MGetTranslate(transform.localPosition);
	}
	else
	{
		transform.positionMatrix = MGetTranslate(transform.position);
		transform.localPosition = transform.position;
	}

	MATRIX tempMatrix = MGetIdent();
	tempMatrix = MMult(tempMatrix, transform.scaleMatrix);
	Quaternion combinedQuaternion = transform.rotation_.Multiply(transform.localRotation);
	tempMatrix = MMult(tempMatrix, combinedQuaternion.ConvertToMatrix());

	transform.combinedMatrix = MMult(tempMatrix, transform.positionMatrix);
}

void TransformSystem::TranslatePosition(
	EcsRegistry& registry, Entity entity, const VECTOR& moveVector)
{
	if (!registry.HasComponent<TransformComponent>(entity))
	{
		return;
	}

	TransformComponent& transform = registry.GetComponent<TransformComponent>(entity);
	transform.position = VAdd(transform.position, moveVector);

	UpdateTransform(registry, entity);
}

void TransformSystem::RotateQuaternion(
	EcsRegistry& registry, Entity entity, const Quaternion& rotation)
{
	if (!registry.HasComponent<TransformComponent>(entity))
	{
		return;
	}

	TransformComponent& transform = registry.GetComponent<TransformComponent>(entity);
	transform.rotation_ = Quaternion::Multiply(transform.rotation_, rotation);

	UpdateTransform(registry, entity);
}

void TransformSystem::SetUniformScale(EcsRegistry& registry, Entity entity, float targetScale)
{
	if (!registry.HasComponent<TransformComponent>(entity))
	{
		return;
	}

	TransformComponent& transform = registry.GetComponent<TransformComponent>(entity);
	transform.scale = VGet(targetScale, targetScale, targetScale);

	UpdateTransform(registry, entity);
}

VECTOR TransformSystem::GetForwardDirection(EcsRegistry& registry, Entity entity) const
{
	return GetTargetDirection(registry, entity, UtilityMath::DIR_FORWARD);
}

VECTOR TransformSystem::GetTargetDirection(
	EcsRegistry& registry, Entity entity, const VECTOR& baseDirection) const
{
	if (!registry.HasComponent<TransformComponent>(entity))
	{
		return UtilityMath::VECTOR_ZERO;
	}

	TransformComponent& transform = registry.GetComponent<TransformComponent>(entity);
	return transform.rotation_.RotatePosition(baseDirection);
}

MATRIX TransformSystem::BuildSmoothedHandMatrix(
	HierarchyComponent& hierarchy,
	const MATRIX& handMatrix) const
{
	const VECTOR axisX = VGet(handMatrix.m[0][0], handMatrix.m[0][1], handMatrix.m[0][2]);
	const VECTOR axisY = VGet(handMatrix.m[1][0], handMatrix.m[1][1], handMatrix.m[1][2]);
	const VECTOR axisZ = VGet(handMatrix.m[2][0], handMatrix.m[2][1], handMatrix.m[2][2]);

	const float scaleX = VSize(axisX);
	const float scaleY = VSize(axisY);
	const float scaleZ = VSize(axisZ);

	if (scaleX <= MIN_AXIS_SCALE || scaleY <= MIN_AXIS_SCALE || scaleZ <= MIN_AXIS_SCALE)
	{
		return handMatrix;
	}

	const VECTOR normY = UtilityMath::VNormalize(axisY);
	const VECTOR normZ = UtilityMath::VNormalize(axisZ);
	const Quaternion targetRot = Quaternion::CreateLookRotation(normZ, normY);

	if (!hierarchy.hasSmoothedBoneRotation)
	{
		hierarchy.smoothedBoneRotation = targetRot;
		hierarchy.hasSmoothedBoneRotation = true;
	}
	else
	{
		hierarchy.smoothedBoneRotation = Quaternion::CalculateSlerp(
			hierarchy.smoothedBoneRotation, targetRot, BONE_ROTATION_SMOOTH_RATE);
	}

	const VECTOR handPos = VTransform(UtilityMath::VECTOR_ZERO, handMatrix);
	MATRIX result = MMult(MGetScale(VGet(scaleX, scaleY, scaleZ)), hierarchy.smoothedBoneRotation.ConvertToMatrix());
	return MMult(result, MGetTranslate(handPos));
}