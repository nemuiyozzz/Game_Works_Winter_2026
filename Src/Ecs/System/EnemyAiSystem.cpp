#include "../../Pch.h"
#include "EnemyAiSystem.h"
#include "AnimationSystem.h"
#include "EnemyState/EnemyActionFacade.h"
#include "EnemyState/IEnemyState.h"
#include "EnemyState/Normal/EnemyNormalIdleState.h"
#include "EnemyState/MiniBoss/EnemyBossIdleState.h"
#include "EnemyState/Boss/EnemyGrandBossIdleState.h"
#include "../Component/EnemyComponent.h"
#include "../Component/PlayerInputComponent.h"
#include "../Component/TransformComponent.h"
#include "../Component/VelocityComponent.h"
#include "../Component/CameraCullingComponent.h"

namespace
{
	// フレーム時間関連定数
	constexpr float FIXED_DELTA_TIME = 1.0f / 60.0f; // 1フレーム経過時間
	constexpr float STAGGER_PAUSE_PROGRESS = 0.55f;  // 体勢崩し中にDEATHアニメを止める進行割合
	constexpr float STAGGER_RECOVER_BLEND = 0.25f;   // 体勢復帰時のアニメーションブレンド時間
	constexpr float STAGGER_ENTER_BLEND = 0.10f;     // 体勢崩し移行時のアニメーションブレンド時間
}

void EnemyAiSystem::Update(EcsRegistry& registry)
{
	std::vector<Entity> players =
		registry.GetEntitiesWith<PlayerInputComponent, TransformComponent>(); // 繝励Ξ繧､繝､繝ｼ荳隕ｧ
	if (players.empty())
	{
		return;
	}

	const VECTOR& playerPosition =
		registry.GetComponent<TransformComponent>(players[0]).position; // 繝励Ξ繧､繝､繝ｼ蠎ｧ讓・

	std::vector<Entity> enemies =
		registry.GetEntitiesWith<EnemyComponent, TransformComponent>(); // 繧ｨ繝阪Α繝ｼ荳隕ｧ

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
	EnemyActionFacade action(registry, enemyEntity); // 繧ｨ繝阪Α繝ｼ謫堺ｽ懃畑Facade遯灘哨

	if (action.CheckDead())
	{
		action.SetPlayerDetected(false);
		action.StopHorizontalMovement();
		return;
	}

	action.UpdateTimersAndInitializeHome(FIXED_DELTA_TIME);

	EnemyComponent& enemyComp = registry.GetComponent<EnemyComponent>(enemyEntity);

	// 繝弱ャ繧ｯ繝舌ャ繧ｯ荳ｭ縺ｯ貂幄｡ｰ縺励↑縺後ｉ蜷ｹ縺埼｣帙・縲、I縺ｮ遘ｻ蜍穂ｸ頑嶌縺阪ｒ豁｢繧√ｋ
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

	// 菴灘兇蟠ｩ縺暦ｼ郁・蜻ｽ蜿嶺ｻ假ｼ我ｸｭ縺ｯ遘ｻ蜍輔・謾ｻ謦・ｒ蛛懈ｭ｢縺励※繝繧ｦ繝ｳ蟋ｿ蜍｢繧堤ｶｭ謖√☆繧・
	if (enemyComp.staggerTimer > 0.0f)
	{
		enemyComp.staggerTimer -= FIXED_DELTA_TIME;
		action.StopHorizontalMovement();
		action.SetWeaponActive(false, true);
		action.SetWeaponActive(false, false);

		const bool isGrandBoss = (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
		const int staggerAnimType = isGrandBoss
			? static_cast<int>(EnemyComponent::ENEMY_ANIM::BOSS_STAGGER)
			: static_cast<int>(EnemyComponent::ENEMY_ANIM::DEATH);

		if (AnimationSystem::GetPlayType(registry, enemyEntity) != staggerAnimType)
		{
			AnimationSystem::Resume(registry, enemyEntity);
			AnimationSystem::Play(registry, enemyEntity, staggerAnimType, isGrandBoss, STAGGER_ENTER_BLEND);
		}
		else if (!isGrandBoss)
		{
			const float totalTime = AnimationSystem::GetTotalPlayTime(registry, enemyEntity);
			const float playTime = AnimationSystem::GetPlayTime(registry, enemyEntity);

			if (totalTime > 0.0f && playTime >= totalTime * STAGGER_PAUSE_PROGRESS)
			{
				AnimationSystem::Pause(registry, enemyEntity);
			}
		}

		if (enemyComp.staggerTimer <= 0.0f)
		{
			enemyComp.staggerTimer = 0.0f;
			AnimationSystem::Resume(registry, enemyEntity);
			action.PlayAnimation(EnemyComponent::ENEMY_ANIM::IDLE, true, STAGGER_RECOVER_BLEND);
		}
		return;
	}

	// 蛻晏屓螳溯｡梧凾縺ｯ謨ｵ遞ｮ蛻･縺ｫ蠢懊§縺溷・譛溘せ繝・・繝医ｒ逕滓・縺励※髢句ｧ九☆繧・
	if (enemyComp.stateInstance == nullptr)
	{
		if (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS)
		{
			enemyComp.stateInstance = std::make_shared<EnemyGrandBossIdleState>();
		}
		else if (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS)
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
		registry.GetEntitiesWith<EnemyComponent, TransformComponent>(); // 繧ｨ繝阪Α繝ｼ荳隕ｧ

	for (Entity enemyEntity : enemies)
	{
		EnemyActionFacade action(registry, enemyEntity);
		action.DrawDebugVisionRange();
	}
#endif // _DEBUG
}
