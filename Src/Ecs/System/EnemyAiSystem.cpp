#include "../../Pch.h"
#include "EnemyAiSystem.h"
#include "AnimationSystem.h"
#include "EffectSystem.h"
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
#include "../Component/ShaderComponent.h"
#include "../Component/ModelComponent.h"
#include "../../Engine/Graphics/Shader/ShaderParameters.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include <algorithm>

namespace
{
	// フレーム時間関連定数
	constexpr float FIXED_DELTA_TIME = 1.0f / 60.0f; // 1フレーム経過時間
	constexpr float STAGGER_PAUSE_PROGRESS = 0.55f;  // 体勢崩し中にDEATHアニメを止める進行割合
	constexpr float BOSS_STAGGER_PAUSE_PROGRESS = 0.80f; // 大ボスのダウンアニメを止める進行割合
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
		if (registry.HasComponent<EnemyComponent>(enemyEntity))
		{
			registry.GetComponent<EnemyComponent>(enemyEntity).staggerTimer = 0.0f;
		}
		AnimationSystem::Resume(registry, enemyEntity);
		action.ResetRightWeaponAttachment();
		action.SetPlayerDetected(false);
		action.StopHorizontalMovement();
		return;
	}

	action.UpdateTimersAndInitializeHome(FIXED_DELTA_TIME);

	EnemyComponent& enemyComp = registry.GetComponent<EnemyComponent>(enemyEntity);

	// 大ボスが城の上から落ちた／離れた場合はHPを保持したまま初期位置へ霧で再出現させる
	if (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS &&
		enemyComp.isHomeInitialized &&
		registry.HasComponent<TransformComponent>(enemyEntity))
	{
		constexpr float BOSS_CASTLE_RADIUS_SQ = 280.0f * 280.0f;
		constexpr float BOSS_FALL_DROP_Y = 45.0f;

		auto& bossTransform = registry.GetComponent<TransformComponent>(enemyEntity);
		const float dx = bossTransform.position.x - enemyComp.homePosition.x;
		const float dz = bossTransform.position.z - enemyComp.homePosition.z;
		const bool isOutOfCastleArea = ((dx * dx) + (dz * dz) > BOSS_CASTLE_RADIUS_SQ);
		const bool isFallenFromCastle = (bossTransform.position.y < enemyComp.homePosition.y - BOSS_FALL_DROP_Y);

		if (isOutOfCastleArea || isFallenFromCastle)
		{
			bossTransform.position = enemyComp.homePosition;
			bossTransform.localPosition = enemyComp.homePosition;
			bossTransform.previousPosition = enemyComp.homePosition;
			action.ResetRightWeaponAttachment();
			action.StopHorizontalMovement();
			if (registry.HasComponent<VelocityComponent>(enemyEntity))
			{
				registry.GetComponent<VelocityComponent>(enemyEntity).velocity.y = 0.0f;
			}

			enemyComp.isPlayerDetected = false;
			enemyComp.spawnEffectTimer = 0.0f;
			enemyComp.hasSpawnedMist = false;
			if (registry.HasComponent<ModelComponent>(enemyEntity))
			{
				const int modelHandle = registry.GetComponent<ModelComponent>(enemyEntity).modelHandle;
				if (modelHandle != -1)
				{
					MV1SetOpacityRate(modelHandle, 0.02f);
				}
			}
			if (registry.HasComponent<ShaderComponent>(enemyEntity))
			{
				registry.GetComponent<ShaderComponent>(enemyEntity).pixelShaderHandle =
					ResourceManager::GetInstance().GetHandleId(L"PS_SPAWN_FOG");
			}
			if (enemyComp.stateInstance != nullptr)
			{
				enemyComp.stateInstance->ExitState(action);
				enemyComp.stateInstance = std::make_shared<EnemyGrandBossIdleState>();
				action.ChangeState(enemyComp.stateInstance->GetStateId());
				enemyComp.stateInstance->EnterState(action);
			}
		}
	}

	// 黒紫の霧からの出現演出中は移動・攻撃を待機し、progress を更新する
	if (enemyComp.spawnEffectTimer < enemyComp.spawnEffectDuration)
	{
		if (!enemyComp.hasSpawnedMist)
		{
			enemyComp.hasSpawnedMist = true;

			if (registry.HasComponent<TransformComponent>(enemyEntity))
			{
				const VECTOR pos = registry.GetComponent<TransformComponent>(enemyEntity).position;
				const float mistRadius = (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::NORMAL) ? 18.0f : 32.0f;
				EffectSystem::SpawnPurpleMistBurst(pos, enemyComp.spawnEffectDuration, mistRadius);
			}
		}

		enemyComp.spawnEffectTimer += FIXED_DELTA_TIME;
		const float progress = (std::min)(1.0f, enemyComp.spawnEffectTimer / enemyComp.spawnEffectDuration);

		if (registry.HasComponent<ModelComponent>(enemyEntity))
		{
			const int modelHandle = registry.GetComponent<ModelComponent>(enemyEntity).modelHandle;
			if (modelHandle != -1)
			{
				const float opacityProgress = progress * progress;
				MV1SetOpacityRate(modelHandle, 0.02f + (0.98f * opacityProgress));
			}
		}

		if (registry.HasComponent<ShaderComponent>(enemyEntity))
		{
			auto& shader = registry.GetComponent<ShaderComponent>(enemyEntity);

			if (progress >= 1.0f)
			{
				shader.pixelShaderHandle = -1;
			}
			else
			{
				CB_PixelSpawnFog param{};
				param.progress = progress;
				param.time = enemyComp.spawnEffectTimer;
				param.edgeWidth = 0.28f;
				SetShaderPixelParameter(shader, param);
			}
		}

		action.StopHorizontalMovement();
		return;
	}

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
		action.ResetRightWeaponAttachment();
		action.SetWeaponActive(false, true);
		action.SetWeaponActive(false, false);

		const bool isGrandBoss = (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
		const int staggerAnimType = isGrandBoss
			? static_cast<int>(EnemyComponent::ENEMY_ANIM::BOSS_STAGGER)
			: static_cast<int>(EnemyComponent::ENEMY_ANIM::DEATH);

		if (AnimationSystem::GetPlayType(registry, enemyEntity) != staggerAnimType)
		{
			AnimationSystem::Resume(registry, enemyEntity);
			AnimationSystem::Play(registry, enemyEntity, staggerAnimType, false, STAGGER_ENTER_BLEND);
		}
		else
		{
			const float pauseProgress = isGrandBoss ? BOSS_STAGGER_PAUSE_PROGRESS : STAGGER_PAUSE_PROGRESS;
			const float totalTime = AnimationSystem::GetTotalPlayTime(registry, enemyEntity);
			const float playTime = AnimationSystem::GetPlayTime(registry, enemyEntity);

			if (totalTime > 0.0f && playTime >= totalTime * pauseProgress)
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
