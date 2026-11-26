#include "../../Pch.h"
#include "StageBattle.h"
#include "../../Application.h"
#include "../../Ecs/Component/TransformComponent.h"
#include "../../Ecs/Component/EnemySpawnerComponent.h"
#include "../../Ecs/Component/DebugGuiComponent.h"

StageBattle::StageBattle(EcsRegistry& registry)
	: StageBase(registry)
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

	currentZoneRadius_ = 3000.0f;

	Entity spawnerEntity = CreateStageEntity();

	TransformComponent spawnerTransform{};
	spawnerTransform.position = VGet(1000.0f, 250.0f, -1000.0f);
	spawnerTransform.localPosition = spawnerTransform.position;
	spawnerTransform.previousPosition = spawnerTransform.position;
	ecsRegistry_.AddComponent<TransformComponent>(spawnerEntity, spawnerTransform);

	EnemySpawnerComponent spawner{};
	spawner.actorRecipeName = L"Enemy";
	spawner.spawnRadius = 70.0f;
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
}

void StageBattle::Update(void)
{
	constexpr float ZONE_SHRINK_SPEED = 2.0f; // 1フレームあたりの縮小量
	constexpr float MIN_ZONE_RADIUS = 300.0f; // 最終的に残す円の最小半径
	currentZoneRadius_ = (std::max)(MIN_ZONE_RADIUS, currentZoneRadius_ - ZONE_SHRINK_SPEED);

	UpdateZoneShader(
		VGet(0.0f, 0.0f, 0.0f),
		currentZoneRadius_,
		GetColorF(0.0f, 0.2f, 1.0f, 0.6f));
}

void StageBattle::Draw(void)
{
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