#include "../../Pch.h"
#include "WeaponSystem.h"
#include "../Component/WeaponInventoryComponent.h"
#include "../Component/PlayerStateComponent.h"
#include "../Component/WeaponMasterComponent.h"
#include "../Component/WeaponComponent.h"
#include "../Component/TransformComponent.h"
#include "../Component/ModelComponent.h"
#include "../Component/ShaderComponent.h"
#include "../Component/HierarchyComponent.h"
#include "../Component/CollisionComponent.h"
#include "../Component/EnemyComponent.h"
#include "../Component/DebugGuiComponent.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/Graphics/Shader/ShaderParameters.h"
#include "../../Engine/Physics/Collider/ColliderCapsule.h"
#include "../../Common/Quaternion.h"
#include "../../Application.h"

void WeaponSystem::Update(EcsRegistry& registry)
{
	auto masterEntities = registry.GetEntitiesWith<WeaponMasterComponent>();
	if (masterEntities.empty())
	{
		return;
	}

	const auto& masterData = registry.GetComponent<WeaponMasterComponent>(masterEntities.front()).data;

	auto entities = registry.GetEntitiesWith<WeaponInventoryComponent>();
	for (Entity entity : entities)
	{
		auto& inventory = registry.GetComponent<WeaponInventoryComponent>(entity);
		const bool isLobbyMode =
			registry.HasComponent<PlayerStateComponent>(entity) &&
			registry.GetComponent<PlayerStateComponent>(entity).isLobbyMode;

		for (int i = 0; i < WeaponInventoryComponent::SLOT_COUNT_PER_HAND; ++i)
		{
			auto& rSlot = inventory.rightSlots[i];
			const int targetRightId = (!isLobbyMode && i == inventory.activeRightIndex) ? rSlot.weaponId : -1;
			SyncHandSlot(registry, entity, masterData, targetRightId, rSlot.weaponEntity, true);

			auto& lSlot = inventory.leftSlots[i];
			const int targetLeftId = (!isLobbyMode && i == inventory.activeLeftIndex) ? lSlot.weaponId : -1;
			SyncHandSlot(registry, entity, masterData, targetLeftId, lSlot.weaponEntity, false);
		}
	}
}

void WeaponSystem::SyncHandSlot(
	EcsRegistry& registry,
	Entity ownerEntity,
	const WeaponDataLoader::LoadedWeaponData& masterData,
	int weaponId,
	Entity& inOutWeaponEntity,
	bool isRightHand)
{
	const bool hasEntity = (inOutWeaponEntity != NULL_ENTITY);
	bool needDestroy = false;
	if (hasEntity)
	{
		if (weaponId < 0)
		{
			needDestroy = true;
		}
		else if (registry.HasComponent<WeaponComponent>(inOutWeaponEntity) &&
			registry.GetComponent<WeaponComponent>(inOutWeaponEntity).weaponId != weaponId)
		{
			needDestroy = true;
		}
	}

	if (needDestroy)
	{
		if (registry.HasComponent<HierarchyComponent>(ownerEntity))
		{
			auto& ownerHier = registry.GetComponent<HierarchyComponent>(ownerEntity);
			ownerHier.children.erase(
				std::remove(ownerHier.children.begin(), ownerHier.children.end(), inOutWeaponEntity),
				ownerHier.children.end());
		}
		registry.DestroyEntity(inOutWeaponEntity);
		inOutWeaponEntity = NULL_ENTITY;
	}

	if (weaponId < 0)
	{
		return;
	}

	if (inOutWeaponEntity == NULL_ENTITY)
	{
		auto it = masterData.idToIndexMap.find(weaponId);
		if (it != masterData.idToIndexMap.end())
		{
			inOutWeaponEntity = CreateAndAttachWeapon(
				registry, ownerEntity, masterData.weapons[it->second], isRightHand);
		}
	}
}

Entity WeaponSystem::CreateAndAttachWeapon(
	EcsRegistry& registry,
	Entity ownerEntity,
	const WeaponDataLoader::WeaponBinaryData& data,
	bool isRightHand)
{
	Entity weaponEntity = registry.CreateEntity();

	TransformComponent transform{};
	transform.position = data.localPosition;
	transform.localPosition = data.localPosition;
	transform.rotationEuler = data.localRotation;
	transform.rotation_ = Quaternion::CreateEuler(
		transform.rotationEuler.x,
		transform.rotationEuler.y,
		transform.rotationEuler.z);
	transform.scale = data.localScale;
	registry.AddComponent<TransformComponent>(weaponEntity, transform);

	ModelComponent modelComp{};
	int baseHandle = ResourceManager::GetInstance().Load(data.modelResourceKey).GetHandleId();
	modelComp.modelHandle = (baseHandle != -1) ? MV1DuplicateModel(baseHandle) : -1;
	BuildModelFrameInfos(modelComp);
	registry.AddComponent<ModelComponent>(weaponEntity, modelComp);

	ShaderComponent shaderComp{};
	shaderComp.vertexShaderHandle = ResourceManager::GetInstance().GetHandleId(L"VS_LAMBERT");
	shaderComp.pixelShaderHandle = ResourceManager::GetInstance().GetHandleId(L"PS_LAMBERT");
	shaderComp.enableCulling = false;

	CB_PixelLambert lambertParam{};
	lambertParam.diffuseColor = GetColorF(1.0f, 1.0f, 1.0f, 1.0f);
	lambertParam.ambientColor = GetColorF(0.7f, 0.7f, 0.7f, 1.0f);
	lambertParam.lightDirection = VNorm(VGet(1.0f, -1.0f, 1.0f));
	SetShaderPixelParameter(shaderComp, lambertParam);
	registry.AddComponent<ShaderComponent>(weaponEntity, shaderComp);

	HierarchyComponent hierarchy{};
	hierarchy.parent = ownerEntity;
	if (registry.HasComponent<WeaponInventoryComponent>(ownerEntity))
	{
		const auto& inventory = registry.GetComponent<WeaponInventoryComponent>(ownerEntity);
		hierarchy.attachBoneName = isRightHand
			? inventory.rightAttachBoneName
			: inventory.leftAttachBoneName;
		hierarchy.elbowBoneName = isRightHand
			? inventory.rightElbowBoneName
			: inventory.leftElbowBoneName;
	}
	else
	{
		hierarchy.attachBoneName = isRightHand
			? L"mixamorig:RightHandIndex2"
			: L"mixamorig:LeftHandIndex2";
	}
	registry.AddComponent<HierarchyComponent>(weaponEntity, hierarchy);

	if (!registry.HasComponent<HierarchyComponent>(ownerEntity))
	{
		registry.AddComponent<HierarchyComponent>(ownerEntity, HierarchyComponent{});
	}
	registry.GetComponent<HierarchyComponent>(ownerEntity).children.push_back(weaponEntity);

	const bool isEnemyOwner = registry.HasComponent<EnemyComponent>(ownerEntity);
	const ColliderBase::TAG selfTag = isEnemyOwner
		? ColliderBase::TAG::ENEMY_WEAPON
		: ColliderBase::TAG::PLAYER_WEAPON;
	const ColliderBase::TAG targetTag = isEnemyOwner
		? ColliderBase::TAG::PLAYER
		: ColliderBase::TAG::ENEMY;

	auto weaponCapsule = std::make_shared<ColliderCapsule>(
		selfTag,
		nullptr,
		data.colliderStart,
		data.colliderEnd,
		data.colliderRadius);
	weaponCapsule->AddTargetTag(targetTag);
	weaponCapsule->SetActive(false);
	weaponCapsule->SetTrigger(false);

	CollisionComponent collisionComp{};
	collisionComp.colliders.push_back(weaponCapsule);
	registry.AddComponent<CollisionComponent>(weaponEntity, collisionComp);

	WeaponComponent weaponComp{};
	weaponComp.weaponId = data.id;
	weaponComp.weaponType = static_cast<WEAPON_TYPE>(data.weaponType);
	weaponComp.attackMultiplier = data.attackMultiplier;
	weaponComp.staminaCost = data.staminaCost;
	weaponComp.ownerEntity = ownerEntity;
	weaponComp.isRightHand = isRightHand;
	registry.AddComponent<WeaponComponent>(weaponEntity, weaponComp);

#ifdef _DEBUG
	DebugGuiComponent weaponGui{};
	weaponGui.windowTitle = isRightHand ? "Weapon_Right" : "Weapon_Left";
	weaponGui.saveType = DEBUG_SAVE_TYPE::WEAPON;
	weaponGui.csvFilePath = std::wstring(Application::PATH_CSV) + L"WeaponData.csv";
	weaponGui.binaryFilePath = std::wstring(Application::PATH_BINARY) + L"WeaponData.bin";
	registry.AddComponent<DebugGuiComponent>(weaponEntity, weaponGui);
#endif

	return weaponEntity;
}
