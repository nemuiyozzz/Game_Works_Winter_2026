#include "../Pch.h"
#include "ActorFactory.h"
#include "EcsRegistry.h"
#include "../Application.h"
#include "../Engine/System/Resource/ResourceManager.h"
#include "../Engine/System/ExternalLoader/ActorDataLoader.h"
#include "../Engine/Physics/Collider/ColliderSphere.h"
#include "../Engine/Physics/Collider/ColliderCapsule.h"
#include "../Engine/Physics/Collider/ColliderBox.h"
#include "../Engine/Physics/Collider/ColliderLine.h"
#include "../Engine/Physics/Collider/ColliderModel.h"
#include "Component/TransformComponent.h"
#include "Component/WeaponInventoryComponent.h"
#include "Component/VelocityComponent.h"
#include "Component/PlayerInputComponent.h"
#include "Component/ModelComponent.h"
#include "Component/CameraComponent.h"
#include "Component/CollisionComponent.h"
#include "Component/DebugGuiComponent.h"
#include "Component/EnemyComponent.h"
#include "Component/AnimationComponent.h"
#include "Component/HierarchyComponent.h"
#include "System/AnimationSystem.h"
#include "System/PlayerControlSystem.h"
#include "Component/StatusComponent.h"
#include "Component/ShaderComponent.h"
#include "Component/SoundComponent.h"
#include "Component/ActorMasterComponent.h"
#include "Component/ImageComponent.h"
#include "../Engine/Graphics/Shader/ShaderParameters.h"

namespace
{
	// ファイル名関連
	constexpr const wchar_t* PLAYER_CSV_NAME = L"PlayerParam.csv"; // プレイヤーCSV名
	constexpr const wchar_t* PLAYER_BIN_NAME = L"PlayerParam.bin"; // プレイヤーバイナリ名
	constexpr const wchar_t* CAMERA_CSV_NAME = L"CameraParam.csv"; // カメラCSV名
	constexpr const wchar_t* CAMERA_BIN_NAME = L"CameraParam.bin"; // カメラバイナリ名
	constexpr const wchar_t* ENEMY_CSV_NAME = L"EnemyParam.csv";        // エネミーCSV名
	constexpr const wchar_t* ENEMY_BIN_NAME = L"EnemyParam.bin";        // エネミーバイナリ名
	constexpr const wchar_t* MINI_BOSS_CSV_NAME = L"MiniBossParam.csv"; // 中ボスCSV名
	constexpr const wchar_t* MINI_BOSS_BIN_NAME = L"MiniBossParam.bin"; // 中ボスバイナリ名

	// リソース・レシピキー名関連
	constexpr const wchar_t* KEY_MODEL_PLAYER = L"MODEL_PLAYER"; // プレイヤーモデル
	constexpr const wchar_t* RECIPE_PLAYER = L"Player";          // プレイヤーレシピ名
	constexpr const wchar_t* KEY_MODEL_ENEMY = L"MODEL_SAMPLE";      // エネミーモデル
	constexpr const wchar_t* KEY_MODEL_MINI_BOSS = L"MODEL_MINI_BOSS"; // 中ボスモデル
	constexpr const wchar_t* RECIPE_ENEMY = L"Enemy";                // エネミーレシピ名
	constexpr const wchar_t* RECIPE_MINI_BOSS = L"MiniBoss";         // 中ボスレシピ名
	constexpr const wchar_t* KEY_MODEL_SWORD = L"MODEL_SWORD";       // 剣モデル
	constexpr const wchar_t* RECIPE_SWORD = L"Sword";            // 剣レシピ名
	constexpr const wchar_t* RECIPE_SKYBOX = L"SkyBox";          // スカイボックスレシピ名

	/// @brief バイナンスロットデータから対応するコライダーインスタンスを生成する
	std::shared_ptr<ColliderBase> CreateColliderFromSlot(
		const ActorDataLoader::ColliderSlotBinaryData& slot,
		ColliderBase::TAG selfTag,
		int modelHandle)
	{
		std::shared_ptr<ColliderBase> collider = nullptr;
		ColliderBase::TAG actualSelfTag = (slot.selfTag >= 0)
			? static_cast<ColliderBase::TAG>(slot.selfTag)
			: selfTag;

		switch (static_cast<ColliderBase::SHAPE>(slot.shapeType))
		{
		case ColliderBase::SHAPE::LINE:
			collider = std::make_shared<ColliderLine>(
				actualSelfTag, nullptr, slot.vectorParameter1, slot.vectorParameter2);
			break;

		case ColliderBase::SHAPE::SPHERE:
			collider = std::make_shared<ColliderSphere>(
				actualSelfTag, nullptr, slot.vectorParameter1, slot.radius);
			break;

		case ColliderBase::SHAPE::CAPSULE:
			collider = std::make_shared<ColliderCapsule>(
				actualSelfTag, nullptr, slot.vectorParameter1,
				slot.vectorParameter2, slot.radius);
			break;

		case ColliderBase::SHAPE::MODEL:
		{
			auto modelCollider = std::make_shared<ColliderModel>(actualSelfTag, nullptr);
			if (modelHandle != -1)
			{
				modelCollider->SetModelHandle(modelHandle);
			}
			collider = modelCollider;
		}
		break;

		case ColliderBase::SHAPE::BOX:
			collider = std::make_shared<ColliderBox>(
				actualSelfTag, nullptr, slot.vectorParameter1, slot.vectorParameter2);
			break;

		default:
			break;
		}

		if (collider != nullptr)
		{
			collider->SetTrigger(slot.isTrigger != 0);

			// 標準のターゲットタグを設定
			if (selfTag == ColliderBase::TAG::PLAYER)
			{
				collider->AddTargetTag(ColliderBase::TAG::STAGE);
				collider->AddTargetTag(ColliderBase::TAG::WALL);
				collider->AddTargetTag(ColliderBase::TAG::ENEMY);
			}
			else if (selfTag == ColliderBase::TAG::ENEMY)
			{
				collider->AddTargetTag(ColliderBase::TAG::STAGE);
				collider->AddTargetTag(ColliderBase::TAG::WALL);
				collider->AddTargetTag(ColliderBase::TAG::PLAYER);
				collider->AddTargetTag(ColliderBase::TAG::ENEMY);
				collider->AddTargetTag(ColliderBase::TAG::PLAYER_WEAPON);
			}
		}

		return collider;
	}
}

std::unordered_map<std::wstring, ActorFactory::RecipeFunc> ActorFactory::recipes_;

void ActorFactory::RegisterDefaultRecipes(void)
{
	RegisterRecipe(RECIPE_PLAYER, BuildPlayer);
	RegisterRecipe(RECIPE_ENEMY, BuildEnemy);
	RegisterRecipe(RECIPE_MINI_BOSS, BuildMiniBoss);
	RegisterRecipe(RECIPE_SWORD, BuildSword);
	RegisterRecipe(RECIPE_SKYBOX, BuildSkyBox);
}

void ActorFactory::RegisterRecipe(const std::wstring& actorName, RecipeFunc recipe)
{
	recipes_[actorName] = recipe;
}

Entity ActorFactory::CreateActor(EcsRegistry& registry, const std::wstring& actorName)
{
	auto iterator = recipes_.find(actorName);
	if (iterator == recipes_.end())
	{
		return NULL_ENTITY;
	}

	return iterator->second(registry);
}

Entity ActorFactory::BuildPlayer(EcsRegistry& registry)
{
	ActorDataLoader::PlayerBinaryData playerParam{};                 // プレイヤーパラメータ
	std::wstring csvPath = std::wstring(Application::PATH_CSV) + PLAYER_CSV_NAME;     // CSVパス
	std::wstring binaryPath = std::wstring(Application::PATH_BINARY) + PLAYER_BIN_NAME; // バイナリパス

	auto masterEntities = registry.GetEntitiesWith<ActorMasterComponent>();
	if (!masterEntities.empty() && registry.GetComponent<ActorMasterComponent>(masterEntities.front()).isPlayerLoaded)
	{
		playerParam = registry.GetComponent<ActorMasterComponent>(masterEntities.front()).playerData;
	}
	else
	{
		ActorDataLoader::LoadPlayerData(csvPath, binaryPath, playerParam);
	}

	Entity playerEntity = registry.CreateEntity(); // プレイヤーエンティティ

	TransformComponent playerTransform{};
	playerTransform.scale = playerParam.scale;
	registry.AddComponent<TransformComponent>(playerEntity, playerTransform);

	VelocityComponent playerVelocity{};
	playerVelocity.maxSpeed = playerParam.maxSpeed;
	registry.AddComponent<VelocityComponent>(playerEntity, playerVelocity);

	PlayerInputComponent playerInput{};
	playerInput.moveSpeed = playerParam.moveSpeed;
	playerInput.jumpPower = playerParam.jumpPower;
	registry.AddComponent<PlayerInputComponent>(playerEntity, playerInput);

	ModelComponent modelComponent{};
	int baseHandle = ResourceManager::GetInstance().GetHandleId(KEY_MODEL_PLAYER);
	modelComponent.modelHandle = (baseHandle != -1) ? MV1DuplicateModel(baseHandle) : -1;
	BuildModelFrameInfos(modelComponent);
	registry.AddComponent<ModelComponent>(playerEntity, modelComponent);

	ShaderComponent shaderComponent{};
	shaderComponent.vertexShaderHandle = -1;// 頂点シェーダ
	shaderComponent.pixelShaderHandle = -1;   // ピクセルシェーダ

	CB_PixelLambert lambertParam{};
	lambertParam.diffuseColor = GetColorF(1.0f, 1.0f, 1.0f, 1.0f);
	lambertParam.ambientColor = GetColorF(0.7f, 0.7f, 0.7f, 1.0f);
	lambertParam.lightDirection = VGet(1.0f, -1.0f, 1.0f);
	SetShaderPixelParameter(shaderComponent, lambertParam);
	registry.AddComponent<ShaderComponent>(playerEntity, shaderComponent);

	StatusComponent playerStatus{};
	playerStatus.maxHp = playerParam.maxHp;
	playerStatus.currentHp = playerParam.maxHp;
	playerStatus.attackPower = playerParam.attackPower;
	playerStatus.defensePower = playerParam.defensePower;
	playerStatus.nextLevelExperience = playerParam.nextLevelExperience;
	playerStatus.growthHp = playerParam.growthHp;
	playerStatus.growthAttack = playerParam.growthAttack;
	playerStatus.growthDefense = playerParam.growthDefense;
	registry.AddComponent<StatusComponent>(playerEntity, playerStatus);

	registry.AddComponent<SoundComponent>(playerEntity, SoundComponent{});

	// 汎用コライダーの構築
	CollisionComponent collisionComponent{};
	for (int index = 0; index < playerParam.colliderCount; ++index)
	{
		auto collider = CreateColliderFromSlot(
			playerParam.colliders[index],
			ColliderBase::TAG::PLAYER,
			modelComponent.modelHandle
		);
		if (collider != nullptr)
		{
			collisionComponent.colliders.push_back(collider);
		}
	}
	registry.AddComponent<CollisionComponent>(playerEntity, collisionComponent);

	registry.AddComponent<AnimationComponent>(playerEntity, AnimationComponent{});

	int handleMove = ResourceManager::GetInstance().GetHandleId(L"ANIM_PLAYER_RUN");
	int handleJump = ResourceManager::GetInstance().GetHandleId(L"ANIM_PLAYER_JUMP");
	int handleRight1 = ResourceManager::GetInstance().GetHandleId(L"ANIM_PLAYER_ATTACK_R1");
	int handleRight2 = ResourceManager::GetInstance().GetHandleId(L"ANIM_PLAYER_ATTACK_R2");
	int handleLeft1 = ResourceManager::GetInstance().GetHandleId(L"ANIM_PLAYER_ATTACK_L1");
	int handleLeft2 = ResourceManager::GetInstance().GetHandleId(L"ANIM_PLAYER_ATTACK_L2");
	int handleJumpAttack = ResourceManager::GetInstance().GetHandleId(L"ANIM_PLAYER_JUMP_ATTACK");
	int handleDamage = ResourceManager::GetInstance().GetHandleId(L"ANIM_PLAYER_DAMAGE");

	constexpr float PLAYER_ANIM_SPEED = 60.0f;
	constexpr float PLAYER_JUMP_ANIM_SPEED = 45.0f;

	AnimationSystem::AddInternal(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::IDLE), 0, PLAYER_ANIM_SPEED);
	AnimationSystem::AddExternal(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::MOVE), handleMove, PLAYER_ANIM_SPEED);
	AnimationSystem::AddExternal(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::JUMP), handleJump, PLAYER_JUMP_ANIM_SPEED);
	AnimationSystem::AddExternal(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ATTACK_RIGHT_1), handleRight1, PLAYER_ANIM_SPEED);
	AnimationSystem::AddExternal(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ATTACK_RIGHT_2), handleRight2, PLAYER_ANIM_SPEED);
	AnimationSystem::AddExternal(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ATTACK_LEFT_1), handleLeft1, PLAYER_ANIM_SPEED);
	AnimationSystem::AddExternal(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::ATTACK_LEFT_2), handleLeft2, PLAYER_ANIM_SPEED);
	AnimationSystem::AddExternal(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::JUMP_ATTACK), handleJumpAttack, PLAYER_ANIM_SPEED);
	AnimationSystem::AddExternal(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::DAMAGE), handleDamage, PLAYER_ANIM_SPEED);

	// 初期状態はIDLEをループ再生
	AnimationSystem::Play(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::IDLE), true, 60.0f);

#ifdef _DEBUG
	DebugGuiComponent playerGui{};
	playerGui.windowTitle = "Player";
	playerGui.saveType = DEBUG_SAVE_TYPE::PLAYER;
	playerGui.csvFilePath = csvPath;
	playerGui.binaryFilePath = binaryPath;
	registry.AddComponent<DebugGuiComponent>(playerEntity, playerGui);
#endif // _DEBUG

	WeaponInventoryComponent weaponInventory{};
	weaponInventory.rightSlots[0].weaponId = 4; // MODEL_SWORD
	weaponInventory.leftSlots[0].weaponId = 4;  // MODEL_SWORD
	registry.AddComponent<WeaponInventoryComponent>(playerEntity, weaponInventory);

	return playerEntity;
}

Entity ActorFactory::BuildSword(EcsRegistry& registry)
{
	Entity swordEntity = registry.CreateEntity(); // 剣エンティティ

	TransformComponent transform{};
	transform.rotationEuler = VGet(
		UtilityMath::Deg2RadF(180.0f), // X軸の角度
		UtilityMath::Deg2RadF(0.0f),  // Y軸の角度
		UtilityMath::Deg2RadF(0.0f)   // Z軸の角度
	);
	transform.rotation_ = Quaternion::CreateEuler(
		transform.rotationEuler.x,
		transform.rotationEuler.y,
		transform.rotationEuler.z
	);
	transform.scale = VGet(1.0f, 1.0f, 1.0f);
	registry.AddComponent<TransformComponent>(swordEntity, transform);

	ModelComponent modelComponent{};
	modelComponent.modelHandle = ResourceManager::GetInstance().GetHandleId(KEY_MODEL_SWORD);
	BuildModelFrameInfos(modelComponent);
	registry.AddComponent<ModelComponent>(swordEntity, modelComponent);

	ShaderComponent shaderComponent{};
	shaderComponent.vertexShaderHandle = ResourceManager::GetInstance().GetHandleId(L"VS_LAMBERT");
	shaderComponent.pixelShaderHandle = ResourceManager::GetInstance().GetHandleId(L"PS_METAL"); 

	CB_PixelMetal metalParam{};
	metalParam.diffuseColor = GetColorF(1.0f, 1.0f, 1.0f, 1.0f);
	metalParam.ambientColor = GetColorF(0.5f, 0.5f, 0.5f, 1.0f);
	metalParam.specularColor = GetColorF(1.0f, 1.0f, 1.0f, 1.0f); 
	metalParam.lightDirection = VGet(1.0f, -1.0f, 1.0f);
	metalParam.specularPower = 20.0f; // 反射の鋭さ
	
	VECTOR camPos = GetCameraPosition();
	metalParam.cameraPosX = camPos.x;
	metalParam.cameraPosY = camPos.y;
	metalParam.cameraPosZ = camPos.z;
	SetShaderPixelParameter(shaderComponent, metalParam);
	registry.AddComponent<ShaderComponent>(swordEntity, shaderComponent);

	HierarchyComponent hierarchy{};
	hierarchy.attachBoneName = L"mixamorig:RightHandIndex2";
	registry.AddComponent<HierarchyComponent>(swordEntity, hierarchy);

	// カプセルコライダーを剣タグで作成
	auto swordCapsule = std::make_shared<ColliderCapsule>(
		ColliderBase::TAG::PLAYER_WEAPON,
		nullptr,
		VGet(0.0f, 0.0f, 0.0f),
		VGet(0.0f, 50.0f, 0.0f),
		0.5f
	);
	swordCapsule->AddTargetTag(ColliderBase::TAG::ENEMY);

	CollisionComponent collisionComponent{};
	collisionComponent.colliders.push_back(swordCapsule);
	registry.AddComponent<CollisionComponent>(swordEntity, collisionComponent);

#ifdef _DEBUG
	DebugGuiComponent swordGui{};
	swordGui.windowTitle = "Sword";
	swordGui.saveType = DEBUG_SAVE_TYPE::NONE;
	registry.AddComponent<DebugGuiComponent>(swordEntity, swordGui);
#endif // _DEBUG

	return swordEntity;
}

Entity ActorFactory::BuildEnemy(EcsRegistry& registry)
{
	return BuildEnemyByType(registry, KEY_MODEL_ENEMY, EnemyComponent::ENEMY_TYPE::NORMAL, "Enemy_");
}

Entity ActorFactory::BuildMiniBoss(EcsRegistry& registry)
{
	return BuildEnemyByType(registry, KEY_MODEL_MINI_BOSS, EnemyComponent::ENEMY_TYPE::MINI_BOSS, "MiniBoss_");
}

Entity ActorFactory::BuildEnemyByType(
	EcsRegistry& registry,
	const wchar_t* modelKey,
	EnemyComponent::ENEMY_TYPE enemyType,
	const char* guiPrefix)
{
	const bool IS_MINI_BOSS = (enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS);
	const wchar_t* csvName = IS_MINI_BOSS ? MINI_BOSS_CSV_NAME : ENEMY_CSV_NAME;
	const wchar_t* binName = IS_MINI_BOSS ? MINI_BOSS_BIN_NAME : ENEMY_BIN_NAME;

	ActorDataLoader::EnemyBinaryData enemyParam{};
	std::wstring csvPath = std::wstring(Application::PATH_CSV) + csvName;
	std::wstring binaryPath = std::wstring(Application::PATH_BINARY) + binName;
	auto masterEntities = registry.GetEntitiesWith<ActorMasterComponent>();

	if (!masterEntities.empty())
	{
		const auto& master = registry.GetComponent<ActorMasterComponent>(masterEntities.front());

		if (IS_MINI_BOSS && master.isMiniBossLoaded)
		{
			enemyParam = master.miniBossData;
		}
		else if (!IS_MINI_BOSS && master.isEnemyLoaded)
		{
			enemyParam = master.enemyData;
		}
	}
	else
	{
		ActorDataLoader::LoadEnemyData(csvPath, binaryPath, enemyParam);
	}

	Entity enemyEntity = registry.CreateEntity(); // エネミーエンティティ

	TransformComponent transform{};
	transform.scale = enemyParam.scale;
	registry.AddComponent<TransformComponent>(enemyEntity, transform);

	VelocityComponent velocity{};
	registry.AddComponent<VelocityComponent>(enemyEntity, velocity);

	EnemyComponent enemyComp{};
	enemyComp.enemyType = enemyType;
	registry.AddComponent<EnemyComponent>(enemyEntity, enemyComp);

	ModelComponent modelComponent{};
	int baseHandle = ResourceManager::GetInstance().GetHandleId(modelKey);
	modelComponent.modelHandle = (baseHandle != -1) ? MV1DuplicateModel(baseHandle) : -1;
	BuildModelFrameInfos(modelComponent);
	registry.AddComponent<ModelComponent>(enemyEntity, modelComponent);

	ShaderComponent shaderComponent{};
	shaderComponent.vertexShaderHandle = -1; // スキニングモデルのため標準パイプラインを使用
	shaderComponent.pixelShaderHandle = -1;

	CB_PixelLambert lambertParam{};
	lambertParam.diffuseColor = GetColorF(1.0f, 1.0f, 1.0f, 1.0f);
	lambertParam.ambientColor = GetColorF(0.7f, 0.7f, 0.7f, 1.0f);
	lambertParam.lightDirection = VNorm(VGet(1.0f, -1.0f, 1.0f));
	SetShaderPixelParameter(shaderComponent, lambertParam);
	registry.AddComponent<ShaderComponent>(enemyEntity, shaderComponent);

	StatusComponent enemyStatus{};
	enemyStatus.maxHp = enemyParam.maxHp;
	enemyStatus.currentHp = enemyParam.maxHp;
	enemyStatus.attackPower = enemyParam.attackPower;
	enemyStatus.defensePower = enemyParam.defensePower;
	enemyStatus.rewardExperience = enemyParam.rewardExperience;
	enemyStatus.invincibleDuration = 0.5f; // 1回の攻撃モーションで多段ヒット即死するのを防止
	registry.AddComponent<StatusComponent>(enemyEntity, enemyStatus);

	// 汎用コライダーの構築
	CollisionComponent collisionComponent{};
	for (int index = 0; index < enemyParam.colliderCount; ++index)
	{
		auto collider = CreateColliderFromSlot(
			enemyParam.colliders[index],
			ColliderBase::TAG::ENEMY,
			modelComponent.modelHandle
		);
		if (collider != nullptr)
		{
			collisionComponent.colliders.push_back(collider);
		}
	}
	registry.AddComponent<CollisionComponent>(enemyEntity, collisionComponent);

	// 内部アニメーションの登録（0〜7）
	constexpr float ENEMY_ANIM_SPEED = 30.0f;
	registry.AddComponent<AnimationComponent>(enemyEntity, AnimationComponent{});
	AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::ATTACK_SHIELD), 0, ENEMY_ANIM_SPEED);
	AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::ATTACK_SLASH),  1, ENEMY_ANIM_SPEED);
	AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::DAMAGED),       2, ENEMY_ANIM_SPEED);
	AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::DEATH),         3, ENEMY_ANIM_SPEED);
	AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::IDLE),          4, ENEMY_ANIM_SPEED);
	AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::ROAR),          5, ENEMY_ANIM_SPEED);
	AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::RUN),           6, ENEMY_ANIM_SPEED);
	AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::WALK),          7, ENEMY_ANIM_SPEED);
	AnimationSystem::Play(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::IDLE), true, 0.0f);

	// 左手だけに武器を装備（雑魚敵・中ボス共通。モデル左右に合わせたフレーム名を指定）
	if (enemyType == EnemyComponent::ENEMY_TYPE::NORMAL ||
		enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS)
	{
		constexpr int NORMAL_ENEMY_WEAPON_ID = 5; // MODEL_LONG_SWORD
		constexpr int MINI_BOSS_WEAPON_ID = 3;    // MDOEL_CLAYMORE
		const bool isMiniBoss = (enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS);

		WeaponInventoryComponent weaponInventory{};
		weaponInventory.leftSlots[0].weaponId = isMiniBoss
			? MINI_BOSS_WEAPON_ID
			: NORMAL_ENEMY_WEAPON_ID;
		weaponInventory.rightAttachBoneName = isMiniBoss ? L"Hand_L" : L"HandIndex1_L";
		weaponInventory.leftAttachBoneName  = isMiniBoss ? L"Hand_R" : L"HandIndex1_R";
		registry.AddComponent<WeaponInventoryComponent>(enemyEntity, weaponInventory);
	}

#ifdef _DEBUG
	DebugGuiComponent enemyGui{};
	enemyGui.windowTitle = std::string(guiPrefix) + std::to_string(static_cast<int>(enemyEntity));
	enemyGui.saveType = DEBUG_SAVE_TYPE::ENEMY;
	enemyGui.csvFilePath = csvPath;
	enemyGui.binaryFilePath = binaryPath;
	registry.AddComponent<DebugGuiComponent>(enemyEntity, enemyGui);
#endif // _DEBUG

	return enemyEntity;
}

Entity ActorFactory::CreateCamera(EcsRegistry& registry, Entity targetEntity)
{
	ActorDataLoader::CameraBinaryData cameraParam{};                 // カメラパラメータ
	std::wstring csvPath = std::wstring(Application::PATH_CSV) + CAMERA_CSV_NAME;     // CSVパス
	std::wstring binaryPath = std::wstring(Application::PATH_BINARY) + CAMERA_BIN_NAME; // バイナリパス

	auto masterEntities = registry.GetEntitiesWith<ActorMasterComponent>();
	if (!masterEntities.empty() && registry.GetComponent<ActorMasterComponent>(masterEntities.front()).isCameraLoaded)
	{
		cameraParam = registry.GetComponent<ActorMasterComponent>(masterEntities.front()).cameraData;
	}
	else
	{
		ActorDataLoader::LoadCameraData(csvPath, binaryPath, cameraParam);
	}

	Entity cameraEntity = registry.CreateEntity(); // カメラエンティティ
	registry.AddComponent<TransformComponent>(cameraEntity, TransformComponent{});

	CameraComponent cameraData{};
	cameraData.targetEntity = targetEntity;
	cameraData.mode = CAMERA_MODE::TRACKING;
	cameraData.targetOffset = cameraParam.targetOffset;
	cameraData.distance = cameraParam.distance;
	cameraData.angleH = cameraParam.angleHorizontal;
	cameraData.angleV = cameraParam.angleVertical;
	cameraData.rotationSpeed = cameraParam.rotationSpeed;
	cameraData.freeMoveSpeed = cameraParam.freeMoveSpeed;
	cameraData.fov = cameraParam.fov;
	cameraData.nearZ = cameraParam.nearZ;
	cameraData.farZ = cameraParam.farZ;
	registry.AddComponent<CameraComponent>(cameraEntity, cameraData);

	// カメラの汎用コライダー構築
	CollisionComponent collisionComponent{};
	for (int index = 0; index < cameraParam.colliderCount; ++index)
	{
		auto collider = CreateColliderFromSlot(
			cameraParam.colliders[index],
			ColliderBase::TAG::WALL,
			-1
		);
		if (collider != nullptr)
		{
			collisionComponent.colliders.push_back(collider);
		}
	}
	if (cameraParam.colliderCount > 0)
	{
		registry.AddComponent<CollisionComponent>(cameraEntity, collisionComponent);
	}

#ifdef _DEBUG
	DebugGuiComponent cameraGui{};
	cameraGui.windowTitle = "Camera";
	cameraGui.saveType = DEBUG_SAVE_TYPE::CAMERA;
	cameraGui.csvFilePath = csvPath;
	cameraGui.binaryFilePath = binaryPath;
	registry.AddComponent<DebugGuiComponent>(cameraEntity, cameraGui);
#endif // _DEBUG

	return cameraEntity;
}

Entity ActorFactory::BuildSkyBox(EcsRegistry& registry)
{
	Entity skyBoxEntity = registry.CreateEntity();

	TransformComponent transform{};
	transform.position = VGet(0.0f, 0.0f, 0.0f);
	transform.scale = VGet(1.0f, 1.0f, 1.0f);
	registry.AddComponent<TransformComponent>(skyBoxEntity, transform);

	ImageComponent image{};
	image.imageHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_SKYBOX");
	registry.AddComponent<ImageComponent>(skyBoxEntity, image);

	ShaderComponent shader{};
	shader.vertexShaderHandle = -1;
	shader.pixelShaderHandle = ResourceManager::GetInstance().GetHandleId(L"PS_SKY_DOME");

	CB_PixelSkyBox skyParam{};
	skyParam.front = GetCameraFrontVector();
	skyParam.fov = GetCameraFov();
	skyParam.aspect = static_cast<float>(Application::SCREEN_SIZE_X) /
		static_cast<float>(Application::SCREEN_SIZE_Y);
	skyParam.screenWidth = static_cast<float>(Application::SCREEN_SIZE_X);
	skyParam.screenHeight = static_cast<float>(Application::SCREEN_SIZE_Y);
	SetShaderPixelParameter(shader, skyParam);
	registry.AddComponent<ShaderComponent>(skyBoxEntity, shader);

	return skyBoxEntity;
}