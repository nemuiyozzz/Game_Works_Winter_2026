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
	constexpr const wchar_t* KEY_MODEL_BOSS = L"MODEL_BOSS";           // ボスモデル
	constexpr const wchar_t* RECIPE_ENEMY = L"Enemy";                // エネミーレシピ名
	constexpr const wchar_t* RECIPE_MINI_BOSS = L"MiniBoss";         // 中ボスレシピ名
	constexpr const wchar_t* RECIPE_BOSS = L"Boss";                  // ボスレシピ名
	constexpr const wchar_t* KEY_MODEL_SWORD = L"MODEL_SWORD";       // 剣モデル
	constexpr const wchar_t* RECIPE_SWORD = L"Sword";            // 剣レシピ名
	constexpr const wchar_t* RECIPE_SKYBOX = L"SkyBox";          // スカイボックスレシピ名

	// 大ボス補正倍率・パラメータ定数
	constexpr float BOSS_SCALE_MULTIPLIER = 1.35f;   // 大ボスのモデル倍率
	constexpr float BOSS_HP_MULTIPLIER = 3.0f;       // 中ボス基準のHP倍率
	constexpr float BOSS_ATTACK_MULTIPLIER = 0.38f;  // 中ボス基準の攻撃力倍率
	constexpr float BOSS_DEFENSE_MULTIPLIER = 1.5f;  // 中ボス基準の防御力倍率
	constexpr int BOSS_REWARD_EXP = 10000;           // 大ボス撃破時の獲得経験値
	constexpr float BOSS_MAX_POISE = 500.0f;         // 大ボスの最大体勢値
}

std::shared_ptr<ColliderBase> ActorFactory::CreateColliderFromSlot(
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
			collider->AddTargetTag(ColliderBase::TAG::BUILDING);
			collider->AddTargetTag(ColliderBase::TAG::WALL);
			collider->AddTargetTag(ColliderBase::TAG::ENEMY);
		}
		else if (selfTag == ColliderBase::TAG::ENEMY)
		{
			collider->AddTargetTag(ColliderBase::TAG::STAGE);
			collider->AddTargetTag(ColliderBase::TAG::BUILDING);
			collider->AddTargetTag(ColliderBase::TAG::WALL);
			collider->AddTargetTag(ColliderBase::TAG::PLAYER);
			collider->AddTargetTag(ColliderBase::TAG::ENEMY);
			collider->AddTargetTag(ColliderBase::TAG::PLAYER_WEAPON);
		}
	}

	return collider;
}

std::unordered_map<std::wstring, ActorFactory::RecipeFunc> ActorFactory::recipes_;

void ActorFactory::RegisterDefaultRecipes(void)
{
	RegisterRecipe(RECIPE_PLAYER, BuildPlayer);
	RegisterRecipe(RECIPE_ENEMY, BuildEnemy);
	RegisterRecipe(RECIPE_MINI_BOSS, BuildMiniBoss);
	RegisterRecipe(RECIPE_BOSS, BuildBoss);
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

	// プレイヤー内部アニメーションの登録（0〜25）
	constexpr float PLAYER_ANIM_SPEED = 30.0f;
	constexpr float PLAYER_EVADE_ANIM_SPEED = 85.0f;
	const int animCount = static_cast<int>(PlayerControlSystem::PLAYER_ANIM::COUNT);
	for (int animIndex = 0; animIndex < animCount; ++animIndex)
	{
		const float animSpeed =
			(animIndex == static_cast<int>(PlayerControlSystem::PLAYER_ANIM::DODGE_ROLL))
			? PLAYER_EVADE_ANIM_SPEED
			: PLAYER_ANIM_SPEED;
		AnimationSystem::AddInternal(registry, playerEntity, animIndex, animIndex, animSpeed);
	}

	// 初期状態はIDLEをループ再生
	AnimationSystem::Play(
		registry, playerEntity, static_cast<int>(PlayerControlSystem::PLAYER_ANIM::IDLE), true, 0.2f);

#ifdef _DEBUG
	DebugGuiComponent playerGui{};
	playerGui.windowTitle = "Player";
	playerGui.saveType = DEBUG_SAVE_TYPE::PLAYER;
	playerGui.csvFilePath = csvPath;
	playerGui.binaryFilePath = binaryPath;
	registry.AddComponent<DebugGuiComponent>(playerEntity, playerGui);
#endif // _DEBUG

	WeaponInventoryComponent weaponInventory{};
#ifdef _DEBUG
	// デバッグ用：全6種類の武器を左右スロットに初期装備させる
	weaponInventory.rightSlots[0].weaponId = 0; // MODEL_AXE
	weaponInventory.rightSlots[1].weaponId = 1; // MDOEL_HAMMER
	weaponInventory.rightSlots[2].weaponId = 2; // MODEL_PICKAXE
	weaponInventory.leftSlots[0].weaponId = 3;  // MDOEL_CLAYMORE
	weaponInventory.leftSlots[1].weaponId = 4;  // MODEL_SWORD
	weaponInventory.leftSlots[2].weaponId = 5;  // MODEL_LONG_SWORD
#else
	weaponInventory.rightSlots[0].weaponId = 4; // MODEL_SWORD
	weaponInventory.leftSlots[0].weaponId = 4;  // MODEL_SWORD
#endif // _DEBUG
	weaponInventory.rightAttachBoneName = L"Weapon_R";
	weaponInventory.leftAttachBoneName = L"Weapon_L";
	weaponInventory.rightElbowBoneName = L"ForeArm_R";
	weaponInventory.leftElbowBoneName = L"ForeArm_L";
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

Entity ActorFactory::BuildBoss(EcsRegistry& registry)
{
	return BuildEnemyByType(registry, KEY_MODEL_BOSS, EnemyComponent::ENEMY_TYPE::BOSS, "Boss_");
}

Entity ActorFactory::BuildEnemyByType(
	EcsRegistry& registry,
	const wchar_t* modelKey,
	EnemyComponent::ENEMY_TYPE enemyType,
	const char* guiPrefix)
{
	const bool IS_BOSS = (enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
	const bool IS_MINI_BOSS_OR_BOSS =
		(enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS) || IS_BOSS;
	const wchar_t* csvName = IS_MINI_BOSS_OR_BOSS ? MINI_BOSS_CSV_NAME : ENEMY_CSV_NAME;
	const wchar_t* binName = IS_MINI_BOSS_OR_BOSS ? MINI_BOSS_BIN_NAME : ENEMY_BIN_NAME;

	ActorDataLoader::EnemyBinaryData enemyParam{};
	std::wstring csvPath = std::wstring(Application::PATH_CSV) + csvName;
	std::wstring binaryPath = std::wstring(Application::PATH_BINARY) + binName;
	auto masterEntities = registry.GetEntitiesWith<ActorMasterComponent>();

	if (!masterEntities.empty())
	{
		const auto& master = registry.GetComponent<ActorMasterComponent>(masterEntities.front());

		if (IS_MINI_BOSS_OR_BOSS && master.isMiniBossLoaded)
		{
			enemyParam = master.miniBossData;
		}
		else if (!IS_MINI_BOSS_OR_BOSS && master.isEnemyLoaded)
		{
			enemyParam = master.enemyData;
		}
	}
	else
	{
		ActorDataLoader::LoadEnemyData(csvPath, binaryPath, enemyParam);
	}

	if (IS_BOSS)
	{
		// 大ボス用の強化補正（将来専用CSVを作るまでの暫定補正）
		enemyParam.scale = VScale(enemyParam.scale, BOSS_SCALE_MULTIPLIER);
		enemyParam.maxHp = static_cast<int>(static_cast<float>(enemyParam.maxHp) * BOSS_HP_MULTIPLIER);
		enemyParam.attackPower = static_cast<int>(static_cast<float>(enemyParam.attackPower) * BOSS_ATTACK_MULTIPLIER);
		enemyParam.defensePower = static_cast<int>(static_cast<float>(enemyParam.defensePower) * BOSS_DEFENSE_MULTIPLIER);
		enemyParam.rewardExperience = BOSS_REWARD_EXP;
	}

	Entity enemyEntity = registry.CreateEntity(); // エネミーエンティティ

	TransformComponent transform{};
	transform.scale = enemyParam.scale;
	registry.AddComponent<TransformComponent>(enemyEntity, transform);

	VelocityComponent velocity{};
	registry.AddComponent<VelocityComponent>(enemyEntity, velocity);
	registry.AddComponent<SoundComponent>(enemyEntity, SoundComponent{});

	EnemyComponent enemyComp{};
	enemyComp.enemyType = enemyType;
	if (IS_BOSS)
	{
		enemyComp.maxPoise = BOSS_MAX_POISE;
		enemyComp.poise = BOSS_MAX_POISE;
	}
	registry.AddComponent<EnemyComponent>(enemyEntity, enemyComp);

	ModelComponent modelComponent{};
	int baseHandle = ResourceManager::GetInstance().GetHandleId(modelKey);
	modelComponent.modelHandle = (baseHandle != -1) ? MV1DuplicateModel(baseHandle) : -1;
	if (modelComponent.modelHandle != -1)
	{
		MV1SetOpacityRate(modelComponent.modelHandle, 0.02f);
	}
	BuildModelFrameInfos(modelComponent);
	registry.AddComponent<ModelComponent>(enemyEntity, modelComponent);

	ShaderComponent shaderComponent{};
	shaderComponent.vertexShaderHandle = -1; // スキニングモデルのため標準パイプラインを使用
	shaderComponent.pixelShaderHandle = ResourceManager::GetInstance().GetHandleId(L"PS_SPAWN_FOG");

	CB_PixelSpawnFog spawnFogParam{};
	spawnFogParam.progress = 0.0f;
	spawnFogParam.time = 0.0f;
	spawnFogParam.edgeWidth = 0.28f;
	SetShaderPixelParameter(shaderComponent, spawnFogParam);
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

	// 内部アニメーションの登録
	constexpr float ENEMY_ANIM_SPEED = 30.0f;
	registry.AddComponent<AnimationComponent>(enemyEntity, AnimationComponent{});

	if (IS_BOSS)
	{
		struct BossAnimEntry
		{
			EnemyComponent::ENEMY_ANIM type;
			const wchar_t* name;
			int fallbackIndex;
		};

		static constexpr BossAnimEntry BOSS_ANIM_TABLE[] = {
			{ EnemyComponent::ENEMY_ANIM::IDLE,                        L"IDLE",                    0 },
			{ EnemyComponent::ENEMY_ANIM::WALK,                        L"WALK",                    0 },
			{ EnemyComponent::ENEMY_ANIM::RUN,                         L"DASH",                    0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_DASH,                   L"DASH",                    0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_PARRIED_1,              L"PARRIED_1",               0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_STAGGER,                L"STAGGER",                 0 },
			{ EnemyComponent::ENEMY_ANIM::DAMAGED,                     L"DAMAGED",                 0 },
			{ EnemyComponent::ENEMY_ANIM::DEATH,                       L"DEATH",                   0 },
			{ EnemyComponent::ENEMY_ANIM::ROAR,                        L"IDLE",                    0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_SLASH_DELAY_PREP,       L"SLASH_DELAY_PREP",        0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_SLASH_DELAY,            L"SLASH_DELAY",             0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_MELEE_COMBO_1,          L"MELEE_COMBO_1",           0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_MELEE_COMBO_2,          L"MELEE_COMBO_2",           0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_MELEE_COMBO_3,          L"MELEE_COMBO_3",           0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_THRUST_PREP,            L"THRUST_PREP",             0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_THRUST,                 L"THRUST",                  0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_SLASH_PREP, L"TELEKINESIS_SLASH_PREP",  0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_SLASH_1,    L"TELEKINESIS_SLASH_1",     0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_SLASH_2,    L"TELEKINESIS_SLASH_2",     0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_SLASH_3,    L"TELEKINESIS_SLASH_3",     0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_DRILL_PREP, L"TELEKINESIS_DRILL_PREP",  0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_DRILL,      L"TELEKINESIS_DRILL",       0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_TELEKINESIS_THROW,      L"TELEKINESIS_THROW",       0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_SHIELD_SLAM_PREP,       L"SHIELD_SLAM_PREP",        0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_SHIELD_SLAM,            L"SHIELD_SLAM",             0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_SHOULDER_TACKLE_PREP,   L"SHOULDER_TACKLE_PREP",    0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_SHOULDER_TACKLE,        L"SHOULDER_TACKLE",         0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_GRAB_PREP,              L"GRAB_PREP",               0 },
			{ EnemyComponent::ENEMY_ANIM::BOSS_GRAB,                   L"GRAB",                    0 },
		};

		for (const BossAnimEntry& entry : BOSS_ANIM_TABLE)
		{
			AnimationSystem::AddInternalByName(
				registry, enemyEntity, static_cast<int>(entry.type),
				entry.name, ENEMY_ANIM_SPEED, entry.fallbackIndex);
		}
	}
	else
	{
		AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::ATTACK_SHIELD), 0, ENEMY_ANIM_SPEED);
		AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::ATTACK_SLASH),  1, ENEMY_ANIM_SPEED);
		AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::DAMAGED),       2, ENEMY_ANIM_SPEED);
		AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::DEATH),         3, ENEMY_ANIM_SPEED);
		AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::IDLE),          4, ENEMY_ANIM_SPEED);
		AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::ROAR),          5, ENEMY_ANIM_SPEED);
		AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::RUN),           6, ENEMY_ANIM_SPEED);
		AnimationSystem::AddInternal(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::WALK),          7, ENEMY_ANIM_SPEED);
	}
	AnimationSystem::Play(registry, enemyEntity, static_cast<int>(EnemyComponent::ENEMY_ANIM::IDLE), true, 0.0f);

	// 武器装備設定
	if (IS_BOSS)
	{
		constexpr int BOSS_SWORD_WEAPON_ID = 6;  // MODEL_BOSS_SWORD
		constexpr int BOSS_SHIELD_WEAPON_ID = 7; // MODEL_BOSS_SHIELD

		WeaponInventoryComponent weaponInventory{};
		weaponInventory.rightSlots[0].weaponId = BOSS_SWORD_WEAPON_ID;
		weaponInventory.leftSlots[0].weaponId = BOSS_SHIELD_WEAPON_ID;
		weaponInventory.rightAttachBoneName = L"Weapon_R";
		weaponInventory.leftAttachBoneName  = L"Weapon_L";
		weaponInventory.rightElbowBoneName = L"ForeArm_R";
		weaponInventory.leftElbowBoneName  = L"ForeArm_L";
		registry.AddComponent<WeaponInventoryComponent>(enemyEntity, weaponInventory);
	}
	else if (enemyType == EnemyComponent::ENEMY_TYPE::NORMAL ||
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
		weaponInventory.rightElbowBoneName = L"ForeArm_L";
		weaponInventory.leftElbowBoneName  = L"ForeArm_R";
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
