#include "../../Pch.h"
#include "DamageAreaSystem.h"
#include "StatusSystem.h"
#include "../Component/DamageAreaComponent.h"
#include "../Component/TransformComponent.h"
#include "../Component/CollisionComponent.h"
#include "../Component/StatusComponent.h"
#include "../Component/EnemyComponent.h"
#include "../Component/PlayerInputComponent.h"
#include "../Component/HierarchyComponent.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "../Component/PlayerStateComponent.h"
#include "../Component/SoundComponent.h"

namespace
{
	constexpr float ENEMY_HP_BAR_DISPLAY_TIME = 5.0f; // 敵被弾時の頭上HPバー表示秒数
	constexpr float SINGLE_HIT_LOCK_TIME = 999999.0f; // 単発ヒット時の再ヒット防止用待機時間
	constexpr float INSTANT_STAGGER_DURATION = 4.5f;  // アーツ即スタン時の体勢崩し秒数
}

bool DamageAreaSystem::HasTargetTag(EcsRegistry& registry, Entity targetEntity, ColliderBase::TAG targetTag) const
{
	if (!registry.HasComponent<CollisionComponent>(targetEntity))
	{
		return false;
	}

	const CollisionComponent& collision = registry.GetComponent<CollisionComponent>(targetEntity);
	for (const auto& collider : collision.colliders)
	{
		if (collider != nullptr && collider->GetCollisionTag() == targetTag)
		{
			return true;
		}
	}
	return false;
}

float DamageAreaSystem::CalcDistanceSq(const VECTOR& a, const VECTOR& b, bool useCylinderXz) const
{
	const float dx = a.x - b.x;
	const float dz = a.z - b.z;
	if (useCylinderXz)
	{
		return (dx * dx) + (dz * dz);
	}
	const float dy = a.y - b.y;
	return (dx * dx) + (dy * dy) + (dz * dz);
}

void DamageAreaSystem::UpdateHitCooldowns(DamageAreaComponent& area, float deltaTime) const
{
	for (auto it = area.hitCooldowns.begin(); it != area.hitCooldowns.end(); )
	{
		if (it->remainingTime > 0.0f)
		{
			it->remainingTime -= deltaTime;
		}

		// 継続ダメージ型なら0以下で再ヒット可能にするため削除
		if (area.damageInterval > 0.0f && it->remainingTime <= 0.0f)
		{
			it = area.hitCooldowns.erase(it);
		}
		else
		{
			++it;
		}
	}
}

bool DamageAreaSystem::IsCoolingDown(const DamageAreaComponent& area, Entity targetEntity) const
{
	return std::any_of(
		area.hitCooldowns.begin(),
		area.hitCooldowns.end(),
		[targetEntity](const DamageAreaComponent::HitCooldown& entry)
		{
			return entry.entity == targetEntity;
		});
}

void DamageAreaSystem::Update(EcsRegistry& registry)
{
	auto players = registry.GetEntitiesWith<PlayerStateComponent>();
	for (Entity p : players)
	{
		registry.GetComponent<PlayerStateComponent>(p).isInDamageArea = false;
	}

	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();

	auto areaEntities = registry.GetEntitiesWith<DamageAreaComponent, TransformComponent>();
	auto targetEntities = registry.GetEntitiesWith<TransformComponent, StatusComponent, CollisionComponent>();

	std::vector<Entity> expiredAreas;
	std::vector<Entity> defeatedEnemies;
	bool isPlayerDefeated = false;

	for (Entity areaEntity : areaEntities)
	{
		DamageAreaComponent& area = registry.GetComponent<DamageAreaComponent>(areaEntity);

		// 一時エリアの寿命更新
		if (!area.isPermanent)
		{
			area.activeTimer -= deltaTime;
			if (area.activeTimer <= 0.0f)
			{
				expiredAreas.push_back(areaEntity);
				continue;
			}
		}

		if (!area.isActive)
		{
			continue;
		}

		UpdateHitCooldowns(area, deltaTime);

		const VECTOR& areaPos = registry.GetComponent<TransformComponent>(areaEntity).position;
		const float radiusSq = area.radius * area.radius;

		for (Entity targetEntity : targetEntities)
		{
			if (targetEntity == area.ownerEntity)
			{
				continue;
			}

			if (!HasTargetTag(registry, targetEntity, area.targetTag))
			{
				continue;
			}

			const VECTOR& targetPos = registry.GetComponent<TransformComponent>(targetEntity).position;
			const float distSq = CalcDistanceSq(areaPos, targetPos, area.useCylinderXz);
			const bool isHit = (area.areaMode == DamageAreaComponent::AREA_MODE::DAMAGE_OUTSIDE)
				? (distSq > radiusSq) : (distSq <= radiusSq);

			if (!isHit)
			{
				continue;
			}

			if (area.areaMode == DamageAreaComponent::AREA_MODE::DAMAGE_OUTSIDE &&
				registry.HasComponent<PlayerStateComponent>(targetEntity))
			{
				registry.GetComponent<PlayerStateComponent>(targetEntity).isInDamageArea = true;
			}

			if (IsCoolingDown(area, targetEntity))
			{
				continue;
			}

			StatusComponent& targetStatus = registry.GetComponent<StatusComponent>(targetEntity);
			if (targetStatus.currentHp <= 0 ||
				(area.areaMode == DamageAreaComponent::AREA_MODE::DAMAGE_INSIDE && targetStatus.invincibleTimer > 0.0f))
			{
				continue;
			}

			// ダメージ計算と適用
			bool isDefeated = false;
			if (area.fixedDamage <= 0 &&
				area.ownerEntity != NULL_ENTITY &&
				registry.HasComponent<StatusComponent>(area.ownerEntity))
			{
				isDefeated = StatusSystem::ApplyDamage(registry, area.ownerEntity, targetEntity);
			}
			else
			{
				const int damage = (std::max)(1, area.fixedDamage - targetStatus.defensePower);
				targetStatus.currentHp = (std::max)(0, targetStatus.currentHp - damage);
				if (area.areaMode == DamageAreaComponent::AREA_MODE::DAMAGE_INSIDE)
				{
					targetStatus.invincibleTimer = targetStatus.invincibleDuration;
				}
				isDefeated = (targetStatus.currentHp <= 0);
			}

			// クールダウン登録
			const float nextInterval = (area.damageInterval > 0.0f) ? area.damageInterval : SINGLE_HIT_LOCK_TIME;
			area.hitCooldowns.push_back({ targetEntity, nextInterval });

			if (registry.HasComponent<EnemyComponent>(targetEntity))
			{
				EnemyComponent& enemyComp = registry.GetComponent<EnemyComponent>(targetEntity);
				enemyComp.hpBarDisplayTimer = ENEMY_HP_BAR_DISPLAY_TIME;

				if (area.causesInstantStagger && !isDefeated)
				{
					enemyComp.poise = enemyComp.maxPoise;
					enemyComp.staggerTimer = INSTANT_STAGGER_DURATION;
					if (area.ownerEntity != NULL_ENTITY &&
						registry.HasComponent<SoundComponent>(area.ownerEntity))
					{
						RequestSoundPlay(
							registry.GetComponent<SoundComponent>(area.ownerEntity),
							SOUND_ID::SE_ENEMY_STAGGER);
					}
				}

				if (isDefeated)
				{
					defeatedEnemies.push_back(targetEntity);
				}
			}
			else if (isDefeated && registry.HasComponent<PlayerInputComponent>(targetEntity))
			{
				isPlayerDefeated = true;
			}
		}
	}

	for (Entity entity : expiredAreas)
	{
		registry.DestroyEntity(entity);
	}
	bool isBossDefeated = false;
	for (Entity enemy : defeatedEnemies)
	{
		if (registry.HasComponent<EnemyComponent>(enemy))
		{
			const auto enemyType = registry.GetComponent<EnemyComponent>(enemy).enemyType;
			if (enemyType == EnemyComponent::ENEMY_TYPE::BOSS)
			{
				isBossDefeated = true;
			}
			else if (enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS &&
				registry.HasComponent<TransformComponent>(enemy))
			{
				StatusSystem::SpawnMiniBossRewardOrb(
					registry,
					registry.GetComponent<TransformComponent>(enemy).position);
			}
		}
		if (registry.HasComponent<StatusComponent>(enemy))
		{
			const int rewardExperience =
				registry.GetComponent<StatusComponent>(enemy).rewardExperience;
			auto players = registry.GetEntitiesWith<PlayerInputComponent, StatusComponent>();
			if (!players.empty())
			{
				StatusSystem::AddExperience(registry, players.front(), rewardExperience);
			}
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
	}

	if (isBossDefeated)
	{
		StatusSystem::TriggerGameResult(registry, PlayerStateComponent::RESULT_STATE::VICTORY);
	}
	else if (isPlayerDefeated)
	{
		auto players = registry.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent>();
		if (!players.empty() &&
			registry.GetComponent<PlayerStateComponent>(players.front()).isTutorialMode)
		{
			auto& state = registry.GetComponent<PlayerStateComponent>(players.front());
			state.tutorialStep = PlayerStateComponent::TUTORIAL_STEP::COMPLETED;
			state.isReturnToLobbyRequested = true;
		}
		else
		{
			StatusSystem::TriggerGameResult(registry, PlayerStateComponent::RESULT_STATE::DEFEAT);
		}
	}
}
