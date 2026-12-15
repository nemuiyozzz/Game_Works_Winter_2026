#include "../../Pch.h"
#include "SceneGame.h"
#include "../../Application.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/System/ExternalLoader/WeaponDataLoader.h"
#include "../../Engine/System/ExternalLoader/ActorDataLoader.h"
#include "../../Ecs/Component/EnemyComponent.h"
#include "../../Ecs/Component/CollisionComponent.h"
#include "../../Ecs/Component/StatusComponent.h"
#include "../../Ecs/Component/PlayerStateComponent.h"
#include "../../Ecs/Component/TransformComponent.h"
#include <algorithm>
#include "../Stage/StageLobby.h"
#include "../Stage/StageBattle.h"
#include "../Stage/StageTraining.h"
#include "SceneResult.h"
#include "../SceneManager.h"
#include "../../Ecs/Component/HierarchyComponent.h"
#include "../../Ecs/Component/ShaderComponent.h"
#include "../../Ecs/System/CollisionSystem.h"
#include "../../Ecs/System/StatusSystem.h"
#include "../../Ecs/System/SoundSystem.h"
#include "../../Ecs/System/PlayerState/IPlayerState.h"
#include "../../Engine/Graphics/Shader/ShaderParameters.h"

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
	, skyBoxEntity_(NULL_ENTITY)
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
	ResourceManager::GetInstance().Load(L"MODEL_MINI_BOSS");
	ResourceManager::GetInstance().Load(L"MODEL_BLSSING");
	ResourceManager::GetInstance().Load(L"MODEL_SPIRIT_SPRING");
	ResourceManager::GetInstance().Load(KEY_MODEL_SWORD);

	ResourceManager::GetInstance().Load(L"IMAGE_SKYBOX");
	ResourceManager::GetInstance().Load(L"IMAGE_HUD_FRAME");
	ResourceManager::GetInstance().Load(L"IMAGES_HUD_HP_BAR");
	ResourceManager::GetInstance().Load(L"IMAGE_HUD_SKILL_ICON");
	ResourceManager::GetInstance().Load(L"IMAGE_HUD_ARTS_ICON");
	ResourceManager::GetInstance().Load(L"IMAGE_HUD_LEVEL_ORB");
	ResourceManager::GetInstance().Load(L"IMAGE_HUD_EXP_FRAME");
	ResourceManager::GetInstance().Load(L"IMAGE_HUD_FLASK_ICON");
	ResourceManager::GetInstance().Load(L"IMAGE_UI_PANEL_BG");
	ResourceManager::GetInstance().Load(L"IMAGES_HUD_FONT");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_0");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_1");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_2");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_3");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_4");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_5");

	ResourceManager::GetInstance().Load(L"VS_LAMBERT");
	ResourceManager::GetInstance().Load(L"PS_LAMBERT");
	ResourceManager::GetInstance().Load(L"PS_METAL");
	ResourceManager::GetInstance().Load(L"PS_SKY_DOME");

	ResourceManager::GetInstance().Load(L"BGM_STAGE");
	ResourceManager::GetInstance().Load(L"BGM_MINI_BOSS");
	ResourceManager::GetInstance().Load(L"BGM_BOSS");
	ResourceManager::GetInstance().Load(L"SE_SWORD_SWING");
	ResourceManager::GetInstance().Load(L"SE_SWORD_HIT");
	ResourceManager::GetInstance().Load(L"SE_ARTS_CHARGE");
	ResourceManager::GetInstance().Load(L"SE_ARTS_LOCK");
	ResourceManager::GetInstance().Load(L"SE_ARTS_EXPLOSION");
	ResourceManager::GetInstance().Load(L"SE_BLESSING_HEAL");
	ResourceManager::GetInstance().Load(L"SE_CRITICAL_HIT");
	ResourceManager::GetInstance().Load(L"SE_DEFEAT");
	ResourceManager::GetInstance().Load(L"SE_ENEMY_ATTACK");
	ResourceManager::GetInstance().Load(L"SE_ENEMY_DEATH");
	ResourceManager::GetInstance().Load(L"SE_ENEMY_STAGGER");
	ResourceManager::GetInstance().Load(L"SE_EVADE");
	ResourceManager::GetInstance().Load(L"SE_FOOTSTEP");
	ResourceManager::GetInstance().Load(L"SE_JUMP");
	ResourceManager::GetInstance().Load(L"SE_LAND");
	ResourceManager::GetInstance().Load(L"SE_LEVEL_UP");
	ResourceManager::GetInstance().Load(L"SE_MAP_OPEN");
	ResourceManager::GetInstance().Load(L"SE_PLAYER_DAMAGE");
	ResourceManager::GetInstance().Load(L"SE_REWARD_OPEN");
	ResourceManager::GetInstance().Load(L"SE_SKILL_CLAW");
	ResourceManager::GetInstance().Load(L"SE_SPIRIT_SPRING");
	ResourceManager::GetInstance().Load(L"SE_UI_CANCEL");
	ResourceManager::GetInstance().Load(L"SE_UI_MAIN_SELECT");
	ResourceManager::GetInstance().Load(L"SE_UI_MOVE");
	ResourceManager::GetInstance().Load(L"SE_UI_SELECT");
	ResourceManager::GetInstance().Load(L"SE_VICTORY");
	ResourceManager::GetInstance().Load(L"SE_WEAPON_SWAP");
	ResourceManager::GetInstance().Load(L"SE_ZONE_SHRINK");
	ResourceManager::GetInstance().Load(L"EFFECT_PILE_BUNKER");
	ResourceManager::GetInstance().Load(L"EFFECT_SITE_OF_GRACE");
	ResourceManager::GetInstance().Load(L"EFFECT_SOUL_CHEST");
	ResourceManager::GetInstance().Load(L"EFFECT_SPIRIT_SPRING");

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

	preloadedActorMaster_.isMiniBossLoaded = ActorDataLoader::LoadEnemyData(
		std::wstring(Application::PATH_CSV) + L"MiniBossParam.csv",
		std::wstring(Application::PATH_BINARY) + L"MiniBossParam.bin",
		preloadedActorMaster_.miniBossData);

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
	skyBoxEntity_ = ecsWorld_.SpawnActor(L"SkyBox");

	stageManager_ = std::make_unique<StageManager>(registry, playerEntity_);
	stageManager_->Initialize();
	stageManager_->SetupFirstStage(std::make_shared<StageBattle>(registry));

	if (auto soundSystem = ecsWorld_.GetUpdateSystem<SoundSystem>())
	{
		soundSystem->PlayBGM(SOUND_ID::BGM_STAGE);
	}
}

void SceneGame::Update(void)
{
	stageManager_->Update();

	if (stageManager_->GetStageChanging())
	{
		return;
	}

	constexpr float ENEMY_HP_BAR_DISPLAY_TIME = 5.0f; // 被弾後の敵HPバー表示時間（秒）

	EcsRegistry& registry = ecsWorld_.GetRegistry();
	auto enemies = registry.GetEntitiesWith<EnemyComponent, CollisionComponent>();

	for (Entity enemy : enemies)
	{
		if (!CollisionSystem::CheckHitByTag(registry, enemy,
			ColliderBase::TAG::PLAYER_WEAPON))
		{
			continue;
		}

		EnemyComponent& enemyComp = registry.GetComponent<EnemyComponent>(enemy);
		enemyComp.hpBarDisplayTimer = ENEMY_HP_BAR_DISPLAY_TIME;

		bool isDefeated = true;
		if (registry.HasComponent<StatusComponent>(enemy))
		{
			StatusComponent& enemyStatus = registry.GetComponent<StatusComponent>(enemy);
			const bool wasVulnerable = (enemyStatus.invincibleTimer <= 0.0f && enemyStatus.currentHp > 0);
			isDefeated = StatusSystem::ApplyDamage(registry, playerEntity_, enemy);
			if (wasVulnerable && !isDefeated)
			{
				constexpr float POISE_DAMAGE_RATIO = 0.5f;
				constexpr float STAGGER_DURATION = 4.5f;
				const float playerAttackPower = registry.HasComponent<StatusComponent>(playerEntity_)
					? static_cast<float>(registry.GetComponent<StatusComponent>(playerEntity_).attackPower)
					: 0.0f;
				enemyComp.poise -= playerAttackPower * POISE_DAMAGE_RATIO;
				if (enemyComp.poise <= 0.0f)
				{
					enemyComp.poise = enemyComp.maxPoise;
					enemyComp.staggerTimer = STAGGER_DURATION;
					if (auto soundSystem = ecsWorld_.GetUpdateSystem<SoundSystem>())
					{
						soundSystem->PlaySE(SOUND_ID::SE_ENEMY_STAGGER);
					}
				}
				if (registry.HasComponent<PlayerStateComponent>(playerEntity_))
				{
					auto& playerState = registry.GetComponent<PlayerStateComponent>(playerEntity_);
					playerState.artsGauge = (std::min)(playerState.maxArtsGauge, playerState.artsGauge + 8.0f);
				}
				if (registry.HasComponent<TransformComponent>(playerEntity_))
				{
					const VECTOR playerPos = registry.GetComponent<TransformComponent>(playerEntity_).position;
					StatusSystem::ApplyKnockback(registry, enemy, playerPos, 115.0f, 0.20f);
				}
			}
		}

		if (isDefeated)
		{
			const bool isBossDefeated =
				(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);

			if (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS &&
				registry.HasComponent<TransformComponent>(enemy))
			{
				StatusSystem::SpawnMiniBossRewardOrb(
					registry,
					registry.GetComponent<TransformComponent>(enemy).position);
			}
			if (registry.HasComponent<StatusComponent>(enemy))
			{
				const int rewardExperience =
					registry.GetComponent<StatusComponent>(enemy).rewardExperience;
				StatusSystem::AddExperience(registry, playerEntity_, rewardExperience);
			}

			if (registry.HasComponent<HierarchyComponent>(enemy))
			{
				const auto children = registry.GetComponent<HierarchyComponent>(enemy).children;
				for (Entity child : children)
				{
					registry.DestroyEntity(child);
				}
			}
			registry.DestroyEntity(enemy);
			defeatedEnemyCount_++;

			if (auto soundSystem = ecsWorld_.GetUpdateSystem<SoundSystem>())
			{
				soundSystem->PlaySE(SOUND_ID::SE_ENEMY_DEATH);
			}

			// ボスを倒したらクリア（勝利リザルトへ遷移）
			if (isBossDefeated)
			{
				SceneManager::GetInstance().ChangeScene(
					std::make_shared<SceneResult>(SceneResult::RESULT_TYPE::VICTORY));
				return;
			}
		}
	}

#ifdef _DEBUG
	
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

	// 交戦状態に応じたBGM自動切り替え（ボス > 中ボス > 通常探索）
	if (auto soundSystem = ecsWorld_.GetUpdateSystem<SoundSystem>())
	{
		bool isBossEngaged = false;
		bool isMiniBossEngaged = false;
		auto activeEnemies = registry.GetEntitiesWith<EnemyComponent, StatusComponent>();
		for (Entity enemy : activeEnemies)
		{
			const auto& enemyComp = registry.GetComponent<EnemyComponent>(enemy);
			const auto& enemyStatus = registry.GetComponent<StatusComponent>(enemy);
			if (enemyStatus.currentHp <= 0 || !enemyComp.isPlayerDetected)
			{
				continue;
			}
			if (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS)
			{
				isBossEngaged = true;
				break;
			}
			if (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS)
			{
				isMiniBossEngaged = true;
			}
		}

		if (isBossEngaged)
		{
			soundSystem->PlayBGM(SOUND_ID::BGM_BOSS);
		}
		else if (isMiniBossEngaged)
		{
			soundSystem->PlayBGM(SOUND_ID::BGM_MINI_BOSS);
		}
		else
		{
			soundSystem->PlayBGM(SOUND_ID::BGM_STAGE);
		}

		// アーツ構え中・発動中は演出としてBGMをミュートする
		bool isUsingArts = false;
		if (registry.HasComponent<PlayerStateComponent>(playerEntity_))
		{
			const auto& pState = registry.GetComponent<PlayerStateComponent>(playerEntity_);
			if (pState.currentState != nullptr)
			{
				const auto stateId = pState.currentState->GetStateId();
				isUsingArts = (stateId == IPlayerState::STATE_ID::ARTS_PREP ||
					stateId == IPlayerState::STATE_ID::ARTS);
			}
		}
		soundSystem->SetBgmMuted(isUsingArts);
	}

	if (skyBoxEntity_ != NULL_ENTITY &&
		ecsWorld_.GetRegistry().HasComponent<ShaderComponent>(skyBoxEntity_))
	{
		auto& skyShader = ecsWorld_.GetRegistry().GetComponent<ShaderComponent>(skyBoxEntity_);
		CB_PixelSkyBox skyParam{};
		skyParam.front = GetCameraFrontVector();
		skyParam.fov = GetCameraFov();
		skyParam.aspect = static_cast<float>(Application::SCREEN_SIZE_X) /
			static_cast<float>(Application::SCREEN_SIZE_Y);
		skyParam.screenWidth = static_cast<float>(Application::SCREEN_SIZE_X);
		skyParam.screenHeight = static_cast<float>(Application::SCREEN_SIZE_Y);
		SetShaderPixelParameter(skyShader, skyParam);
	}
}

void SceneGame::Draw(void)
{
	stageManager_->DrawStage();

	ecsWorld_.Draw();

	stageManager_->DrawOverlay();
}

void SceneGame::Release(void)
{
	SetMouseDispFlag(true);

	if (stageManager_ != nullptr)
	{
		stageManager_->Release();
	}

	ecsWorld_.Release();
}