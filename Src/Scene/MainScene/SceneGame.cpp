#include "../../Pch.h"
#include "SceneGame.h"
#include "../../Application.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/System/ExternalLoader/WeaponDataLoader.h"
#include "../../Engine/System/ExternalLoader/ActorDataLoader.h"
#include "../../Ecs/Component/EnemyComponent.h"
#include "../../Ecs/Component/CollisionComponent.h"
#include "../Stage/StageLobby.h"
#include "../Stage/StageBattle.h"
#include "../Stage/StageTraining.h"
#include "SceneResult.h"
#include "../SceneManager.h"
#include "../../Ecs/Component/HierarchyComponent.h"
#include "../../Ecs/System/CollisionSystem.h"

namespace
{	
	// リソース・レシピキー名関連
	constexpr const wchar_t* KEY_MODEL_PLAYER = L"MODEL_PLAYER"; // プレイヤーモデル
	constexpr const wchar_t* RECIPE_PLAYER = L"Player";          // プレイヤーレシピ名
	constexpr const wchar_t* KEY_MODEL_ENEMY = L"MODEL_SAMPLE"; // エネミーモデル
	constexpr const wchar_t* KEY_MODEL_SWORD = L"MODEL_SWORD"; // 剣モデル
}

SceneGame::SceneGame(void)
	: playerEntity_(NULL_ENTITY)
	, cameraEntity_(NULL_ENTITY)
	, defeatedEnemyCount_(0)
{
}

SceneGame::~SceneGame(void)
{
}

void SceneGame::Load(void)
{
	SceneBase::Load();

	ResourceManager::GetInstance().Load(KEY_MODEL_PLAYER);
	ResourceManager::GetInstance().Load(KEY_MODEL_ENEMY);
	ResourceManager::GetInstance().Load(KEY_MODEL_SWORD);

	ResourceManager::GetInstance().Load(L"ANIM_PLAYER_RUN");
	ResourceManager::GetInstance().Load(L"ANIM_PLAYER_JUMP");
	ResourceManager::GetInstance().Load(L"ANIM_PLAYER_ATTACK");

	ResourceManager::GetInstance().Load(L"VS_LAMBERT");
	ResourceManager::GetInstance().Load(L"PS_LAMBERT");
	ResourceManager::GetInstance().Load(L"PS_METAL");

	ResourceManager::GetInstance().Load(L"SE_SWORD_SWING");
	ResourceManager::GetInstance().Load(L"SE_SWORD_HIT");

	// 武器マスターデータの読み込み
	const std::wstring weaponCsv = std::wstring(Application::PATH_CSV) + L"WeaponData.csv";
	const std::wstring weaponBin = std::wstring(Application::PATH_BINARY) + L"WeaponData.bin";
#ifdef _DEBUG
	WeaponDataLoader::ConvertCsvToBinary(weaponCsv, weaponBin);
#endif
	WeaponDataLoader::LoadFromBinary(weaponBin, preloadedWeaponMaster_.data);

	// アクターマスターデータの読み込み
	preloadedActorMaster_.isPlayerLoaded = ActorDataLoader::LoadPlayerData(
		std::wstring(Application::PATH_CSV) + L"PlayerParam.csv",
		std::wstring(Application::PATH_BINARY) + L"PlayerParam.bin",
		preloadedActorMaster_.playerData);
	preloadedActorMaster_.isEnemyLoaded = ActorDataLoader::LoadEnemyData(
		std::wstring(Application::PATH_CSV) + L"EnemyParam.csv",
		std::wstring(Application::PATH_BINARY) + L"EnemyParam.bin",
		preloadedActorMaster_.enemyData);
	preloadedActorMaster_.isCameraLoaded = ActorDataLoader::LoadCameraData(
		std::wstring(Application::PATH_CSV) + L"CameraParam.csv",
		std::wstring(Application::PATH_BINARY) + L"CameraParam.bin",
		preloadedActorMaster_.cameraData);
}

void SceneGame::Initialize(void)
{
	SceneBase::Initialize();
	ecsWorld_.Initialize();

	// マスターデータ保持用エンティティの登録（SpawnActorより先に登録する）
	EcsRegistry& registry = ecsWorld_.GetRegistry();
	Entity masterEntity = registry.CreateEntity();
	registry.AddComponent<WeaponMasterComponent>(masterEntity, preloadedWeaponMaster_);
	registry.AddComponent<ActorMasterComponent>(masterEntity, preloadedActorMaster_);

	playerEntity_ = ecsWorld_.SpawnActor(RECIPE_PLAYER);
	cameraEntity_ = ecsWorld_.SpawnCamera(playerEntity_);

	stageManager_ = std::make_unique<StageManager>(registry, playerEntity_);
	stageManager_->Initialize();
	stageManager_->SetupFirstStage(std::make_shared<StageBattle>(registry));
}

void SceneGame::Update(void)
{
	stageManager_->Update();

	if (stageManager_->GetStageChanging())
	{
		return;
	}

	auto enemies = ecsWorld_.GetRegistry().GetEntitiesWith<EnemyComponent, CollisionComponent>();

	for (Entity enemy : enemies)
	{
		if (CollisionSystem::CheckHitByTag(ecsWorld_.GetRegistry(), enemy,
			ColliderBase::TAG::PLAYER_WEAPON))
		{
			ecsWorld_.GetRegistry().DestroyEntity(enemy);
			defeatedEnemyCount_++;
		}
	}

	//// 5体倒したらリザルトシーンへ遷移
	//if (defeatedEnemyCount_ >= 5)
	//{
	//	SceneManager::GetInstance().ChangeScene(std::make_shared<SceneResult>());
	//}

#ifdef _DEBUG
	EcsRegistry& registry = ecsWorld_.GetRegistry();

	if (CheckHitKey(KEY_INPUT_F5) != 0)
	{
		stageManager_->ChangeStage(std::make_shared<StageLobby>(registry));
	}
	else if (CheckHitKey(KEY_INPUT_F6) != 0)
	{
		stageManager_->ChangeStage(std::make_shared<StageBattle>(registry));
	}
	else if (CheckHitKey(KEY_INPUT_F7) != 0)
	{
		stageManager_->ChangeStage(std::make_shared<StageTraining>(registry));
	}
#endif // _DEBUG

	ecsWorld_.Update();
}

void SceneGame::Draw(void)
{
	stageManager_->DrawStage();

	ecsWorld_.Draw();

	stageManager_->DrawOverlay();
}

void SceneGame::Release(void)
{
	if (stageManager_ != nullptr)
	{
		stageManager_->Release();
	}

	ecsWorld_.Release();
}