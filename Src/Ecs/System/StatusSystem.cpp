#include "../../Pch.h"
#include "StatusSystem.h"
#include "../Component/StatusComponent.h"
#include "../Component/PlayerStateComponent.h"
#include "../Component/EnemyComponent.h"
#include "../Component/TransformComponent.h"
#include "../Component/CollisionComponent.h"
#include "../Component/EffectComponent.h"
#include "../Component/RewardDropComponent.h"
#include "../Component/WeaponMasterComponent.h"
#include "../Component/WeaponInventoryComponent.h"
#include "../Component/WeaponComponent.h"
#include "../Component/SoundComponent.h"
#include "EffectSystem.h"
#include "AnimationSystem.h"
#include "PlayerControlSystem.h"
#include "../../Engine/Physics/Collider/ColliderSphere.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "../../Engine/Utility/UtilityMath.h"
#include <vector>
#include <random>
#include <algorithm>

namespace
{
	// ダメージ・レベルアップ計算関連
	constexpr int MIN_DAMAGE = 1;                  // 最低保証ダメージ
	constexpr float NEXT_EXP_MULTIPLIER = 1.15f;   // レベルアップ毎の必要経験値増加倍率
	constexpr int MAX_PLAYER_LEVEL = 15;           // プレイヤーのレベル上限
	constexpr int RESULT_SE_VOLUME = 215;          // リザルト効果音の再生音量
	constexpr float BLOOD_HIT_OFFSET_Y = 10.0f;    // 血しぶきエフェクトの胴体高さオフセット
	constexpr float BLOOD_HIT_SCALE = 10.0f;        // 血しぶきエフェクトの拡大率
	constexpr float EXP_GAIN_EFFECT_OFFSET_Y = 8.0f; // 経験値取得エフェクトの高さオフセット
	constexpr float EXP_GAIN_EFFECT_SCALE = 1.5f;    // 経験値取得エフェクトの拡大率
}

void StatusSystem::Update(EcsRegistry& registry)
{
	auto entities = registry.GetEntitiesWith<StatusComponent>();
	float deltaTime = TimeManager::GetInstance().GetDeltaTime();

	for (Entity entity : entities)
	{
		StatusComponent& status = registry.GetComponent<StatusComponent>(entity);

		if (status.invincibleTimer > 0.0f)
		{
			status.invincibleTimer -= deltaTime;
			if (status.invincibleTimer < 0.0f)
			{
				status.invincibleTimer = 0.0f;
			}
		}
	}
}

bool StatusSystem::ApplyDamage(
	EcsRegistry& registry, Entity attackerEntity, Entity targetEntity)
{
	if (!registry.HasComponent<StatusComponent>(attackerEntity) ||
		!registry.HasComponent<StatusComponent>(targetEntity))
	{
		return false;
	}

	StatusComponent& targetStatus = registry.GetComponent<StatusComponent>(targetEntity);

	// 無敵時間中、または既にHPが0の場合はダメージを与えない
	if (targetStatus.invincibleTimer > 0.0f || targetStatus.currentHp <= 0)
	{
		return false;
	}

	const StatusComponent& attackerStatus =
		registry.GetComponent<StatusComponent>(attackerEntity);

	float weaponMultiplier = 1.0f;
	if (registry.HasComponent<WeaponInventoryComponent>(attackerEntity))
	{
		const auto& inventory = registry.GetComponent<WeaponInventoryComponent>(attackerEntity);
		const bool useLeftHand = registry.HasComponent<PlayerStateComponent>(attackerEntity) &&
			registry.GetComponent<PlayerStateComponent>(attackerEntity).isLeftHandAttacking;
		const Entity weaponEntity = useLeftHand
			? inventory.leftSlots[inventory.activeLeftIndex].weaponEntity
			: inventory.rightSlots[inventory.activeRightIndex].weaponEntity;
		if (weaponEntity != NULL_ENTITY && registry.HasComponent<WeaponComponent>(weaponEntity))
		{
			weaponMultiplier = registry.GetComponent<WeaponComponent>(weaponEntity).attackMultiplier;
		}
	}

	const int scaledAttack = static_cast<int>(
		static_cast<float>(attackerStatus.attackPower) * weaponMultiplier);
	int damage = scaledAttack - targetStatus.defensePower;
	if (damage < MIN_DAMAGE)
	{
		damage = MIN_DAMAGE;
	}

	targetStatus.currentHp -= damage;
	targetStatus.invincibleTimer = targetStatus.invincibleDuration;

	if (registry.HasComponent<TransformComponent>(targetEntity))
	{
		const VECTOR targetPos = registry.GetComponent<TransformComponent>(targetEntity).position;
		const VECTOR hitPos = VAdd(targetPos, VGet(0.0f, BLOOD_HIT_OFFSET_Y, 0.0f));
		EffectSystem::PlayOneShotAtPosition(
			L"EFFECT_BLOOD_HIT", hitPos, VGet(BLOOD_HIT_SCALE, BLOOD_HIT_SCALE, BLOOD_HIT_SCALE), 1.0f);
	}

	if (targetStatus.currentHp <= 0)
	{
		targetStatus.currentHp = 0;
		return true;
	}

	return false;
}

void StatusSystem::AddExperience(
	EcsRegistry& registry, Entity targetEntity, int experienceAmount)
{
	if (!registry.HasComponent<StatusComponent>(targetEntity) || experienceAmount <= 0)
	{
		return;
	}

	// 経験値を加算するだけ（ここではレベルアップさせない）
	registry.GetComponent<StatusComponent>(targetEntity).currentExperience += experienceAmount;

	if (registry.HasComponent<TransformComponent>(targetEntity))
	{
		const VECTOR targetPos = registry.GetComponent<TransformComponent>(targetEntity).position;
		const VECTOR effectPos = VAdd(targetPos, VGet(0.0f, EXP_GAIN_EFFECT_OFFSET_Y, 0.0f));
		EffectSystem::PlayOneShotAtPosition(
			L"EFFECT_EXP_GAIN",
			effectPos,
			VGet(EXP_GAIN_EFFECT_SCALE, EXP_GAIN_EFFECT_SCALE, EXP_GAIN_EFFECT_SCALE),
			1.0f);
	}

	if (registry.HasComponent<SoundComponent>(targetEntity))
	{
		SoundRequest request{};
		request.soundId = SOUND_ID::SE_EXP_GAIN;
		request.is3D = false;
		registry.GetComponent<SoundComponent>(targetEntity).playRequests.push_back(request);
	}
}

bool StatusSystem::TryLevelUp(EcsRegistry& registry, Entity targetEntity)
{
	if (!registry.HasComponent<StatusComponent>(targetEntity))
	{
		return false;
	}

	StatusComponent& status = registry.GetComponent<StatusComponent>(targetEntity);

	// レベル上限に達していればレベルアップしない
	if (status.level >= MAX_PLAYER_LEVEL)
	{
		return false;
	}

	// 経験値が足りなければ失敗
	if (status.currentExperience < status.nextLevelExperience)
	{
		return false;
	}

	// 経験値を消費してレベルアップ
	status.currentExperience -= status.nextLevelExperience;
	status.level++;

	status.maxHp += status.growthHp;
	status.currentHp = status.maxHp;
	status.attackPower += status.growthAttack;
	status.defensePower += status.growthDefense;

	if (registry.HasComponent<PlayerStateComponent>(targetEntity))
	{
		constexpr float STAMINA_GROWTH_PER_LEVEL = 10.0f;
		PlayerStateComponent& playerState =
			registry.GetComponent<PlayerStateComponent>(targetEntity);
		playerState.maxStamina += STAMINA_GROWTH_PER_LEVEL;
		playerState.stamina = playerState.maxStamina;
	}

	// 次の必要経験値を増加
	status.nextLevelExperience = static_cast<int>(
		static_cast<float>(status.nextLevelExperience) * NEXT_EXP_MULTIPLIER);

	return true;
}

void StatusSystem::ApplyKnockback(
	EcsRegistry& registry,
	Entity targetEntity,
	const VECTOR& attackerPos,
	float force,
	float duration)
{
	if (!registry.HasComponent<EnemyComponent>(targetEntity) ||
		!registry.HasComponent<TransformComponent>(targetEntity))
	{
		return;
	}

	EnemyComponent& enemyComp = registry.GetComponent<EnemyComponent>(targetEntity);
	const VECTOR targetPos = registry.GetComponent<TransformComponent>(targetEntity).position;

	VECTOR pushDir = VSub(targetPos, attackerPos);
	pushDir.y = 0.0f;
	if (VSize(pushDir) <= 0.001f)
	{
		return;
	}
	pushDir = UtilityMath::VNormalize(pushDir);

	// 中ボス・大ボスは重量級のためノックバックを控えめにする
	const bool isHeavyBoss =
		(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS) ||
		(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
	const float actualForce = isHeavyBoss ? (force * 0.45f) : force;
	const float actualDuration = isHeavyBoss ? (duration * 0.65f) : duration;

	enemyComp.knockbackVelocity = VScale(pushDir, actualForce);
	enemyComp.knockbackTimer = actualDuration;
}

void StatusSystem::SpawnMiniBossRewardOrb(
	EcsRegistry& registry,
	const VECTOR& position)
{
	std::vector<int> pool;
	auto masters = registry.GetEntitiesWith<WeaponMasterComponent>();
	if (!masters.empty())
	{
		constexpr int PLAYER_REWARD_MAX_WEAPON_ID = 5; // プレイヤー報酬対象の最大武器ID
		const auto& weapons = registry.GetComponent<WeaponMasterComponent>(masters.front()).data.weapons;
		for (const auto& w : weapons)
		{
			if (w.id <= PLAYER_REWARD_MAX_WEAPON_ID)
			{
				pool.push_back(w.id);
			}
		}
	}
	if (pool.empty())
	{
		pool = { 0, 1, 2, 3, 4, 5 };
	}

	static std::mt19937 rng(std::random_device{}());
	std::shuffle(pool.begin(), pool.end(), rng);

	RewardDropComponent reward{};
	for (int i = 0; i < RewardDropComponent::CHOICE_COUNT; ++i)
	{
		reward.candidateWeaponIds[i] = pool[i % pool.size()];
	}

	Entity rewardEntity = registry.CreateEntity();

	TransformComponent transform{};
	transform.position = position;
	transform.localPosition = position;
	transform.previousPosition = position;
	registry.AddComponent<TransformComponent>(rewardEntity, transform);

	CollisionComponent colComp{};
	auto sphere = std::make_shared<ColliderSphere>(
		ColliderBase::TAG::REWARD, nullptr, VGet(0.0f, 4.0f, 0.0f), 18.0f);
	sphere->SetTrigger(false);
	sphere->AddTargetTag(ColliderBase::TAG::PLAYER);
	colComp.colliders.push_back(sphere);
	registry.AddComponent<CollisionComponent>(rewardEntity, colComp);

	EffectComponent effect{};
	effect.resourceKey = L"EFFECT_SOUL_CHEST";
	effect.scale = VGet(5.0f, 5.0f, 5.0f);
	effect.speed = 1.0f;
	effect.isPlayRequested = true;
	effect.isLoop = true;
	effect.isFollow = true;
	registry.AddComponent<EffectComponent>(rewardEntity, effect);

	registry.AddComponent<RewardDropComponent>(rewardEntity, reward);
}

void StatusSystem::TriggerGameResult(
	EcsRegistry& registry, PlayerStateComponent::RESULT_STATE resultState)
{
	if (resultState == PlayerStateComponent::RESULT_STATE::NONE)
	{
		return;
	}

	auto players = registry.GetEntitiesWith<PlayerStateComponent>();

	if (players.empty())
	{
		return;
	}

	auto& playerState = registry.GetComponent<PlayerStateComponent>(players.front());

	if (playerState.resultState != PlayerStateComponent::RESULT_STATE::NONE)
	{
		return;
	}

	playerState.resultState = resultState;
	playerState.resultElapsedTime = 0.0f;
	playerState.isResultTransitionStarted = false;
	playerState.isBlessingMenuOpen = false;
	playerState.isRewardMenuOpen = false;
	playerState.isInventoryOpen = false;
	playerState.isFullMapOpen = false;
	playerState.isTitleConfirmOpen = false;

	if (resultState == PlayerStateComponent::RESULT_STATE::DEFEAT)
	{
		AnimationSystem::Resume(registry, players.front());
		AnimationSystem::Play(
			registry,
			players.front(),
			static_cast<int>(PlayerControlSystem::PLAYER_ANIM::DEATH),
			false,
			0.12f);
	}

	const SOUND_ID resultSeId = (resultState == PlayerStateComponent::RESULT_STATE::VICTORY)
		? SOUND_ID::SE_VICTORY
		: SOUND_ID::SE_DEFEAT;

	if (registry.HasComponent<SoundComponent>(players.front()))
	{
		RequestSoundPlay(registry.GetComponent<SoundComponent>(players.front()), resultSeId);
		return;
	}

	const wchar_t* seKey = (resultState == PlayerStateComponent::RESULT_STATE::VICTORY)
		? L"SE_VICTORY"
		: L"SE_DEFEAT";
	const int seHandle = ResourceManager::GetInstance().GetHandleId(seKey);

	if (seHandle != -1)
	{
		ChangeVolumeSoundMem(RESULT_SE_VOLUME, seHandle);
		PlaySoundMem(seHandle, DX_PLAYTYPE_BACK);
	}
}