#include "../../Pch.h"
#include "StageBase.h"
#include "../../Ecs/Component/TransformComponent.h"
#include "../../Ecs/Component/ModelComponent.h"
#include "../../Ecs/Component/DebugGuiComponent.h"
#include "../../Ecs/Component/HierarchyComponent.h"
#include "../../Ecs/Component/CollisionComponent.h"
#include "../../Engine/Physics/Collider/ColliderSphere.h"
#include "../../Engine/Physics/Collider/ColliderCapsule.h"
#include "../../Engine/Physics/Collider/ColliderBox.h"
#include "../../Engine/Physics/Collider/ColliderLine.h"
#include "../../Engine/Physics/Collider/ColliderModel.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Common/Quaternion.h"
#include "../../Ecs/Component/ShaderComponent.h"
#include "../../Ecs/Component/EnemySpawnerComponent.h"
#include "../../Ecs/Component/EffectComponent.h"
#include "../../Engine/Graphics/Shader/ShaderParameters.h"
#include "../../Ecs/System/TransformSystem.h"

StageBase::StageBase(EcsRegistry& registry)
	: ecsRegistry_(registry)
	, csvFilePath_(L"")
	, binaryFilePath_(L"")
{
}

StageBase::~StageBase(void)
{
}

void StageBase::Initialize(void)
{
	std::vector<Entity> indexToEntityMap(stageData_.objects.size(), NULL_ENTITY);

	for (size_t index = 0; index < stageData_.objects.size(); ++index)
	{
		const StageDataLoader::StageObjectBinaryData& objectData =
			stageData_.objects[index]; // 1オブジェクト分のデータ
		Entity objectEntity = CreateStageEntity();

		indexToEntityMap[index] = objectEntity;

		TransformComponent transform{};
		transform.position = objectData.position;
		transform.localPosition = objectData.position;
		transform.rotationEuler = objectData.rotation;
		transform.rotation_ = Quaternion::CreateEuler(
			objectData.rotation.x, objectData.rotation.y, objectData.rotation.z);
		transform.scale = objectData.scale;
		ecsRegistry_.AddComponent<TransformComponent>(objectEntity, transform);

		// 3Dモデルの複製と付与
		std::wstring resourceKey(objectData.resourceKey);
		if (!resourceKey.empty() && resourceKey != L"NONE" && resourceKey != L"0")
		{
			Resource loadedResource = ResourceManager::GetInstance().Load(resourceKey);
			int modelHandle = -1;
			if (loadedResource.GetHandleId() != -1)
			{
				modelHandle = MV1DuplicateModel(loadedResource.GetHandleId());
			}
			if (modelHandle == -1)
			{
				modelHandle = loadedResource.GetHandleId();
			}
			if (modelHandle != -1)
			{
				ModelComponent modelComponent{};
				modelComponent.modelHandle = modelHandle;
				BuildModelFrameInfos(modelComponent);
				ecsRegistry_.AddComponent<ModelComponent>(objectEntity, modelComponent);

				ShaderComponent shaderComponent{};
				shaderComponent.vertexShaderHandle = ResourceManager::GetInstance().GetHandleId(L"VS_LAMBERT");
				shaderComponent.pixelShaderHandle = ResourceManager::GetInstance().GetHandleId(L"PS_LAMBERT");
				if (resourceKey == L"MODEL_ROUNDTABLE_HALL")
				{
					shaderComponent.enableCulling = false;
				}

				CB_PixelLambert lambertParam{};
				lambertParam.diffuseColor = GetColorF(1.0f, 1.0f, 1.0f, 1.0f);
				lambertParam.ambientColor = GetColorF(0.7f, 0.7f, 0.7f, 1.0f);
				lambertParam.lightDirection = VNorm(VGet(1.0f, -1.0f, 1.0f));
				SetShaderPixelParameter(shaderComponent, lambertParam);

				ecsRegistry_.AddComponent<ShaderComponent>(objectEntity, shaderComponent);

				CollisionComponent collisionComponent{};
				auto stageTag = static_cast<ColliderBase::TAG>(objectData.selfTag);

				// 地面・城・円卓広間以外のステージ建物は登攀不可タグ(BUILDING)に自動分類する
				if (stageTag == ColliderBase::TAG::STAGE &&
					resourceKey != L"MODEL_MAIN_GROUND" &&
					resourceKey != L"MODEL_VILLAGE_GROUND" &&
					resourceKey != L"MODEL_CASTLE" &&
					resourceKey != L"MODEL_ROUNDTABLE_HALL")
				{
					stageTag = ColliderBase::TAG::BUILDING;
				}
				std::shared_ptr<ColliderBase> createdCollider = nullptr;

				switch (static_cast<ColliderBase::SHAPE>(objectData.colliderShape))
				{
				case ColliderBase::SHAPE::NONE:
					break;

				case ColliderBase::SHAPE::LINE:
					createdCollider = std::make_shared<ColliderLine>(
						stageTag, nullptr, objectData.colParam1, objectData.colParam2);
					break;

				case ColliderBase::SHAPE::SPHERE:
					createdCollider = std::make_shared<ColliderSphere>(
						stageTag, nullptr, objectData.colParam1, objectData.colRadius);
					break;

				case ColliderBase::SHAPE::CAPSULE:
					createdCollider = std::make_shared<ColliderCapsule>(
						stageTag, nullptr, objectData.colParam1,
						objectData.colParam2, objectData.colRadius);
					break;

				case ColliderBase::SHAPE::MODEL:
				{
					MV1SetPosition(modelHandle, objectData.position);
					MV1SetRotationXYZ(modelHandle, objectData.rotation);
					MV1SetScale(modelHandle, objectData.scale);

					auto modelCollider = std::make_shared<ColliderModel>(stageTag, nullptr);
					modelCollider->SetModelHandle(modelHandle);
					createdCollider = modelCollider;
				}
				break;

				case ColliderBase::SHAPE::BOX:
					createdCollider = std::make_shared<ColliderBox>(
						stageTag, nullptr, objectData.colParam1, objectData.colParam2);
					break;

				default:
					break;
				}

				if (createdCollider != nullptr)
				{
					createdCollider->SetTrigger(objectData.isTrigger != 0);
					
					if (objectData.targetTagMask != 0)
					{
						for (int tagIndex = 0; tagIndex < ColliderBase::TAG_COUNT; ++tagIndex)
						{
							if (objectData.targetTagMask & (1u << tagIndex))
							{
								createdCollider->AddTargetTag(static_cast<ColliderBase::TAG>(tagIndex));
							}
						}
					}
					else
					{
						createdCollider->AddTargetTag(ColliderBase::TAG::PLAYER);
						createdCollider->AddTargetTag(ColliderBase::TAG::ENEMY);
					}

					collisionComponent.colliders.push_back(createdCollider);

					// 祝福の場合は本体より一回り大きい敵検知用(BLESSING_SEAL)コライダーも付与
					if (stageTag == ColliderBase::TAG::BLESSING)
					{
						const float sealRadius = (objectData.colRadius * 4.0f > 45.0f)
							? (objectData.colRadius * 4.0f)
							: 45.0f;
						auto sealCollider = std::make_shared<ColliderSphere>(
							ColliderBase::TAG::BLESSING_SEAL,
							nullptr,
							objectData.colParam1,
							sealRadius);
						sealCollider->SetTrigger(false);
						sealCollider->AddTargetTag(ColliderBase::TAG::ENEMY);
						collisionComponent.colliders.push_back(sealCollider);

						EffectComponent graceEffect{};
						graceEffect.resourceKey = L"EFFECT_SITE_OF_GRACE";
						graceEffect.scale = VGet(5.0f, 5.0f, 5.0f);
						graceEffect.speed = 1.0f;
						graceEffect.isPlayRequested = true;
						graceEffect.isLoop = true;
						graceEffect.isFollow = true;
						ecsRegistry_.AddComponent<EffectComponent>(objectEntity, graceEffect);
					}
				}

				ecsRegistry_.AddComponent<CollisionComponent>(objectEntity, collisionComponent);
			}
		}

#ifdef _DEBUG
		std::string narrowKeyName = "";
		for (wchar_t wideChar : resourceKey)
		{
			narrowKeyName.push_back(static_cast<char>(wideChar));
		}
		DebugGuiComponent stageGui{};
		stageGui.windowTitle = "StageObj[" + std::to_string(index) + "] " + narrowKeyName;
		stageGui.saveType = DEBUG_SAVE_TYPE::STAGE;
		stageGui.csvFilePath = csvFilePath_;
		stageGui.binaryFilePath = binaryFilePath_;
		stageGui.stageResourceKey = resourceKey;
		ecsRegistry_.AddComponent<DebugGuiComponent>(objectEntity, stageGui);
#endif // _DEBUG
	}

	for (size_t index = 0; index < stageData_.objects.size(); ++index)
	{
		const StageDataLoader::StageObjectBinaryData& objectData =
			stageData_.objects[index]; // 1オブジェクト分のデータ
		Entity childEntity = indexToEntityMap[index];

		if (objectData.parentIndex >= 0 &&
			objectData.parentIndex < static_cast<int>(indexToEntityMap.size()))
		{
			Entity parentEntity = indexToEntityMap[objectData.parentIndex];

			if (!ecsRegistry_.HasComponent<HierarchyComponent>(childEntity))
			{
				ecsRegistry_.AddComponent<HierarchyComponent>(childEntity, HierarchyComponent{});
			}
			ecsRegistry_.GetComponent<HierarchyComponent>(childEntity).parent = parentEntity;

			if (!ecsRegistry_.HasComponent<HierarchyComponent>(parentEntity))
			{
				ecsRegistry_.AddComponent<HierarchyComponent>(parentEntity, HierarchyComponent{});
			}
			ecsRegistry_.GetComponent<HierarchyComponent>(parentEntity).children.push_back(childEntity);
		}
	}

	// 親子階層を含めたワールド行列を計算し、モデルコライダーに反映する
	TransformSystem transformSystem;
	transformSystem.Update(ecsRegistry_);

	for (Entity entity : stageEntities_)
	{
		if (ecsRegistry_.HasComponent<CollisionComponent>(entity) &&
			ecsRegistry_.HasComponent<ModelComponent>(entity) &&
			ecsRegistry_.HasComponent<TransformComponent>(entity))
		{
			auto& colComp = ecsRegistry_.GetComponent<CollisionComponent>(entity);
			for (const auto& col : colComp.colliders)
			{
				if (col != nullptr &&
					col->GetShapeType() == ColliderBase::SHAPE::MODEL)
				{
					auto modelCollider = std::dynamic_pointer_cast<ColliderModel>(col);
					if (modelCollider != nullptr)
					{
						const auto& modelComp = ecsRegistry_.GetComponent<ModelComponent>(entity);
						const auto& transformComp = ecsRegistry_.GetComponent<TransformComponent>(entity);
						MV1SetMatrix(modelComp.modelHandle, transformComp.combinedMatrix);
						modelCollider->SetModelHandle(modelComp.modelHandle);
					}
				}
			}
		}
	}
}

void StageBase::Release(void)
{
	for (Entity entity : stageEntities_)
	{
		if (ecsRegistry_.HasComponent<EnemySpawnerComponent>(entity))
		{
			const auto& spawner = ecsRegistry_.GetComponent<EnemySpawnerComponent>(entity);
			for (Entity spawned : spawner.spawnedEntities)
			{
				if (ecsRegistry_.HasComponent<EffectComponent>(spawned))
				{
					auto& effect = ecsRegistry_.GetComponent<EffectComponent>(spawned);
					if (effect.playHandle != -1)
					{
						StopEffekseer3DEffect(effect.playHandle);
						effect.playHandle = -1;
					}
					effect.isLoop = false;
					effect.isPlayRequested = false;
				}
				ecsRegistry_.DestroyEntity(spawned);
			}
		}

		if (ecsRegistry_.HasComponent<EffectComponent>(entity))
		{
			auto& effect = ecsRegistry_.GetComponent<EffectComponent>(entity);
			if (effect.playHandle != -1)
			{
				StopEffekseer3DEffect(effect.playHandle);
				effect.playHandle = -1;
			}
			effect.isLoop = false;
			effect.isPlayRequested = false;
		}

		ecsRegistry_.DestroyEntity(entity);
	}

	stageEntities_.clear();
}

Entity StageBase::CreateStageEntity(void)
{
	Entity entity = ecsRegistry_.CreateEntity();
	stageEntities_.push_back(entity);

	return entity;
}

void StageBase::LoadStageDataFile(const std::wstring& csvFilePath,
	const std::wstring& binaryFilePath)
{
	csvFilePath_ = csvFilePath;
	binaryFilePath_ = binaryFilePath;

#ifdef _DEBUG
	// デバッグ時はCSVが編集されていれば即座にバイナリへ変換・上書きする
	StageDataLoader::ConvertCsvToBinary(csvFilePath, binaryFilePath);
#endif

	// バイナリファイルから高速読み込みを行う
	StageDataLoader::LoadFromBinary(binaryFilePath, stageData_);

	// ステージで使用する全モデルリソースの非同期ロードをここでキックする
	for (const StageDataLoader::StageObjectBinaryData& objectData : stageData_.objects)
	{
		std::wstring resourceKey(objectData.resourceKey);
		if (!resourceKey.empty() && resourceKey != L"NONE" && resourceKey != L"0")
		{
			ResourceManager::GetInstance().Load(resourceKey);
		}
	}
}

void StageBase::UpdateZoneShader(const VECTOR& center, float radius, const COLOR_F& color)
{
	CB_PixelLambert lambertParam{};
	lambertParam.diffuseColor = GetColorF(1.0f, 1.0f, 1.0f, 1.0f);
	lambertParam.ambientColor = GetColorF(0.7f, 0.7f, 0.7f, 1.0f);
	lambertParam.lightDirection = VNorm(VGet(1.0f, -1.0f, 1.0f));
	lambertParam.padding = 0.0f;
	lambertParam.zoneCenter = center;
	lambertParam.zoneRadius = radius;
	lambertParam.zoneColor = color;

	for (Entity entity : stageEntities_)
	{
		if (ecsRegistry_.HasComponent<ShaderComponent>(entity))
		{
			auto& shaderComp = ecsRegistry_.GetComponent<ShaderComponent>(entity);
			SetShaderPixelParameter(shaderComp, lambertParam);
		}
	}
}