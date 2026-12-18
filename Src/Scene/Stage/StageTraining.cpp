#include "../../Pch.h"
#include "StageTraining.h"
#include "../../Application.h"
#include "../../Ecs/ActorFactory.h"
#include "../../Ecs/Component/TransformComponent.h"
#include "../../Ecs/Component/StatusComponent.h"
#include "../../Ecs/Component/CollisionComponent.h"
#include "../../Ecs/Component/DamageAreaComponent.h"
#include "../../Ecs/Component/PlayerInputComponent.h"
#include "../../Ecs/Component/PlayerStateComponent.h"
#include "../../Ecs/Component/EnemyComponent.h"
#include "../../Ecs/System/PlayerState/PlayerActions.h"
#include "../../Engine/Physics/Collider/ColliderModel.h"
#include "../../Engine/System/Time/TimeManager.h"
#include <algorithm>

namespace
{
	constexpr float INITIAL_TUTORIAL_ZONE_RADIUS = 320.0f; // 開始時の安全地帯半径
	constexpr float ZONE_RAPID_SHRINK_SPEED = 105.0f;      // 毎秒の急速収縮速度
	constexpr float ZONE_WALL_HEIGHT = 120.0f;             // 収縮境界リングの高さ
	constexpr float ENEMY_SPAWN_X = 0.0f;                  // チュートリアル敵の出現X
	constexpr float ENEMY_SPAWN_Z = 40.0f;                 // チュートリアル敵の出現Z
	constexpr float GROUND_RAY_TOP_Y = 500.0f;
	constexpr float GROUND_RAY_BOTTOM_Y = -200.0f;
}

StageTraining::StageTraining(EcsRegistry& registry)
	: StageBase(registry)
{
}

float StageTraining::SampleGroundY(float x, float z, float fallbackY) const
{
	float bestY = fallbackY;
	bool found = false;
	const VECTOR rayStart = VGet(x, GROUND_RAY_TOP_Y, z);
	const VECTOR rayEnd = VGet(x, GROUND_RAY_BOTTOM_Y, z);

	for (Entity stageEntity : stageEntities_)
	{
		if (!ecsRegistry_.HasComponent<CollisionComponent>(stageEntity))
		{
			continue;
		}
		const auto& colComp = ecsRegistry_.GetComponent<CollisionComponent>(stageEntity);
		for (const auto& col : colComp.colliders)
		{
			if (col == nullptr ||
				col->GetCollisionTag() != ColliderBase::TAG::STAGE ||
				col->GetShapeType() != ColliderBase::SHAPE::MODEL)
			{
				continue;
			}
			const auto* modelCol = static_cast<const ColliderModel*>(col.get());
			const int modelHandle = modelCol->GetModelHandle();
			if (modelHandle == -1)
			{
				continue;
			}
			const MV1_COLL_RESULT_POLY hit = MV1CollCheck_Line(modelHandle, -1, rayStart, rayEnd);
			if (hit.HitFlag != 0 && (!found || hit.HitPosition.y > bestY))
			{
				bestY = hit.HitPosition.y;
				found = true;
			}
		}
	}
	return bestY;
}

void StageTraining::Load(void)
{
	LoadStageDataFile(
		std::wstring(Application::PATH_CSV) + L"StageTraining.csv",
		std::wstring(Application::PATH_BINARY) + L"StageTraining.bin");
}

void StageTraining::Initialize(void)
{
	StageBase::Initialize();

	tutorialEnemyEntity_ = NULL_ENTITY;
	zoneDamageEntity_ = NULL_ENTITY;
	currentZoneRadius_ = INITIAL_TUTORIAL_ZONE_RADIUS;
	hasSpawnedEnemy_ = false;
	hasStartedZone_ = false;

	auto players = ecsRegistry_.GetEntitiesWith<PlayerInputComponent>();
	for (Entity playerEntity : players)
	{
		if (!ecsRegistry_.HasComponent<PlayerStateComponent>(playerEntity))
		{
			ecsRegistry_.AddComponent<PlayerStateComponent>(playerEntity, PlayerStateComponent{});
		}

		auto& state = ecsRegistry_.GetComponent<PlayerStateComponent>(playerEntity);
		state.isLobbyMode = false;
		state.isTouchingRoundtable = false;
		state.isSortieRequested = false;
		state.isTouchingTutorialDoor = false;
		state.isTutorialRequested = false;
		state.isTutorialMode = true;
		state.tutorialStep = PlayerStateComponent::TUTORIAL_STEP::MOVE;
		state.tutorialStepTimer = 0.0f;
		state.isReturnToLobbyRequested = false;
		state.stamina = state.maxStamina;
		state.resultState = PlayerStateComponent::RESULT_STATE::NONE;
		state.resultElapsedTime = 0.0f;
		state.isResultTransitionStarted = false;

		if (ecsRegistry_.HasComponent<StatusComponent>(playerEntity))
		{
			auto& status = ecsRegistry_.GetComponent<StatusComponent>(playerEntity);
			status.currentHp = status.maxHp;
		}

		PlayerActions action(ecsRegistry_, playerEntity);
		action.SetWeaponsVisible(true);
	}
}

void StageTraining::Update(void)
{
	auto players = ecsRegistry_.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent>();
	if (players.empty())
	{
		return;
	}

	const Entity playerEntity = players.front();
	auto& state = ecsRegistry_.GetComponent<PlayerStateComponent>(playerEntity);
	if (!state.isTutorialMode)
	{
		return;
	}

	// アーツステップ中はすぐ発動できるようアーツゲージを満タンに保つ
	if (state.tutorialStep == PlayerStateComponent::TUTORIAL_STEP::ARTS)
	{
		state.artsGauge = state.maxArtsGauge;
	}

	// 敵撃破ステップに入ったら雑魚敵を1体出現させる
	if (state.tutorialStep == PlayerStateComponent::TUTORIAL_STEP::DEFEAT_ENEMY)
	{
		if (!hasSpawnedEnemy_)
		{
			hasSpawnedEnemy_ = true;
			tutorialEnemyEntity_ = ActorFactory::CreateActor(ecsRegistry_, L"Enemy");
			if (tutorialEnemyEntity_ != NULL_ENTITY &&
				ecsRegistry_.HasComponent<TransformComponent>(tutorialEnemyEntity_))
			{
				const float groundY = SampleGroundY(ENEMY_SPAWN_X, ENEMY_SPAWN_Z, 210.0f);
				auto& enemyTransform = ecsRegistry_.GetComponent<TransformComponent>(tutorialEnemyEntity_);
				enemyTransform.position = VGet(ENEMY_SPAWN_X, groundY + 2.0f, ENEMY_SPAWN_Z);
				enemyTransform.localPosition = enemyTransform.position;
				enemyTransform.previousPosition = enemyTransform.position;
			}
		}
		else
		{
			const bool isEnemyGoneOrDead =
				!ecsRegistry_.HasComponent<StatusComponent>(tutorialEnemyEntity_) ||
				ecsRegistry_.GetComponent<StatusComponent>(tutorialEnemyEntity_).currentHp <= 0;
			if (isEnemyGoneOrDead)
			{
				tutorialEnemyEntity_ = NULL_ENTITY;
				state.tutorialStep = PlayerStateComponent::TUTORIAL_STEP::DAMAGE_AREA_DEATH;
				state.tutorialStepTimer = 0.0f;
			}
		}
	}

	// 敵撃破後：ダメージエリアを開始し、急速に円を収縮させる
	if (state.tutorialStep == PlayerStateComponent::TUTORIAL_STEP::DAMAGE_AREA_DEATH)
	{
		if (!hasStartedZone_)
		{
			hasStartedZone_ = true;
			currentZoneRadius_ = INITIAL_TUTORIAL_ZONE_RADIUS;
			zoneDamageEntity_ = CreateStageEntity();

			TransformComponent zoneTransform{};
			zoneTransform.position = VGet(0.0f, 0.0f, 0.0f);
			zoneTransform.localPosition = zoneTransform.position;
			zoneTransform.previousPosition = zoneTransform.position;
			ecsRegistry_.AddComponent<TransformComponent>(zoneDamageEntity_, zoneTransform);

			DamageAreaComponent zoneDamage{};
			zoneDamage.areaMode = DamageAreaComponent::AREA_MODE::DAMAGE_OUTSIDE;
			zoneDamage.targetTag = ColliderBase::TAG::PLAYER;
			zoneDamage.ownerEntity = NULL_ENTITY;
			zoneDamage.radius = currentZoneRadius_;
			zoneDamage.useCylinderXz = true;
			zoneDamage.fixedDamage = 28;
			zoneDamage.damageInterval = 0.55f;
			zoneDamage.isPermanent = true;
			zoneDamage.isActive = true;
			ecsRegistry_.AddComponent<DamageAreaComponent>(zoneDamageEntity_, zoneDamage);
		}

		const float deltaTime = TimeManager::GetInstance().GetDeltaTime();
		currentZoneRadius_ = (std::max)(0.0f, currentZoneRadius_ - (ZONE_RAPID_SHRINK_SPEED * deltaTime));
		if (zoneDamageEntity_ != NULL_ENTITY &&
			ecsRegistry_.HasComponent<DamageAreaComponent>(zoneDamageEntity_))
		{
			ecsRegistry_.GetComponent<DamageAreaComponent>(zoneDamageEntity_).radius = currentZoneRadius_;
		}

		UpdateZoneShader(VGet(0.0f, 0.0f, 0.0f), currentZoneRadius_, GetColorF(0.25f, 0.45f, 0.95f, 1.0f));
	}
}

void StageTraining::Draw(void)
{
	if (hasStartedZone_ && currentZoneRadius_ > 1.0f)
	{
		constexpr int RING_SEGMENTS = 48;
		const unsigned int ringColor = GetColor(80, 175, 255);
		for (int i = 0; i < RING_SEGMENTS; ++i)
		{
			const float a0 = (DX_TWO_PI_F * static_cast<float>(i)) / static_cast<float>(RING_SEGMENTS);
			const float a1 = (DX_TWO_PI_F * static_cast<float>(i + 1)) / static_cast<float>(RING_SEGMENTS);
			const VECTOR p0 = VGet(std::cosf(a0) * currentZoneRadius_, ZONE_WALL_HEIGHT, std::sinf(a0) * currentZoneRadius_);
			const VECTOR p1 = VGet(std::cosf(a1) * currentZoneRadius_, ZONE_WALL_HEIGHT, std::sinf(a1) * currentZoneRadius_);
			DrawLine3D(p0, p1, ringColor);
		}
	}

#ifdef _DEBUG
	constexpr int TEXT_POSITION_X = 20;
	constexpr int TEXT_POSITION_Y = 220;
	constexpr int TEXT_COLOR = 0x00ffff;
	DrawString(TEXT_POSITION_X, TEXT_POSITION_Y, L"CURRENT STAGE : TRAINING (TUTORIAL)", TEXT_COLOR);
#endif
}

VECTOR StageTraining::GetPlayerSpawnPosition(void) const
{
	return stageData_.playerSpawnPosition;
}
