#include "../../Pch.h"
#include "EnemyAiSystem.h"
#include "EnemyState/EnemyActionFacade.h"
#include "EnemyState/IEnemyState.h"
#include "EnemyState/Normal/EnemyNormalIdleState.h"
#include "EnemyState/MiniBoss/EnemyBossIdleState.h"
#include "../Component/EnemyComponent.h"
#include "../Component/PlayerInputComponent.h"
#include "../Component/TransformComponent.h"
#include "../Component/VelocityComponent.h"
#include "../Component/CameraCullingComponent.h"

namespace
{
	// フレーム時間関連定数
	constexpr float FIXED_DELTA_TIME = 1.0f / 60.0f; // 1フレーム経過時間
}

void EnemyAiSystem::Update(EcsRegistry& registry)
{
	std::vector<Entity> players =
		registry.GetEntitiesWith<PlayerInputComponent, TransformComponent>(); // プレイヤー一覧
	if (players.empty())
	{
		return;
	}

	const VECTOR& playerPosition =
		registry.GetComponent<TransformComponent>(players[0]).position; // プレイヤー座標

	std::vector<Entity> enemies =
		registry.GetEntitiesWith<EnemyComponent, TransformComponent>(); // エネミー一覧

	constexpr float ACTIVE_RANGE_SQ = 500.0f * 500.0f;

	for (Entity enemyEntity : enemies)
	{
		if (registry.HasComponent<CameraCullingComponent>(enemyEntity) &&
			!registry.GetComponent<CameraCullingComponent>(enemyEntity).isInCameraView)
		{
			continue;
		}

		const EnemyComponent& enemyComp = registry.GetComponent<EnemyComponent>(enemyEntity);
		const VECTOR& enemyPos = registry.GetComponent<TransformComponent>(enemyEntity).position;
		const VECTOR diff = VSub(enemyPos, playerPosition);
		const float distanceSq = (diff.x * diff.x) + (diff.y * diff.y) + (diff.z * diff.z);

		if (!enemyComp.isPlayerDetected &&
			enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::NORMAL &&
			distanceSq > ACTIVE_RANGE_SQ)
		{
			continue;
		}

		UpdateSingleEnemyAi(registry, enemyEntity, playerPosition);
	}
}

void EnemyAiSystem::UpdateSingleEnemyAi(
	EcsRegistry& registry, Entity enemyEntity, const VECTOR& playerPosition)
{
	EnemyActionFacade action(registry, enemyEntity); // エネミー操作用Facade窓口

	if (action.CheckDead())
	{
		action.SetPlayerDetected(false);
		action.StopHorizontalMovement();
		return;
	}

	action.UpdateTimersAndInitializeHome(FIXED_DELTA_TIME);

	EnemyComponent& enemyComp = registry.GetComponent<EnemyComponent>(enemyEntity);

	// ノックバック中は減衰しながら吹き飛び、AIの移動上書きを止める
	if (enemyComp.knockbackTimer > 0.0f)
	{
		enemyComp.knockbackTimer -= FIXED_DELTA_TIME;
		if (registry.HasComponent<VelocityComponent>(enemyEntity))
		{
			VelocityComponent& vel = registry.GetComponent<VelocityComponent>(enemyEntity);
			if (enemyComp.knockbackTimer > 0.0f)
			{
				vel.velocity.x = enemyComp.knockbackVelocity.x;
				vel.velocity.z = enemyComp.knockbackVelocity.z;
				constexpr float KNOCKBACK_DAMPING = 0.85f;
				enemyComp.knockbackVelocity.x *= KNOCKBACK_DAMPING;
				enemyComp.knockbackVelocity.z *= KNOCKBACK_DAMPING;
			}
			else
			{
				enemyComp.knockbackTimer = 0.0f;
				enemyComp.knockbackVelocity = VGet(0.0f, 0.0f, 0.0f);
				vel.velocity.x = 0.0f;
				vel.velocity.z = 0.0f;
			}
		}
		action.SetWeaponActive(false, true);
		action.SetWeaponActive(false, false);
		return;
	}

	// 体勢崩し（致命受付）中は移動・攻撃を停止してダウン姿勢を維持する
	if (enemyComp.staggerTimer > 0.0f)
	{
		enemyComp.staggerTimer -= FIXED_DELTA_TIME;
		if (enemyComp.staggerTimer < 0.0f)
		{
			enemyComp.staggerTimer = 0.0f;
		}
		action.StopHorizontalMovement();
		action.SetWeaponActive(false, true);
		action.SetWeaponActive(false, false);
		return;
	}

	// 初回実行時は敵種別に応じた初期ステートを生成して開始する
	if (enemyComp.stateInstance == nullptr)
	{
		if (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS ||
			enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS)
		{
			enemyComp.stateInstance = std::make_shared<EnemyBossIdleState>();
		}
		else
		{
			enemyComp.stateInstance = std::make_shared<EnemyNormalIdleState>();
		}
		action.ChangeState(enemyComp.stateInstance->GetStateId());
		enemyComp.stateInstance->EnterState(action);
	}

	std::shared_ptr<IEnemyState> nextState =
		enemyComp.stateInstance->UpdateState(action, playerPosition, FIXED_DELTA_TIME);

	if (nextState != nullptr)
	{
		enemyComp.stateInstance->ExitState(action);
		enemyComp.stateInstance = nextState;
		action.ChangeState(enemyComp.stateInstance->GetStateId());
		enemyComp.stateInstance->EnterState(action);
	}
}

void EnemyAiSystem::DrawDebugVision(EcsRegistry& registry)
{
#ifdef _DEBUG
	std::vector<Entity> enemies =
		registry.GetEntitiesWith<EnemyComponent, TransformComponent>(); // エネミー一覧

	for (Entity enemyEntity : enemies)
	{
		EnemyActionFacade action(registry, enemyEntity);
		action.DrawDebugVisionRange();
	}
#endif // _DEBUG
}