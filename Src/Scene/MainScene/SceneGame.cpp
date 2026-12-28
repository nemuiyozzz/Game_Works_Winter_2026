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
#include "../../Ecs/Component/CameraComponent.h"
#include <algorithm>
#include "../Stage/StageLobby.h"
#include "../Stage/StageBattle.h"
#include "../Stage/StageTraining.h"
#include "SceneTitle.h"
#include "../Config/SceneAudioConfig.h"
#include "../Config/SceneDisplayConfig.h"
#include "../Config/SceneKeyConfig.h"
#include "../SceneManager.h"
#include "../../Engine/System/Config/ConfigManager.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "../../Ecs/Component/HierarchyComponent.h"
#include "../../Ecs/Component/ShaderComponent.h"
#include "../../Ecs/Component/AnimationComponent.h"
#include "../../Ecs/Component/VelocityComponent.h"
#include "../../Ecs/System/CollisionSystem.h"
#include "../../Ecs/System/StatusSystem.h"
#include "../../Ecs/System/SoundSystem.h"
#include "../../Ecs/System/EffectSystem.h"
#include "../../Ecs/System/AnimationSystem.h"
#include "../../Ecs/System/PlayerState/IPlayerState.h"
#include "../../Engine/Graphics/Shader/ShaderParameters.h"

namespace
{	
	// リソース・レシピキー名関連
	constexpr const wchar_t* KEY_MODEL_PLAYER = L"MODEL_PLAYER"; // プレイヤーモデル
	constexpr const wchar_t* RECIPE_PLAYER = L"Player";          // プレイヤーレシピ名
	constexpr const wchar_t* KEY_MODEL_ENEMY = L"MODEL_SAMPLE"; // エネミーモデル
	constexpr const wchar_t* KEY_MODEL_SWORD = L"MODEL_SWORD"; // 剣モデル

	// 1日経過・自動タイトル戻り関連
	constexpr float DAY_CYCLE_DURATION_SECONDS = 300.0f; // 1日（朝〜昼〜夕〜夜〜夜明け）の周期（秒）
	constexpr float INITIAL_TIME_OF_DAY = 0.35f;         // 開始時の時刻割合（昼前から開始）
	constexpr float RESULT_AUTO_RETURN_SECONDS = 8.2f;   // 敗北リザルト開始から自動ロビー戻りまでの秒数
	constexpr float VICTORY_AUTO_RETURN_SECONDS = 9.2f;  // 勝利リザルト開始から自動ロビー戻りまでの秒数
}

SceneGame::SceneGame(void)
	: playerEntity_(NULL_ENTITY)
	, cameraEntity_(NULL_ENTITY)
	, skyBoxEntity_(NULL_ENTITY)
	, defeatedEnemyCount_(0)
	, dayElapsedTime_(0.0f)
	, isBossDeathEffectPlayed_(false)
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
	ResourceManager::GetInstance().Load(L"MODEL_BOSS");
	ResourceManager::GetInstance().Load(L"MODEL_BOSS_SWORD");
	ResourceManager::GetInstance().Load(L"MODEL_BOSS_SHIELD");
	ResourceManager::GetInstance().Load(L"MODEL_BLSSING");
	ResourceManager::GetInstance().Load(L"MODEL_SPIRIT_SPRING");
	ResourceManager::GetInstance().Load(L"MODEL_ROUNDTABLE_HALL");
	ResourceManager::GetInstance().Load(L"MODEL_SEA");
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
	ResourceManager::GetInstance().Load(L"IMAGE_RESULT_VICTORY");
	ResourceManager::GetInstance().Load(L"IMAGE_RESULT_DEFEAT");
	ResourceManager::GetInstance().Load(L"IMAGES_HUD_FONT");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_0");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_1");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_2");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_3");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_4");
	ResourceManager::GetInstance().Load(L"IMAGE_WEAPON_ICON_5");
	ResourceManager::GetInstance().Load(L"IMAGE_MAP_FIELD");
	ResourceManager::GetInstance().Load(L"IMAGE_MAP_CASTLE");
	ResourceManager::GetInstance().Load(L"IMAGE_MAP_VILLAGE");
	ResourceManager::GetInstance().Load(L"IMAGE_MAP_PLAYER");
	ResourceManager::GetInstance().Load(L"IMAGE_MAP_BLESSING");
	ResourceManager::GetInstance().Load(L"IMAGE_MAP_SPIRIT_SPRING");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_0_KB");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_1_KB");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_2_KB");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_3_KB");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_4_KB");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_5_KB");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_6_KB");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_0_PAD");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_1_PAD");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_2_PAD");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_3_PAD");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_4_PAD");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_5_PAD");
	ResourceManager::GetInstance().Load(L"IMAGE_TUTORIAL_STEP_6_PAD");
	ResourceManager::GetInstance().Load(L"IMAGES_LOADING_BIRD");
	ResourceManager::GetInstance().Load(L"IMAGES_LOADING_GAUGE");
	ResourceManager::GetInstance().Load(L"IMAGE_PLAYER_SHADOW");
	ResourceManager::GetInstance().Load(L"IMAGE_HOOKSHOT");
	ResourceManager::GetInstance().Load(L"IMAGE_HOOKSHOT_HIT_POS");
	ResourceManager::GetInstance().Load(L"IMAGE_MENU_TAB_EQUIP");
	ResourceManager::GetInstance().Load(L"IMAGE_MENU_TAB_SYSTEM");

	ResourceManager::GetInstance().Load(L"VS_LAMBERT");
	ResourceManager::GetInstance().Load(L"PS_LAMBERT");
	ResourceManager::GetInstance().Load(L"PS_METAL");
	ResourceManager::GetInstance().Load(L"PS_SKY_DOME");
	ResourceManager::GetInstance().Load(L"PS_RAIN");
	ResourceManager::GetInstance().Load(L"PS_SPAWN_FOG");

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
	ResourceManager::GetInstance().Load(L"SE_EXP_GAIN");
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
	ResourceManager::GetInstance().Load(L"SE_HEAVY_SWORD");
	ResourceManager::GetInstance().Load(L"SE_MIND_SWORD");
	ResourceManager::GetInstance().Load(L"SE_BOSS_APPEAR");
	ResourceManager::GetInstance().Load(L"EFFECT_PILE_BUNKER");
	ResourceManager::GetInstance().Load(L"EFFECT_SITE_OF_GRACE");
	ResourceManager::GetInstance().Load(L"EFFECT_SOUL_CHEST");
	ResourceManager::GetInstance().Load(L"EFFECT_SPIRIT_SPRING");
	ResourceManager::GetInstance().Load(L"EFFECT_BLOOD_HIT");
	ResourceManager::GetInstance().Load(L"EFFECT_EXP_GAIN");
	ResourceManager::GetInstance().Load(L"EFFECT_BOSS_DEATH");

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
	stageManager_->SetupFirstStage(std::make_shared<StageLobby>(registry));
	ecsWorld_.UpdateForResult();

	if (auto soundSystem = ecsWorld_.GetUpdateSystem<SoundSystem>())
	{
		soundSystem->SetMasterVolumeBGM(ConfigManager::GetInstance().GetBgmVolume());
		soundSystem->SetMasterVolumeSE(ConfigManager::GetInstance().GetSeVolume());
		soundSystem->PlayBGM(SOUND_ID::BGM_STAGE);
	}
}

void SceneGame::Update(void)
{
	stageManager_->Update();

	if (stageManager_->GetStageChanging())
	{
		if (!stageManager_->IsLoadingScreenActive())
		{
			ecsWorld_.UpdateForResult(false);
		}
		return;
	}

	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();
	EcsRegistry& registry = ecsWorld_.GetRegistry();

	// どの攻撃手段・リザルト遷移中でも死亡アニメーション（スタン解除優先）と消滅を確実に進行させる
	UpdateEnemyDeathSequences(registry);

	if (UpdateInGameResultFlow(registry, deltaTime))
	{
		ecsWorld_.UpdateForResult();
		UpdateSkyDayCycle(deltaTime);
		return;
	}

	constexpr float ENEMY_HP_BAR_DISPLAY_TIME = 5.0f; // 被弾後の敵HPバー表示時間（秒）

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

			if (wasVulnerable)
			{
				if (auto soundSystem = ecsWorld_.GetUpdateSystem<SoundSystem>())
				{
					soundSystem->PlaySE(SOUND_ID::SE_SWORD_HIT);
				}
			}

			if (wasVulnerable && !isDefeated && enemyComp.staggerTimer <= 0.0f)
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

	if (playerEntity_ != NULL_ENTITY && registry.HasComponent<PlayerStateComponent>(playerEntity_))
	{
		auto& pState = registry.GetComponent<PlayerStateComponent>(playerEntity_);
		if (pState.isAudioConfigRequested)
		{
			pState.isAudioConfigRequested = false;
			SceneManager::GetInstance().PushScene(
				std::make_shared<SceneAudioConfig>(ecsWorld_.GetUpdateSystem<SoundSystem>()));
			return;
		}
		if (pState.isDisplayConfigRequested)
		{
			pState.isDisplayConfigRequested = false;
			SceneManager::GetInstance().PushScene(
				std::make_shared<SceneDisplayConfig>(ecsWorld_.GetUpdateSystem<SoundSystem>()));
			return;
		}
		if (pState.isKeyConfigRequested)
		{
			pState.isKeyConfigRequested = false;
			SceneManager::GetInstance().PushScene(
				std::make_shared<SceneKeyConfig>(ecsWorld_.GetUpdateSystem<SoundSystem>()));
			return;
		}
		if (!stageManager_->GetStageChanging())
		{
			if (pState.isSortieRequested)
			{
				stageManager_->ChangeStage(std::make_shared<StageBattle>(registry));
				return;
			}
			if (pState.isTutorialRequested)
			{
				stageManager_->ChangeStage(std::make_shared<StageTraining>(registry));
				return;
			}
			if (pState.isReturnToLobbyRequested)
			{
				stageManager_->ChangeStage(std::make_shared<StageLobby>(registry));
				return;
			}
		}
	}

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
			if (soundSystem->IsPlaying(SOUND_ID::SE_BOSS_APPEAR))
			{
				soundSystem->StopAllBGM();
			}
			else
			{
				soundSystem->PlayBGM(SOUND_ID::BGM_BOSS);
			}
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

	UpdateSkyDayCycle(deltaTime);
}

void SceneGame::UpdateSkyDayCycle(float deltaTime)
{
	dayElapsedTime_ += deltaTime;

	constexpr float TWO_PI = 6.28318530718f;
	const float timeOfDay = std::fmod(INITIAL_TIME_OF_DAY + (dayElapsedTime_ / DAY_CYCLE_DURATION_SECONDS), 1.0f);
	const float sunAngle = timeOfDay * TWO_PI;
	const float sunHeight = -std::cos(sunAngle);
	const float dayFactor = std::clamp((sunHeight + 0.15f) / 0.55f, 0.0f, 1.0f);
	const float twilightFactor = std::exp(-std::pow(sunHeight * 3.4f, 2.0f));
	const float dawnWeight = std::clamp(std::sin(sunAngle) * 0.5f + 0.5f, 0.0f, 1.0f);

	// 時間帯に合わせて3D空間フォグと空水平線の霧色を補間
	float fogR = 0.11f + (0.62f - 0.11f) * dayFactor;
	float fogG = 0.14f + (0.72f - 0.14f) * dayFactor;
	float fogB = 0.27f + (0.82f - 0.27f) * dayFactor;

	const float twR = 0.78f + (0.82f - 0.78f) * dawnWeight;
	const float twG = 0.38f + (0.55f - 0.38f) * dawnWeight;
	const float twB = 0.28f + (0.50f - 0.28f) * dawnWeight;

	fogR = fogR + (twR - fogR) * (twilightFactor * 0.7f);
	fogG = fogG + (twG - fogG) * (twilightFactor * 0.7f);
	fogB = fogB + (twB - fogB) * (twilightFactor * 0.7f);

	SetFogColor(
		static_cast<int>(fogR * 255.0f),
		static_cast<int>(fogG * 255.0f),
		static_cast<int>(fogB * 255.0f));

	if (skyBoxEntity_ != NULL_ENTITY &&
		ecsWorld_.GetRegistry().HasComponent<ShaderComponent>(skyBoxEntity_))
	{
		auto& skyShader = ecsWorld_.GetRegistry().GetComponent<ShaderComponent>(skyBoxEntity_);
		CB_PixelSkyBox skyParam{};
		skyParam.front = GetCameraFrontVector();
		skyParam.fov = GetCameraFov();
		skyParam.aspect = static_cast<float>(Application::SCREEN_SIZE_X) / static_cast<float>(Application::SCREEN_SIZE_Y);
		skyParam.screenWidth = static_cast<float>(Application::SCREEN_SIZE_X);
		skyParam.screenHeight = static_cast<float>(Application::SCREEN_SIZE_Y);
		skyParam.timeOfDay = timeOfDay;
		skyParam.fogColor = { fogR, fogG, fogB, 1.0f };
		SetShaderPixelParameter(skyShader, skyParam);
	}
}

bool SceneGame::UpdateInGameResultFlow(EcsRegistry& registry, float deltaTime)
{
	if (playerEntity_ == NULL_ENTITY || !registry.HasComponent<PlayerStateComponent>(playerEntity_))
	{
		return false;
	}

	auto& playerState = registry.GetComponent<PlayerStateComponent>(playerEntity_);

	if (playerState.resultState == PlayerStateComponent::RESULT_STATE::NONE)
	{
		return false;
	}

	playerState.resultElapsedTime += deltaTime;

	// 勝利時：ボスの死亡アニメーション終盤に死亡エフェクトを再生する
	if (playerState.resultState == PlayerStateComponent::RESULT_STATE::VICTORY &&
		!isBossDeathEffectPlayed_)
	{
		auto bosses = registry.GetEntitiesWith<EnemyComponent, TransformComponent, AnimationComponent>();
		for (Entity boss : bosses)
		{
			const auto& enemyComp = registry.GetComponent<EnemyComponent>(boss);
			if (enemyComp.enemyType != EnemyComponent::ENEMY_TYPE::BOSS)
			{
				continue;
			}
			const auto& animComp = registry.GetComponent<AnimationComponent>(boss);
			const int deathIdx = static_cast<int>(EnemyComponent::ENEMY_ANIM::DEATH);
			if (animComp.playType == deathIdx &&
				deathIdx >= 0 &&
				deathIdx < static_cast<int>(animComp.animations.size()))
			{
				const auto& animData = animComp.animations[deathIdx];
				constexpr float DEATH_EFFECT_TRIGGER_PROGRESS = 0.85f;
				if (animData.totalTime <= 0.0f ||
					animData.currentStep >= animData.totalTime * DEATH_EFFECT_TRIGGER_PROGRESS)
				{
					constexpr float BOSS_DEATH_EFFECT_OFFSET_Y = 2.0f;
					constexpr float BOSS_DEATH_EFFECT_SCALE = 15.0f;
					const VECTOR bossPos = registry.GetComponent<TransformComponent>(boss).position;
					const VECTOR effectPos = VAdd(bossPos, VGet(0.0f, BOSS_DEATH_EFFECT_OFFSET_Y, 0.0f));
					EffectSystem::PlayOneShotAtPosition(
						L"EFFECT_BOSS_DEATH",
						effectPos,
						VGet(BOSS_DEATH_EFFECT_SCALE, BOSS_DEATH_EFFECT_SCALE, BOSS_DEATH_EFFECT_SCALE),
						1.0f);
					isBossDeathEffectPlayed_ = true;
				}
			}
			break;
		}
	}

	if (auto soundSystem = ecsWorld_.GetUpdateSystem<SoundSystem>())
	{
		soundSystem->SetBgmMuted(true);
		soundSystem->Update(registry);
	}

	const float autoReturnSeconds =
		(playerState.resultState == PlayerStateComponent::RESULT_STATE::VICTORY)
		? VICTORY_AUTO_RETURN_SECONDS
		: RESULT_AUTO_RETURN_SECONDS;

	if (playerState.resultElapsedTime >= autoReturnSeconds &&
		!playerState.isResultTransitionStarted)
	{
		playerState.isResultTransitionStarted = true;
		stageManager_->ChangeStage(std::make_shared<StageLobby>(registry));
	}

	return true;
}

void SceneGame::UpdateEnemyDeathSequences(EcsRegistry& registry)
{
	constexpr float NORMAL_CORPSE_DESPAWN_DISTANCE = 280.0f;
	const VECTOR playerPos = (playerEntity_ != NULL_ENTITY && registry.HasComponent<TransformComponent>(playerEntity_))
		? registry.GetComponent<TransformComponent>(playerEntity_).position
		: VGet(0.0f, 0.0f, 0.0f);

	auto allEnemies = registry.GetEntitiesWith<EnemyComponent, StatusComponent>();
	for (Entity enemy : allEnemies)
	{
		const auto& enemyStatus = registry.GetComponent<StatusComponent>(enemy);
		if (enemyStatus.currentHp > 0)
		{
			continue;
		}

		auto& enemyComp = registry.GetComponent<EnemyComponent>(enemy);
		const bool isBossDefeated = (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
		const bool isMiniBossDefeated = (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS);

		if (enemyComp.isDeathSequenceStarted)
		{
			bool shouldDestroy = false;
			if (isBossDefeated)
			{
				const bool isAnimFinished = !registry.HasComponent<AnimationComponent>(enemy) ||
					AnimationSystem::IsEnd(registry, enemy);
				shouldDestroy = (isBossDeathEffectPlayed_ && isAnimFinished);
			}
			else if (isMiniBossDefeated)
			{
				shouldDestroy = !registry.HasComponent<AnimationComponent>(enemy) ||
					AnimationSystem::IsEnd(registry, enemy);
			}
			else if (registry.HasComponent<TransformComponent>(enemy))
			{
				const VECTOR diff = VSub(
					registry.GetComponent<TransformComponent>(enemy).position, playerPos);
				const float distSq = VDot(diff, diff);
				shouldDestroy = (distSq >= NORMAL_CORPSE_DESPAWN_DISTANCE * NORMAL_CORPSE_DESPAWN_DISTANCE);
			}

			if (shouldDestroy)
			{
				if (registry.HasComponent<HierarchyComponent>(enemy))
				{
					const auto children = registry.GetComponent<HierarchyComponent>(enemy).children;
					for (Entity child : children)
					{
						registry.DestroyEntity(child);
					}
				}
				registry.DestroyEntity(enemy);
			}
			continue;
		}

		// スタン中（AnimationSystem::Pause状態）やノックバック中に倒された場合も死亡アニメを最優先する
		enemyComp.isDeathSequenceStarted = true;
		enemyComp.staggerTimer = 0.0f;
		enemyComp.knockbackTimer = 0.0f;

		const VECTOR enemyPos = registry.HasComponent<TransformComponent>(enemy)
			? registry.GetComponent<TransformComponent>(enemy).position
			: VGet(0.0f, 0.0f, 0.0f);

		if (!enemyComp.isDeathRewardGranted && playerEntity_ != NULL_ENTITY)
		{
			if (isMiniBossDefeated && registry.HasComponent<TransformComponent>(enemy))
			{
				StatusSystem::SpawnMiniBossRewardOrb(registry, enemyPos);
			}
			StatusSystem::AddExperience(registry, playerEntity_, enemyStatus.rewardExperience);
			enemyComp.isDeathRewardGranted = true;
		}

		// 当たり判定（本体・武器など子エンティティ）と移動を止める
		if (registry.HasComponent<CollisionComponent>(enemy))
		{
			for (auto& col : registry.GetComponent<CollisionComponent>(enemy).colliders)
			{
				if (col != nullptr) { col->SetActive(false); }
			}
		}
		if (registry.HasComponent<HierarchyComponent>(enemy))
		{
			for (Entity child : registry.GetComponent<HierarchyComponent>(enemy).children)
			{
				if (registry.HasComponent<CollisionComponent>(child))
				{
					for (auto& col : registry.GetComponent<CollisionComponent>(child).colliders)
					{
						if (col != nullptr) { col->SetActive(false); }
					}
				}
			}
		}
		if (registry.HasComponent<VelocityComponent>(enemy))
		{
			auto& vel = registry.GetComponent<VelocityComponent>(enemy);
			vel.velocity = VGet(0.0f, 0.0f, 0.0f);
			vel.acceleration = VGet(0.0f, 0.0f, 0.0f);
		}

		if (registry.HasComponent<AnimationComponent>(enemy))
		{
			// スタン中の Pause() を必ず解除してから死亡アニメを再生する
			AnimationSystem::Resume(registry, enemy);
			const int deathAnimType = static_cast<int>(EnemyComponent::ENEMY_ANIM::DEATH);
			AnimationSystem::Play(registry, enemy, deathAnimType, false, isBossDefeated ? 0.25f : 0.15f);
			if (isBossDefeated)
			{
				auto& animComp = registry.GetComponent<AnimationComponent>(enemy);
				if (deathAnimType >= 0 && deathAnimType < static_cast<int>(animComp.animations.size()))
				{
					constexpr float BOSS_DEATH_ANIM_SPEED_SCALE = 0.45f;
					animComp.animations[deathAnimType].playSpeed *= BOSS_DEATH_ANIM_SPEED_SCALE;
				}
			}
		}

		defeatedEnemyCount_++;

		if (auto soundSystem = ecsWorld_.GetUpdateSystem<SoundSystem>())
		{
			soundSystem->PlaySE(SOUND_ID::SE_ENEMY_DEATH);
		}

		if (isBossDefeated)
		{
			isBossDeathEffectPlayed_ = false;
			StatusSystem::TriggerGameResult(registry, PlayerStateComponent::RESULT_STATE::VICTORY);
		}
	}
}

void SceneGame::Draw(void)
{
	// PushScene等でUpdateが停止している間も、SetDrawScreenリセット後に同じカメラ視点で3Dを描画する
	EcsRegistry& registry = ecsWorld_.GetRegistry();
	if (cameraEntity_ != NULL_ENTITY &&
		registry.HasComponent<TransformComponent>(cameraEntity_) &&
		registry.HasComponent<CameraComponent>(cameraEntity_))
	{
		const auto& camTransform = registry.GetComponent<TransformComponent>(cameraEntity_);
		const auto& cam = registry.GetComponent<CameraComponent>(cameraEntity_);
		const float cosH = std::cosf(cam.angleH);
		const float sinH = std::sinf(cam.angleH);
		const VECTOR camRight = VGet(cosH, 0.0f, sinH);
		const VECTOR camForwardHoriz = VGet(-sinH, 0.0f, cosH);
		const VECTOR aimWorldOffset = VAdd(
			VAdd(VScale(camRight, cam.currentAimOffset.x), VGet(0.0f, cam.currentAimOffset.y, 0.0f)),
			VScale(camForwardHoriz, cam.currentAimOffset.z));
		const VECTOR targetBase = cam.hasSmoothedState
			? cam.smoothedTargetPos
			: (registry.HasComponent<TransformComponent>(playerEntity_)
				? registry.GetComponent<TransformComponent>(playerEntity_).position
				: VGet(0.0f, 0.0f, 0.0f));
		const VECTOR lookAtPos = VAdd(VAdd(targetBase, cam.targetOffset), aimWorldOffset);

		SetupCamera_Perspective(cam.fov);
		SetCameraNearFar(cam.nearZ, cam.farZ);
		SetCameraPositionAndTarget_UpVecY(camTransform.position, lookAtPos);
	}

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