#include "../../Pch.h"
#include "StageBattle.h"
#include "../../Application.h"
#include "../../Ecs/Component/TransformComponent.h"
#include "../../Ecs/Component/EnemySpawnerComponent.h"
#include "../../Ecs/Component/DamageAreaComponent.h"
#include "../../Ecs/Component/DebugGuiComponent.h"
#include "../../Ecs/Component/ModelComponent.h"
#include "../../Ecs/Component/ShaderComponent.h"
#include "../../Ecs/Component/CollisionComponent.h"
#include "../../Ecs/Component/EffectComponent.h"
#include "../../Ecs/Component/PlayerInputComponent.h"
#include "../../Ecs/Component/PlayerStateComponent.h"
#include "../../Ecs/System/PlayerState/PlayerActions.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/Graphics/Shader/ShaderParameters.h"
#include "../../Engine/Physics/Collider/ColliderModel.h"
#include "../../Engine/Physics/Collider/ColliderSphere.h"
#include "../../Common/Quaternion.h"
#include <algorithm>
#include <cmath>

namespace
{
	// 収縮ゾーン設定関連
	constexpr float INITIAL_ZONE_RADIUS = 3000.0f;         // 初期の安全地帯半径
	constexpr float MINIMUM_ZONE_RADIUS = 300.0f;          // 最終的に残す最小半径
	constexpr float ZONE_WAIT_TIME_SECONDS = 90.0f;        // 収縮開始までの猶予時間（秒）
	constexpr float ZONE_SHRINK_DURATION_SECONDS = 120.0f; // 最小半径まで縮小しきる時間（秒）
	constexpr int ZONE_DAMAGE_AMOUNT = 5;                  // 安全地帯外での固定ダメージ量
	constexpr float ZONE_DAMAGE_INTERVAL_SECONDS = 1.0f;   // 継続ダメージの間隔（秒）

	// スポナー初期配置関連
	constexpr float ENEMY_SPAWNER_FALLBACK_Y = 250.0f;     // レイキャスト失敗時のスポナーY座標
	constexpr float VILLAGE_ENEMY_SPAWN_RADIUS = 110.0f;   // 村の雑魚敵の出現半径
	constexpr int VILLAGE_ENEMY_MAX_COUNT = 5;             // 各村の雑魚敵の出現数
	constexpr int FIELD_ENEMY_MAX_COUNT = 4;               // フィールド拠点の雑魚敵の出現数
	constexpr float VILLAGE_MINI_BOSS_OFFSET_Z = -180.0f;  // 各村中心からの中ボスZオフセット
	constexpr float FIELD_ENEMY_SPAWN_RADIUS = 90.0f;      // フィールド雑魚の出現半径
	constexpr float SPAWNER_GROUND_OFFSET_Y = 2.0f;        // スポナー配置時の地面からの浮き
	constexpr float CASTLE_BOSS_POS_X = 0.0f;              // 城ボス配置X座標
	constexpr float CASTLE_BOSS_POS_Z = 0.0f;              // 城ボス配置Z座標
	constexpr float CASTLE_BOSS_FALLBACK_Y = 250.0f;       // 城ボスレイキャスト失敗時のY座標

	// 画面表示関連
	constexpr int TIMER_TEXT_POSITION_X = 650;             // ゾーンタイマー表示X座標
	constexpr int TIMER_TEXT_POSITION_Y = 24;              // ゾーンタイマー表示Y座標
	constexpr unsigned int COLOR_WAIT_TEXT = 0xffffff;     // 待機中の文字色（白）
	constexpr unsigned int COLOR_SHRINK_TEXT = 0xff6666;   // 縮小中の文字色（赤系）
	constexpr unsigned int COLOR_COMPLETE_TEXT = 0x99ccff; // 縮小完了の文字色（水色）
	constexpr unsigned int COLOR_TEXT_SHADOW = 0x000000;   // 文字の影色（黒）

	// マップ配置用の座標テーブル
	struct FieldPoint
	{
		float x;
		float z;
	};

	constexpr FieldPoint FIELD_BLESSING_POINTS[] = {
		{    0.0f,   350.0f },
		{  650.0f,   650.0f },
		{ -700.0f,   400.0f },
		{ 1400.0f,   200.0f },
		{ -500.0f, -1400.0f },
		{  250.0f,  -650.0f },
	};

	// 各村の中心座標（StageBattle.csv の MODEL_VILLAGE_GROUND に対応）
	constexpr FieldPoint VILLAGE_CENTERS[] = {
		{  1000.0f, -1000.0f },
		{ -1000.0f,  1000.0f },
		{ -1200.0f, -1000.0f },
	};

	// 中央の城の四方向に配置する霊脈座標（城の外周に配置）
	constexpr FieldPoint CASTLE_SPIRIT_SPRINGS[] = {
		{    0.0f,  420.0f }, // 北
		{    0.0f, -420.0f }, // 南
		{  420.0f,    0.0f }, // 東
		{ -420.0f,    0.0f }, // 西
	};

	constexpr FieldPoint FIELD_ENEMY_SPAWNER_POINTS[] = {
		{   400.0f,  -400.0f },
		{  -500.0f,  -500.0f },
		{   600.0f,   500.0f },
		{  -600.0f,   600.0f },
		{  1350.0f,   350.0f },
		{ -1350.0f,  -350.0f },
		{     0.0f,  1200.0f },
		{     0.0f, -1600.0f },
		{  1000.0f,   950.0f },
		{  -950.0f,   200.0f },
		{   800.0f, -1400.0f },
		// 村と村をつなぐ街道・中間エリアのスポナー
		{  -100.0f, -1050.0f },
		{   450.0f,  -950.0f },
		{  -650.0f,  -950.0f },
		{ -1100.0f,     0.0f },
		{ -1150.0f,   500.0f },
		{ -1100.0f,  -500.0f },
		{  1100.0f,  -350.0f },
		{   950.0f,   350.0f },
		{   450.0f,  1000.0f },
		{  -450.0f,  1050.0f },
	};
}

float StageBattle::SampleStageGroundY(
	EcsRegistry& registry, float x, float z, float fallbackY) const
{
	const VECTOR rayStart = VGet(x, 2000.0f, z);
	const VECTOR rayEnd = VGet(x, -1000.0f, z);
	float bestY = fallbackY;
	bool foundHit = false;

	auto entities = registry.GetEntitiesWith<CollisionComponent>();
	for (Entity entity : entities)
	{
		const auto& colComp = registry.GetComponent<CollisionComponent>(entity);
		for (const auto& collider : colComp.colliders)
		{
			if (collider == nullptr ||
				collider->GetCollisionTag() != ColliderBase::TAG::STAGE ||
				collider->GetShapeType() != ColliderBase::SHAPE::MODEL)
			{
				continue;
			}
			const auto* modelCol = static_cast<const ColliderModel*>(collider.get());
			const int modelHandle = modelCol->GetModelHandle();
			if (modelHandle == -1)
			{
				continue;
			}
			const MV1_COLL_RESULT_POLY hit =
				MV1CollCheck_Line(modelHandle, -1, rayStart, rayEnd);
			if (hit.HitFlag != 0 && (!foundHit || hit.HitPosition.y > bestY))
			{
				bestY = hit.HitPosition.y;
				foundHit = true;
			}
		}
	}
	return bestY;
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

	// ロビーモードを解除し、装備武器を再表示する
	auto players = ecsRegistry_.GetEntitiesWith<PlayerInputComponent>();
	for (Entity playerEntity : players)
	{
		if (!ecsRegistry_.HasComponent<PlayerStateComponent>(playerEntity))
		{
			continue;
		}
		auto& state = ecsRegistry_.GetComponent<PlayerStateComponent>(playerEntity);
		state.isLobbyMode = false;
		state.isTouchingRoundtable = false;
		state.isSortieRequested = false;
		state.isTouchingTutorialDoor = false;
		state.isTutorialRequested = false;
		state.isTutorialMode = false;
		state.isReturnToLobbyRequested = false;

		PlayerActions action(ecsRegistry_, playerEntity);
		action.SetWeaponsVisible(true);
	}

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
	zoneDamage.fixedDamage = 0;
#endif // _DEBUG
	ecsRegistry_.AddComponent<DamageAreaComponent>(zoneDamageEntity_, zoneDamage);

	// 各村（3拠点）に雑魚エネミースポナー（5体）と中ボススポナー（1体）を配置
	for (const FieldPoint& village : VILLAGE_CENTERS)
	{
		const float normalGroundY = SampleStageGroundY(
			ecsRegistry_, village.x, village.z, ENEMY_SPAWNER_FALLBACK_Y);
		Entity spawnerEntity = CreateStageEntity();

		TransformComponent spawnerTransform{};
		spawnerTransform.position = VGet(village.x, normalGroundY + SPAWNER_GROUND_OFFSET_Y, village.z);
		spawnerTransform.localPosition = spawnerTransform.position;
		spawnerTransform.previousPosition = spawnerTransform.position;
		ecsRegistry_.AddComponent<TransformComponent>(spawnerEntity, spawnerTransform);

		EnemySpawnerComponent spawner{};
		spawner.actorRecipeName = L"Enemy";
		spawner.spawnRadius = VILLAGE_ENEMY_SPAWN_RADIUS;
		spawner.maxCount = VILLAGE_ENEMY_MAX_COUNT;
		spawner.spawnInterval = 0.0f;
		spawner.isLoopSpawn = false;
		ecsRegistry_.AddComponent<EnemySpawnerComponent>(spawnerEntity, spawner);

		const float bossX = village.x;
		const float bossZ = village.z + VILLAGE_MINI_BOSS_OFFSET_Z;
		const float bossGroundY = SampleStageGroundY(
			ecsRegistry_, bossX, bossZ, ENEMY_SPAWNER_FALLBACK_Y);
		Entity miniBossSpawnerEntity = CreateStageEntity();

		TransformComponent miniBossTransform{};
		miniBossTransform.position = VGet(bossX, bossGroundY + SPAWNER_GROUND_OFFSET_Y, bossZ);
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
	}

	// マップ全体に祝福を配置（ImGui登録なし・地面高さ自動追従）
	for (const FieldPoint& point : FIELD_BLESSING_POINTS)
	{
		const float groundY = SampleStageGroundY(ecsRegistry_, point.x, point.z, 0.0f);
		Entity blessingEntity = CreateStageEntity();

		TransformComponent blessingTransform{};
		blessingTransform.position = VGet(point.x, groundY + 2.0f, point.z);
		blessingTransform.localPosition = blessingTransform.position;
		blessingTransform.previousPosition = blessingTransform.position;
		blessingTransform.rotation_ = Quaternion::CreateEuler(0.0f, 0.0f, 0.0f);
		blessingTransform.scale = VGet(0.1f, 0.1f, 0.1f);
		ecsRegistry_.AddComponent<TransformComponent>(blessingEntity, blessingTransform);

		Resource blessingRes = ResourceManager::GetInstance().Load(L"MODEL_BLSSING");
		if (blessingRes.GetHandleId() != -1)
		{
			const int modelHandle = MV1DuplicateModel(blessingRes.GetHandleId());
			if (modelHandle != -1)
			{
				ModelComponent modelComp{};
				modelComp.modelHandle = modelHandle;
				BuildModelFrameInfos(modelComp);
				ecsRegistry_.AddComponent<ModelComponent>(blessingEntity, modelComp);

				ShaderComponent shaderComp{};
				shaderComp.vertexShaderHandle = ResourceManager::GetInstance().GetHandleId(L"VS_LAMBERT");
				shaderComp.pixelShaderHandle = ResourceManager::GetInstance().GetHandleId(L"PS_LAMBERT");
				CB_PixelLambert lambertParam{};
				lambertParam.diffuseColor = GetColorF(1.0f, 1.0f, 1.0f, 1.0f);
				lambertParam.ambientColor = GetColorF(0.7f, 0.7f, 0.7f, 1.0f);
				lambertParam.lightDirection = VNorm(VGet(1.0f, -1.0f, 1.0f));
				SetShaderPixelParameter(shaderComp, lambertParam);
				ecsRegistry_.AddComponent<ShaderComponent>(blessingEntity, shaderComp);
			}
		}

		CollisionComponent colComp{};
		auto sphere = std::make_shared<ColliderSphere>(
			ColliderBase::TAG::BLESSING, nullptr, VGet(0.0f, 0.0f, 0.0f), 10.0f);
		sphere->SetTrigger(false);
		sphere->AddTargetTag(ColliderBase::TAG::PLAYER);
		colComp.colliders.push_back(sphere);

		// 祝福本体より大きい周囲敵検知用(BLESSING_SEAL)コライダー
		auto sealSphere = std::make_shared<ColliderSphere>(
			ColliderBase::TAG::BLESSING_SEAL, nullptr, VGet(0.0f, 0.0f, 0.0f), 45.0f);
		sealSphere->SetTrigger(false);
		sealSphere->AddTargetTag(ColliderBase::TAG::ENEMY);
		colComp.colliders.push_back(sealSphere);
		ecsRegistry_.AddComponent<CollisionComponent>(blessingEntity, colComp);

		EffectComponent graceEffect{};
		graceEffect.resourceKey = L"EFFECT_SITE_OF_GRACE";
		graceEffect.scale = VGet(5.0f, 5.0f, 5.0f);
		graceEffect.speed = 1.0f;
		graceEffect.isPlayRequested = true;
		graceEffect.isLoop = true;
		graceEffect.isFollow = true;
		ecsRegistry_.AddComponent<EffectComponent>(blessingEntity, graceEffect);
	}

	// マップ全体に雑魚エネミースポナーを配置（ImGui登録なし・地面高さ自動追従）
	for (const FieldPoint& point : FIELD_ENEMY_SPAWNER_POINTS)
	{
		const float groundY = SampleStageGroundY(ecsRegistry_, point.x, point.z, 50.0f);
		Entity fieldSpawner = CreateStageEntity();

		TransformComponent spawnerPos{};
		spawnerPos.position = VGet(point.x, groundY + SPAWNER_GROUND_OFFSET_Y, point.z);
		spawnerPos.localPosition = spawnerPos.position;
		spawnerPos.previousPosition = spawnerPos.position;
		ecsRegistry_.AddComponent<TransformComponent>(fieldSpawner, spawnerPos);

		EnemySpawnerComponent fieldEnemySpawner{};
		fieldEnemySpawner.actorRecipeName = L"Enemy";
		fieldEnemySpawner.spawnRadius = FIELD_ENEMY_SPAWN_RADIUS;
		fieldEnemySpawner.maxCount = FIELD_ENEMY_MAX_COUNT;
		fieldEnemySpawner.spawnInterval = 0.0f;
		fieldEnemySpawner.isLoopSpawn = false;
		ecsRegistry_.AddComponent<EnemySpawnerComponent>(fieldSpawner, fieldEnemySpawner);
	}

	// 城の上（原点付近）にボススポナーを配置（暫定で中ボスモデル・アニメを使用）
	const float castleGroundY = SampleStageGroundY(
		ecsRegistry_, CASTLE_BOSS_POS_X, CASTLE_BOSS_POS_Z, CASTLE_BOSS_FALLBACK_Y);

	Entity bossSpawnerEntity = CreateStageEntity();

	TransformComponent bossTransform{};
	bossTransform.position = VGet(
		CASTLE_BOSS_POS_X, castleGroundY + SPAWNER_GROUND_OFFSET_Y, CASTLE_BOSS_POS_Z);
	bossTransform.localPosition = bossTransform.position;
	bossTransform.previousPosition = bossTransform.position;
	ecsRegistry_.AddComponent<TransformComponent>(bossSpawnerEntity, bossTransform);

	EnemySpawnerComponent bossSpawner{};
	bossSpawner.actorRecipeName = L"Boss";
	bossSpawner.spawnRadius = 0.0f;
	bossSpawner.maxCount = 1;
	bossSpawner.spawnInterval = 0.0f;
	bossSpawner.isLoopSpawn = false;
	ecsRegistry_.AddComponent<EnemySpawnerComponent>(bossSpawnerEntity, bossSpawner);

	// 中央の城の四方向に霊脈（モデル＋青霧エフェクト＋跳躍判定）を配置
	for (const FieldPoint& point : CASTLE_SPIRIT_SPRINGS)
	{
		const float groundY = SampleStageGroundY(ecsRegistry_, point.x, point.z, 0.0f);
		Entity springEntity = CreateStageEntity();

		TransformComponent springTransform{};
		springTransform.position = VGet(point.x, groundY + 3.0f, point.z);
		springTransform.localPosition = springTransform.position;
		springTransform.previousPosition = springTransform.position;
		springTransform.rotation_ = Quaternion::CreateEuler(0.0f, 0.0f, 0.0f);
		springTransform.scale = VGet(3.0f, 3.0f, 3.0f);
		ecsRegistry_.AddComponent<TransformComponent>(springEntity, springTransform);

		Resource springRes = ResourceManager::GetInstance().Load(L"MODEL_SPIRIT_SPRING");
		if (springRes.GetHandleId() != -1)
		{
			const int modelHandle = MV1DuplicateModel(springRes.GetHandleId());
			if (modelHandle != -1)
			{
				ModelComponent modelComp{};
				modelComp.modelHandle = modelHandle;
				BuildModelFrameInfos(modelComp);
				ecsRegistry_.AddComponent<ModelComponent>(springEntity, modelComp);

				ShaderComponent shaderComp{};
				shaderComp.vertexShaderHandle = ResourceManager::GetInstance().GetHandleId(L"VS_LAMBERT");
				shaderComp.pixelShaderHandle = ResourceManager::GetInstance().GetHandleId(L"PS_LAMBERT");
				CB_PixelLambert lambertParam{};
				lambertParam.diffuseColor = GetColorF(1.0f, 1.0f, 1.0f, 1.0f);
				lambertParam.ambientColor = GetColorF(0.7f, 0.7f, 0.7f, 1.0f);
				lambertParam.lightDirection = VNorm(VGet(1.0f, -1.0f, 1.0f));
				SetShaderPixelParameter(shaderComp, lambertParam);
				ecsRegistry_.AddComponent<ShaderComponent>(springEntity, shaderComp);
			}
		}

		CollisionComponent colComp{};
		auto sphere = std::make_shared<ColliderSphere>(
			ColliderBase::TAG::SPIRIT_SPRING, nullptr, VGet(0.0f, 10.0f, 0.0f), 36.0f);
		sphere->SetTrigger(false);
		sphere->AddTargetTag(ColliderBase::TAG::PLAYER);
		colComp.colliders.push_back(sphere);
		ecsRegistry_.AddComponent<CollisionComponent>(springEntity, colComp);

		EffectComponent springEffect{};
		springEffect.resourceKey = L"EFFECT_SPIRIT_SPRING";
		springEffect.localOffset = VGet(0.0f, 5.0f, 0.0f);
		springEffect.scale = VGet(12.0f, 12.0f, 12.0f);
		springEffect.speed = 1.0f;
		springEffect.isPlayRequested = true;
		springEffect.isLoop = true;
		springEffect.isFollow = true;
		ecsRegistry_.AddComponent<EffectComponent>(springEntity, springEffect);
	}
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
			const int warnSe = ResourceManager::GetInstance().GetHandleId(L"SE_ZONE_SHRINK");
			if (warnSe != -1)
			{
				ChangeVolumeSoundMem(190, warnSe);
				PlaySoundMem(warnSe, DX_PLAYTYPE_BACK);
			}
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
