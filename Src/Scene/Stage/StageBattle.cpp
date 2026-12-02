#include "../../Pch.h"
#include "StageBattle.h"
#include "../../Application.h"
#include "../../Ecs/Component/TransformComponent.h"
#include "../../Ecs/Component/EnemySpawnerComponent.h"
#include "../../Ecs/Component/DamageAreaComponent.h"
#include "../../Ecs/Component/ModelComponent.h"
#include "../../Ecs/Component/ShaderComponent.h"
#include "../../Ecs/Component/CollisionComponent.h"
#include "../../Ecs/Component/DebugGuiComponent.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/Physics/Collider/ColliderSphere.h"
#include "../../Engine/Graphics/Shader/ShaderParameters.h"
#include <algorithm>
#include <cmath>

namespace
{
	// 収縮ゾーン設定関連
	constexpr float INITIAL_ZONE_RADIUS = 3000.0f;         // 初期の安全地帯半径
	constexpr float MINIMUM_ZONE_RADIUS = 300.0f;          // 最終的に残す最小半径
	constexpr float ZONE_WAIT_TIME_SECONDS = 15.0f;        // 収縮開始までの猶予時間（秒）
	constexpr float ZONE_SHRINK_DURATION_SECONDS = 45.0f;  // 最小半径まで縮小しきる時間（秒）
	constexpr int ZONE_DAMAGE_AMOUNT = 5;                  // 安全地帯外での固定ダメージ量
	constexpr float ZONE_DAMAGE_INTERVAL_SECONDS = 1.0f;   // 継続ダメージの間隔（秒）

	// スポナー初期配置関連
	constexpr float ENEMY_SPAWNER_POSITION_X = 1000.0f;    // スポナーの初期X座標
	constexpr float ENEMY_SPAWNER_POSITION_Y = 250.0f;     // スポナーの初期Y座標
	constexpr float NORMAL_ENEMY_SPAWN_Z = -1000.0f;       // 雑魚敵スポナーのZ座標
	constexpr float MINI_BOSS_SPAWN_Z = -1200.0f;          // 中ボススポナーのZ座標
	constexpr float NORMAL_ENEMY_SPAWN_RADIUS = 70.0f;     // 雑魚敵の出現半径

	// 祝福配置関連
	constexpr float BLESSING_OFFSET_X = 200.0f;            // プレイヤー初期位置からのXオフセット
	constexpr float BLESSING_OFFSET_Z = -200.0f;           // プレイヤー初期位置からのZオフセット
	constexpr float BLESSING_TRIGGER_RADIUS = 120.0f;      // 祝福の接触判定半径

	// 画面表示関連
	constexpr int TIMER_TEXT_POSITION_X = 650;             // ゾーンタイマー表示X座標
	constexpr int TIMER_TEXT_POSITION_Y = 24;              // ゾーンタイマー表示Y座標
	constexpr unsigned int COLOR_WAIT_TEXT = 0xffffff;     // 待機中の文字色（白）
	constexpr unsigned int COLOR_SHRINK_TEXT = 0xff6666;   // 縮小中の文字色（赤系）
	constexpr unsigned int COLOR_COMPLETE_TEXT = 0x99ccff; // 縮小完了の文字色（水色）
	constexpr unsigned int COLOR_TEXT_SHADOW = 0x000000;   // 文字の影色（黒）
}

StageBattle::StageBattle(EcsRegistry& registry)
	: StageBase(registry)
	, currentZoneRadius_(INITIAL_ZONE_RADIUS)
	, zonePhaseTimer_(ZONE_WAIT_TIME_SECONDS)
	, zonePhase_(ZONE_PHASE::WAIT)
	, zoneDamageEntity_(NULL_ENTITY)
{
}

void StageBattle::Load(void)
{
	LoadStageDataFile(
		std::wstring(Application::PATH_CSV) + L"StageBattle.csv",
		std::wstring(Application::PATH_BINARY) + L"StageBattle.bin");
}

void StageBattle::Initialize(void)
{
	StageBase::Initialize();

	currentZoneRadius_ = INITIAL_ZONE_RADIUS;
	zonePhaseTimer_ = ZONE_WAIT_TIME_SECONDS;
	zonePhase_ = ZONE_PHASE::WAIT;

	// 安全地帯の外に出たプレイヤーへ継続ダメージを与えるエリアを生成
	zoneDamageEntity_ = CreateStageEntity();

	TransformComponent zoneTransform{};
	zoneTransform.position = VGet(0.0f, 0.0f, 0.0f);
	zoneTransform.localPosition = zoneTransform.position;
	zoneTransform.previousPosition = zoneTransform.position;
	ecsRegistry_.AddComponent<TransformComponent>(zoneDamageEntity_, zoneTransform);

	DamageAreaComponent zoneDamage{};
	zoneDamage.areaMode = DamageAreaComponent::AREA_MODE::DAMAGE_OUTSIDE;
	zoneDamage.targetTag = ColliderBase::TAG::PLAYER;
	zoneDamage.radius = currentZoneRadius_;
	zoneDamage.useCylinderXz = true;
	zoneDamage.fixedDamage = ZONE_DAMAGE_AMOUNT;
	zoneDamage.damageInterval = ZONE_DAMAGE_INTERVAL_SECONDS;
	zoneDamage.isPermanent = true;
#ifdef _DEBUG
	zoneDamage.isActive = false; // デバッグ時は収縮エリアダメージを無効化
#endif // _DEBUG
	ecsRegistry_.AddComponent<DamageAreaComponent>(zoneDamageEntity_, zoneDamage);

	Entity spawnerEntity = CreateStageEntity();

	TransformComponent spawnerTransform{};
	spawnerTransform.position = VGet(
		ENEMY_SPAWNER_POSITION_X, ENEMY_SPAWNER_POSITION_Y, NORMAL_ENEMY_SPAWN_Z);
	spawnerTransform.localPosition = spawnerTransform.position;
	spawnerTransform.previousPosition = spawnerTransform.position;
	ecsRegistry_.AddComponent<TransformComponent>(spawnerEntity, spawnerTransform);

	EnemySpawnerComponent spawner{};
	spawner.actorRecipeName = L"Enemy";
	spawner.spawnRadius = NORMAL_ENEMY_SPAWN_RADIUS;
	spawner.maxCount = 1;
	spawner.spawnInterval = 0.0f;
	spawner.isLoopSpawn = false;
	ecsRegistry_.AddComponent<EnemySpawnerComponent>(spawnerEntity, spawner);

#ifdef _DEBUG
	DebugGuiComponent spawnerGui{};
	spawnerGui.windowTitle = "EnemySpawner";
	spawnerGui.saveType = DEBUG_SAVE_TYPE::NONE;
	ecsRegistry_.AddComponent<DebugGuiComponent>(spawnerEntity, spawnerGui);
#endif

	// 中ボススポナーの配置
	Entity miniBossSpawnerEntity = CreateStageEntity();

	TransformComponent miniBossTransform{};
	miniBossTransform.position = VGet(
		ENEMY_SPAWNER_POSITION_X, ENEMY_SPAWNER_POSITION_Y, MINI_BOSS_SPAWN_Z);
	miniBossTransform.localPosition = miniBossTransform.position;
	miniBossTransform.previousPosition = miniBossTransform.position;
	ecsRegistry_.AddComponent<TransformComponent>(miniBossSpawnerEntity, miniBossTransform);

	EnemySpawnerComponent miniBossSpawner{};
	miniBossSpawner.actorRecipeName = L"MiniBoss";
	miniBossSpawner.spawnRadius = 0.0f;
	miniBossSpawner.maxCount = 1;
	miniBossSpawner.spawnInterval = 0.0f;
	miniBossSpawner.isLoopSpawn = false;
	ecsRegistry_.AddComponent<EnemySpawnerComponent>(miniBossSpawnerEntity, miniBossSpawner);

#ifdef _DEBUG
	DebugGuiComponent miniBossGui{};
	miniBossGui.windowTitle = "MiniBossSpawner";
	miniBossGui.saveType = DEBUG_SAVE_TYPE::NONE;
	ecsRegistry_.AddComponent<DebugGuiComponent>(miniBossSpawnerEntity, miniBossGui);
#endif

	// 祝福エンティティの配置（接触でHP回復＋F/Yでレベルアップメニュー）
	Entity blessingEntity = CreateStageEntity();

	TransformComponent blessingTransform{};
	blessingTransform.position = VAdd(
		stageData_.playerSpawnPosition,
		VGet(BLESSING_OFFSET_X, 0.0f, BLESSING_OFFSET_Z));
	blessingTransform.localPosition = blessingTransform.position;
	blessingTransform.previousPosition = blessingTransform.position;
	ecsRegistry_.AddComponent<TransformComponent>(blessingEntity, blessingTransform);

	ModelComponent blessingModel{};
	const int baseBlessingHandle =
		ResourceManager::GetInstance().Load(L"MODEL_BLSSING").GetHandleId();
	blessingModel.modelHandle =
		(baseBlessingHandle != -1) ? MV1DuplicateModel(baseBlessingHandle) : -1;
	BuildModelFrameInfos(blessingModel);
	ecsRegistry_.AddComponent<ModelComponent>(blessingEntity, blessingModel);

	ShaderComponent blessingShader{};
	blessingShader.vertexShaderHandle = -1;
	blessingShader.pixelShaderHandle = -1;
	CB_PixelLambert lambertParameter{};
	lambertParameter.diffuseColor = GetColorF(1.0f, 0.95f, 0.7f, 1.0f);
	lambertParameter.ambientColor = GetColorF(0.75f, 0.7f, 0.55f, 1.0f);
	lambertParameter.lightDirection = VNorm(VGet(1.0f, -1.0f, 1.0f));
	SetShaderPixelParameter(blessingShader, lambertParameter);
	ecsRegistry_.AddComponent<ShaderComponent>(blessingEntity, blessingShader);

	auto blessingSphere = std::make_shared<ColliderSphere>(
		ColliderBase::TAG::BLESSING,
		nullptr,
		VGet(0.0f, 0.0f, 0.0f),
		BLESSING_TRIGGER_RADIUS);
	blessingSphere->AddTargetTag(ColliderBase::TAG::PLAYER);
	blessingSphere->SetTrigger(false);

	CollisionComponent blessingCollision{};
	blessingCollision.colliders.push_back(blessingSphere);
	ecsRegistry_.AddComponent<CollisionComponent>(blessingEntity, blessingCollision);
}

void StageBattle::Update(void)
{
	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();
	UpdateZoneTimer(deltaTime);

	if (zoneDamageEntity_ != NULL_ENTITY &&
		ecsRegistry_.HasComponent<DamageAreaComponent>(zoneDamageEntity_))
	{
		ecsRegistry_.GetComponent<DamageAreaComponent>(zoneDamageEntity_).radius =
			currentZoneRadius_;
	}

	UpdateZoneShader(
		VGet(0.0f, 0.0f, 0.0f),
		currentZoneRadius_,
		GetColorF(0.0f, 0.2f, 1.0f, 0.6f));
}

void StageBattle::Draw(void)
{
	DrawZoneTimer();

#ifdef _DEBUG
	// デバッグ表示関連
	constexpr int TEXT_POSITION_X = 20;  // テキストのX座標
	constexpr int TEXT_POSITION_Y = 220; // テキストのY座標
	constexpr int TEXT_COLOR = 0xff4444; // テキストの色

	DrawString(TEXT_POSITION_X, TEXT_POSITION_Y, L"CURRENT STAGE : BATTLE", TEXT_COLOR);
#endif // _DEBUG
}

VECTOR StageBattle::GetPlayerSpawnPosition(void) const
{
	return stageData_.playerSpawnPosition;
}

void StageBattle::UpdateZoneTimer(float deltaTime)
{
	if (zonePhase_ == ZONE_PHASE::WAIT)
	{
		zonePhaseTimer_ -= deltaTime;
		if (zonePhaseTimer_ <= 0.0f)
		{
			zonePhase_ = ZONE_PHASE::SHRINK;
			zonePhaseTimer_ = ZONE_SHRINK_DURATION_SECONDS;
		}
		return;
	}

	if (zonePhase_ == ZONE_PHASE::SHRINK)
	{
		zonePhaseTimer_ = (std::max)(0.0f, zonePhaseTimer_ - deltaTime);

		float shrinkRatio = 1.0f; // 縮小の進行割合 (0.0〜1.0)
		if (ZONE_SHRINK_DURATION_SECONDS > 0.0f)
		{
			shrinkRatio = 1.0f - (zonePhaseTimer_ / ZONE_SHRINK_DURATION_SECONDS);
		}
		currentZoneRadius_ = INITIAL_ZONE_RADIUS -
			((INITIAL_ZONE_RADIUS - MINIMUM_ZONE_RADIUS) * shrinkRatio);

		if (zonePhaseTimer_ <= 0.0f)
		{
			zonePhase_ = ZONE_PHASE::COMPLETED;
			currentZoneRadius_ = MINIMUM_ZONE_RADIUS;
		}
	}
}

void StageBattle::DrawZoneTimer(void) const
{
	const int remainingSeconds = static_cast<int>(std::ceil(zonePhaseTimer_));

	if (zonePhase_ == ZONE_PHASE::WAIT)
	{
		DrawFormatString(
			TIMER_TEXT_POSITION_X + 1, TIMER_TEXT_POSITION_Y + 1,
			COLOR_TEXT_SHADOW, L"エリア縮小まで: %d 秒", remainingSeconds);
		DrawFormatString(
			TIMER_TEXT_POSITION_X, TIMER_TEXT_POSITION_Y,
			COLOR_WAIT_TEXT, L"エリア縮小まで: %d 秒", remainingSeconds);
		return;
	}

	if (zonePhase_ == ZONE_PHASE::SHRINK)
	{
		DrawFormatString(
			TIMER_TEXT_POSITION_X + 1, TIMER_TEXT_POSITION_Y + 1,
			COLOR_TEXT_SHADOW, L"エリア縮小中: 残り %d 秒", remainingSeconds);
		DrawFormatString(
			TIMER_TEXT_POSITION_X, TIMER_TEXT_POSITION_Y,
			COLOR_SHRINK_TEXT, L"エリア縮小中: 残り %d 秒", remainingSeconds);
		return;
	}

	DrawString(
		TIMER_TEXT_POSITION_X + 1, TIMER_TEXT_POSITION_Y + 1,
		L"エリア縮小完了", COLOR_TEXT_SHADOW);
	DrawString(
		TIMER_TEXT_POSITION_X, TIMER_TEXT_POSITION_Y,
		L"エリア縮小完了", COLOR_COMPLETE_TEXT);
}