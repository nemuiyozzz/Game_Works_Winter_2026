#include "../../../Pch.h"
#include "EnemyActionFacade.h"
#include "../../../Common/Quaternion.h"
#include "../../../Engine/Utility/UtilityMath.h"
#include "../../Component/TransformComponent.h"
#include "../../Component/VelocityComponent.h"
#include "../../Component/StatusComponent.h"
#include "../../Component/AnimationComponent.h"
#include "../../Component/WeaponInventoryComponent.h"
#include "../../Component/CollisionComponent.h"
#include "../../Component/DamageAreaComponent.h"
#include "../../Component/HierarchyComponent.h"
#include "../AnimationSystem.h"
#include "../EffectSystem.h"
#include <algorithm>
#include <cmath>

namespace
{
	// 遘ｻ蜍輔・霍晞屬蛻､螳夐未騾｣螳壽焚
	constexpr float HOME_ARRIVAL_DISTANCE_SQ = 25.0f; // 蛻晄悄菴咲ｽｮ縺ｸ蛻ｰ逹縺励◆縺ｨ縺ｿ縺ｪ縺吩ｺ御ｹ苓ｷ晞屬
	constexpr float DISTANCE_EPSILON = 0.0001f;       // 繧ｼ繝ｭ髯､邂鈴亟豁｢逕ｨ縺ｮ蠕ｮ蟆丞､
	constexpr float ROTATION_SMOOTHNESS = 0.15f;      // 謖ｯ繧雁髄縺榊屓霆｢縺ｮ陬憺俣菫よ焚

	// 繧｢繝九Γ繝ｼ繧ｷ繝ｧ繝ｳ逡ｪ蜿ｷ繝ｻ繝悶Ξ繝ｳ繝蛾未騾｣螳壽焚
	constexpr int ENEMY_ANIM_IDLE = 0;                // 蠕・ｩ溘い繝九Γ繝ｼ繧ｷ繝ｧ繝ｳ逡ｪ蜿ｷ
	constexpr int ENEMY_ANIM_MOVE = 1;                // 遘ｻ蜍輔い繝九Γ繝ｼ繧ｷ繝ｧ繝ｳ逡ｪ蜿ｷ
	constexpr int ENEMY_ANIM_ATTACK = 2;              // 謾ｻ謦・い繝九Γ繝ｼ繧ｷ繝ｧ繝ｳ逡ｪ蜿ｷ
	constexpr float BLEND_TIME_DEFAULT = 0.15f;       // 繧｢繝九Γ繝ｼ繧ｷ繝ｧ繝ｳ繝悶Ξ繝ｳ繝画凾髢・

	// 繝・ヰ繝・げ謠冗判髢｢騾｣螳壽焚
	constexpr int DEBUG_COLOR_CONE = 0xffff00;        // 譛ｪ逋ｺ隕区凾縺ｮ謇・ｽ｢隕夜㍽繧ｫ繝ｩ繝ｼ・磯ｻ・牡・・
	constexpr int DEBUG_COLOR_SPHERE = 0xff3333;      // 逋ｺ隕区凾縺ｮ逅・憾繧｢繧ｰ繝ｭ遽・峇繧ｫ繝ｩ繝ｼ・郁ｵ､濶ｲ・・
	constexpr int DEBUG_SPHERE_DIV_NUM = 12;          // 繝・ヰ繝・げ逅・・繝昴Μ繧ｴ繝ｳ蛻・牡謨ｰ
	constexpr float DEBUG_DRAW_HEIGHT_OFFSET = 20.0f; // 蝨ｰ髱｢縺ｫ蝓九∪繧峨↑縺・◆繧√・謠冗判Y繧ｪ繝輔そ繝・ヨ
}

EnemyActionFacade::EnemyActionFacade(EcsRegistry& registry, Entity enemyEntity)
	: registry_(registry)
	, enemyEntity_(enemyEntity)
{
}

void EnemyActionFacade::UpdateTimersAndInitializeHome(float deltaTime)
{
	EnemyComponent& enemyComp =
		registry_.GetComponent<EnemyComponent>(enemyEntity_); // 繧ｨ繝阪Α繝ｼ繧ｳ繝ｳ繝昴・繝阪Φ繝亥盾辣ｧ
	const TransformComponent& transform =
		registry_.GetComponent<TransformComponent>(enemyEntity_); // 繝医Λ繝ｳ繧ｹ繝輔か繝ｼ繝蜿ら・

	// StageBattle::Initialize 縺ｧ繝ｩ繝ｳ繝繝蠎ｧ讓吶′險ｭ螳壹＆繧後◆蠕後・蛻晏屓繝輔Ξ繝ｼ繝縺ｧ蛻晄悄菴咲ｽｮ繧定ｨ倬鹸縺吶ｋ
	if (!enemyComp.isHomeInitialized)
	{
		enemyComp.homePosition = transform.position;
		enemyComp.isHomeInitialized = true;
	}

	enemyComp.stateTimer += deltaTime;
	if (enemyComp.attackCooldownTimer > 0.0f)
	{
		enemyComp.attackCooldownTimer -= deltaTime;
	}
}

bool EnemyActionFacade::CheckDead(void) const
{
	if (!registry_.HasComponent<StatusComponent>(enemyEntity_))
	{
		return false;
	}
	const StatusComponent& status =
		registry_.GetComponent<StatusComponent>(enemyEntity_); // 繧ｹ繝・・繧ｿ繧ｹ蜿ら・
	return (status.currentHp <= 0);
}

EnemyComponent::AI_STATE EnemyActionFacade::GetCurrentState(void) const
{
	return registry_.GetComponent<EnemyComponent>(enemyEntity_).currentState;
}

void EnemyActionFacade::ChangeState(EnemyComponent::AI_STATE nextState)
{
	EnemyComponent& enemyComp =
		registry_.GetComponent<EnemyComponent>(enemyEntity_); // 繧ｨ繝阪Α繝ｼ繧ｳ繝ｳ繝昴・繝阪Φ繝亥盾辣ｧ
	enemyComp.currentState = nextState;
	enemyComp.stateTimer = 0.0f;
}

float EnemyActionFacade::GetStateTimer(void) const
{
	return registry_.GetComponent<EnemyComponent>(enemyEntity_).stateTimer;
}

void EnemyActionFacade::SetPlayerDetected(bool isDetected)
{
	registry_.GetComponent<EnemyComponent>(enemyEntity_).isPlayerDetected = isDetected;
}

void EnemyActionFacade::SetAttackCooldown(float cooldownTime)
{
	registry_.GetComponent<EnemyComponent>(enemyEntity_).attackCooldownTimer = cooldownTime;
}

bool EnemyActionFacade::CheckPlayerInConeVision(const VECTOR& playerPosition) const
{
	const EnemyComponent& enemyComp =
		registry_.GetComponent<EnemyComponent>(enemyEntity_); // 繧ｨ繝阪Α繝ｼ繧ｳ繝ｳ繝昴・繝阪Φ繝亥盾辣ｧ
	const TransformComponent& transform =
		registry_.GetComponent<TransformComponent>(enemyEntity_); // 繝医Λ繝ｳ繧ｹ繝輔か繝ｼ繝蜿ら・

	VECTOR toPlayer = VSub(playerPosition, transform.position); // 繝励Ξ繧､繝､繝ｼ縺ｸ縺ｮ繝吶け繝医Ν
	float distanceSq = VDot(toPlayer, toPlayer); // 3谺｡蜈・ｺ御ｹ苓ｷ晞屬
	float maxSightDistSq = enemyComp.sightDistance * enemyComp.sightDistance; // 邏｢謨ｵ霍晞屬莠御ｹ・

	if (distanceSq > maxSightDistSq || distanceSq <= DISTANCE_EPSILON)
	{
		return false;
	}

	float inverseDistance = 1.0f / std::sqrtf(distanceSq); // 豁｣隕丞喧逕ｨ縺ｮ騾・焚
	VECTOR toPlayerDir = VScale(toPlayer, inverseDistance); // 豁｣隕丞喧縺励◆譁ｹ蜷代・繧ｯ繝医Ν

	float forwardAngle = transform.rotationEuler.y - DX_PI_F; // 豁｣髱｢譁ｹ蜷代・隗貞ｺｦ
	VECTOR forwardDir = VGet(std::sinf(forwardAngle), 0.0f, std::cosf(forwardAngle)); // 豁｣髱｢繝吶け繝医Ν

	float dotProduct = VDot(forwardDir, toPlayerDir); // 蜀・ｩ搾ｼ医さ繧ｵ繧､繝ｳ蛟､・・
	float thresholdCos = std::cosf(
		UtilityMath::Deg2RadF(enemyComp.sightHalfAngle)); // 隕夜㍽隗偵・髢ｾ蛟､繧ｳ繧ｵ繧､繝ｳ

	return (dotProduct >= thresholdCos);
}

bool EnemyActionFacade::CheckPlayerInSphericalAggro(const VECTOR& playerPosition) const
{
	const EnemyComponent& enemyComp =
		registry_.GetComponent<EnemyComponent>(enemyEntity_); // 繧ｨ繝阪Α繝ｼ繧ｳ繝ｳ繝昴・繝阪Φ繝亥盾辣ｧ
	const TransformComponent& transform =
		registry_.GetComponent<TransformComponent>(enemyEntity_); // 繝医Λ繝ｳ繧ｹ繝輔か繝ｼ繝蜿ら・

	VECTOR diff = VSub(playerPosition, transform.position); // 3谺｡蜈・ｷｮ蛻・・繧ｯ繝医Ν
	float distanceSq = VDot(diff, diff); // 3谺｡蜈・ｺ御ｹ苓ｷ晞屬
	float aggroRadiusSq = enemyComp.aggroRadius * enemyComp.aggroRadius; // 繧｢繧ｰ繝ｭ蜊雁ｾ・・莠御ｹ・

	return (distanceSq <= aggroRadiusSq);
}

bool EnemyActionFacade::CheckInAttackRange(const VECTOR& playerPosition) const
{
	const EnemyComponent& enemyComp =
		registry_.GetComponent<EnemyComponent>(enemyEntity_); // 繧ｨ繝阪Α繝ｼ繧ｳ繝ｳ繝昴・繝阪Φ繝亥盾辣ｧ
	const TransformComponent& transform =
		registry_.GetComponent<TransformComponent>(enemyEntity_); // 繝医Λ繝ｳ繧ｹ繝輔か繝ｼ繝蜿ら・
	float diffX = playerPosition.x - transform.position.x; // X霆ｸ蟾ｮ蛻・
	float diffZ = playerPosition.z - transform.position.z; // Z霆ｸ蟾ｮ蛻・
	float distanceSq = (diffX * diffX) + (diffZ * diffZ);  // 豌ｴ蟷ｳ莠御ｹ苓ｷ晞屬
	float attackRangeSq = enemyComp.attackRange * enemyComp.attackRange; // 謾ｻ謦・ｷ晞屬莠御ｹ・

	return (distanceSq <= attackRangeSq);
}

bool EnemyActionFacade::CheckCanStartAttack(const VECTOR& playerPosition) const
{
	const EnemyComponent& enemyComp =
		registry_.GetComponent<EnemyComponent>(enemyEntity_); // 繧ｨ繝阪Α繝ｼ繧ｳ繝ｳ繝昴・繝阪Φ繝亥盾辣ｧ
	if (enemyComp.attackCooldownTimer > 0.0f)
	{
		return false;
	}

	return CheckInAttackRange(playerPosition);
}

bool EnemyActionFacade::CheckArrivedAtHome(void) const
{
	const EnemyComponent& enemyComp =
		registry_.GetComponent<EnemyComponent>(enemyEntity_); // 繧ｨ繝阪Α繝ｼ繧ｳ繝ｳ繝昴・繝阪Φ繝亥盾辣ｧ
	const TransformComponent& transform =
		registry_.GetComponent<TransformComponent>(enemyEntity_); // 繝医Λ繝ｳ繧ｹ繝輔か繝ｼ繝蜿ら・

	float diffX = enemyComp.homePosition.x - transform.position.x; // 蟶ｰ驍Ч蟾ｮ蛻・
	float diffZ = enemyComp.homePosition.z - transform.position.z; // 蟶ｰ驍Щ蟾ｮ蛻・
	float distanceSq = (diffX * diffX) + (diffZ * diffZ);          // 蟶ｰ驍・ｺ御ｹ苓ｷ晞屬

	return (distanceSq <= HOME_ARRIVAL_DISTANCE_SQ);
}

void EnemyActionFacade::MoveTowardsPlayer(const VECTOR& playerPosition)
{
	MoveTowardsPosition(playerPosition);
}

void EnemyActionFacade::MoveTowardsHome(void)
{
	const EnemyComponent& enemyComp =
		registry_.GetComponent<EnemyComponent>(enemyEntity_); // 繧ｨ繝阪Α繝ｼ繧ｳ繝ｳ繝昴・繝阪Φ繝亥盾辣ｧ
	MoveTowardsPosition(enemyComp.homePosition);
}

void EnemyActionFacade::StopHorizontalMovement(void)
{
	if (!registry_.HasComponent<VelocityComponent>(enemyEntity_))
	{
		return;
	}

	VelocityComponent& velocity =
		registry_.GetComponent<VelocityComponent>(enemyEntity_); // 騾溷ｺｦ繧ｳ繝ｳ繝昴・繝阪Φ繝・
	velocity.velocity.x = 0.0f;
	velocity.velocity.z = 0.0f;
}

void EnemyActionFacade::DrawDebugVisionRange(void) const
{
#ifdef _DEBUG
	const EnemyComponent& enemyComp =
		registry_.GetComponent<EnemyComponent>(enemyEntity_); // 繧ｨ繝阪Α繝ｼ繧ｳ繝ｳ繝昴・繝阪Φ繝亥盾辣ｧ
	const TransformComponent& transform =
		registry_.GetComponent<TransformComponent>(enemyEntity_); // 繝医Λ繝ｳ繧ｹ繝輔か繝ｼ繝蜿ら・

	VECTOR originPos = transform.position; // 謠冗判蝓ｺ轤ｹ蠎ｧ讓・
	originPos.y += DEBUG_DRAW_HEIGHT_OFFSET;

	if (enemyComp.isPlayerDetected)
	{
		DrawSphere3D(
			originPos,
			enemyComp.aggroRadius,
			DEBUG_SPHERE_DIV_NUM,
			DEBUG_COLOR_SPHERE,
			DEBUG_COLOR_SPHERE,
			false);
	}
	else
	{
		float forwardAngle = transform.rotationEuler.y - DX_PI_F; // 豁｣髱｢隗貞ｺｦ
		float halfAngleRad = UtilityMath::Deg2RadF(enemyComp.sightHalfAngle); // 蜊願ｦ夜㍽隗・

		float leftAngle = forwardAngle - halfAngleRad;  // 蟾ｦ遶ｯ縺ｮ隕夜㍽隗・
		float rightAngle = forwardAngle + halfAngleRad; // 蜿ｳ遶ｯ縺ｮ隕夜㍽隗・

		VECTOR leftEdgePos = VGet(
			originPos.x + std::sinf(leftAngle) * enemyComp.sightDistance,
			originPos.y,
			originPos.z + std::cosf(leftAngle) * enemyComp.sightDistance); // 蟾ｦ遶ｯ蛻ｰ驕皮せ

		VECTOR rightEdgePos = VGet(
			originPos.x + std::sinf(rightAngle) * enemyComp.sightDistance,
			originPos.y,
			originPos.z + std::cosf(rightAngle) * enemyComp.sightDistance); // 蜿ｳ遶ｯ蛻ｰ驕皮せ

		VECTOR centerEdgePos = VGet(
			originPos.x + std::sinf(forwardAngle) * enemyComp.sightDistance,
			originPos.y,
			originPos.z + std::cosf(forwardAngle) * enemyComp.sightDistance); // 荳ｭ螟ｮ蛻ｰ驕皮せ

		DrawLine3D(originPos, leftEdgePos, DEBUG_COLOR_CONE);
		DrawLine3D(originPos, rightEdgePos, DEBUG_COLOR_CONE);
		DrawLine3D(leftEdgePos, centerEdgePos, DEBUG_COLOR_CONE);
		DrawLine3D(centerEdgePos, rightEdgePos, DEBUG_COLOR_CONE);
	}
#endif // _DEBUG
}

void EnemyActionFacade::MoveTowardsPosition(const VECTOR& targetPosition)
{
	const EnemyComponent& enemyComp =
		registry_.GetComponent<EnemyComponent>(enemyEntity_); // 繧ｨ繝阪Α繝ｼ繧ｳ繝ｳ繝昴・繝阪Φ繝亥盾辣ｧ
	TransformComponent& transform =
		registry_.GetComponent<TransformComponent>(enemyEntity_); // 繝医Λ繝ｳ繧ｹ繝輔か繝ｼ繝蜿ら・

	float diffX = targetPosition.x - transform.position.x; // X霆ｸ蟾ｮ蛻・
	float diffZ = targetPosition.z - transform.position.z; // Z霆ｸ蟾ｮ蛻・
	float horizontalDistSq = (diffX * diffX) + (diffZ * diffZ); // 豌ｴ蟷ｳ莠御ｹ苓ｷ晞屬

	if (horizontalDistSq <= DISTANCE_EPSILON)
	{
		StopHorizontalMovement();
		return;
	}

	float inverseDist = 1.0f / std::sqrtf(horizontalDistSq); // 豁｣隕丞喧逕ｨ騾・焚
	float dirX = diffX * inverseDist; // X譁ｹ蜷大腰菴肴・蛻・
	float dirZ = diffZ * inverseDist; // Z譁ｹ蜷大腰菴肴・蛻・

	if (registry_.HasComponent<VelocityComponent>(enemyEntity_))
	{
		VelocityComponent& velocity =
			registry_.GetComponent<VelocityComponent>(enemyEntity_); // 騾溷ｺｦ繧ｳ繝ｳ繝昴・繝阪Φ繝・
		velocity.velocity.x = dirX * enemyComp.moveSpeed;
		velocity.velocity.z = dirZ * enemyComp.moveSpeed;
	}

	float targetAngle = std::atan2f(dirX, dirZ) + DX_PI_F; // 逶ｮ讓兀霆ｸ隗貞ｺｦ
	float currentAngle = transform.rotationEuler.y;        // 迴ｾ蝨ｨ隗貞ｺｦ
	float diffAngle = targetAngle - currentAngle;          // 隗貞ｺｦ蟾ｮ蛻・
	float shortestAngle = std::atan2f(std::sinf(diffAngle), std::cosf(diffAngle)); // 譛遏ｭ蝗櫁ｻ｢隗・
	float newAngle = currentAngle + (shortestAngle * ROTATION_SMOOTHNESS); // 陬憺俣蠕瑚ｧ貞ｺｦ

	transform.rotationEuler = VGet(0.0f, newAngle, 0.0f);
	transform.rotation_ = Quaternion::CreateEuler(0.0f, newAngle, 0.0f);
}

void EnemyActionFacade::RotateSearch(float deltaTime, float angularSpeedRad)
{
	if (!registry_.HasComponent<TransformComponent>(enemyEntity_))
	{
		return;
	}

	TransformComponent& transform = registry_.GetComponent<TransformComponent>(enemyEntity_);
	float newAngle = transform.rotationEuler.y + (angularSpeedRad * deltaTime);

	// -PI縲弃I 縺ｮ遽・峇縺ｫ豁｣隕丞喧
	newAngle = std::atan2f(std::sinf(newAngle), std::cosf(newAngle));

	transform.rotationEuler = VGet(0.0f, newAngle, 0.0f);
	transform.rotation_ = Quaternion::CreateEuler(0.0f, newAngle, 0.0f);
}

void EnemyActionFacade::FaceTarget(const VECTOR& targetPosition)
{
	if (!registry_.HasComponent<TransformComponent>(enemyEntity_))
	{
		return;
	}

	TransformComponent& transform = registry_.GetComponent<TransformComponent>(enemyEntity_);
	float diffX = targetPosition.x - transform.position.x;
	float diffZ = targetPosition.z - transform.position.z;
	float distanceSq = (diffX * diffX) + (diffZ * diffZ);

	if (distanceSq <= DISTANCE_EPSILON)
	{
		return;
	}

	float inverseDistance = 1.0f / std::sqrtf(distanceSq);
	float dirX = diffX * inverseDistance;
	float dirZ = diffZ * inverseDistance;

	float targetAngle = std::atan2f(dirX, dirZ) + DX_PI_F;
	float currentAngle = transform.rotationEuler.y;
	float diffAngle = targetAngle - currentAngle;
	float shortestAngle = std::atan2f(std::sinf(diffAngle), std::cosf(diffAngle));
	float newAngle = currentAngle + (shortestAngle * ROTATION_SMOOTHNESS);

	transform.rotationEuler = VGet(0.0f, newAngle, 0.0f);
	transform.rotation_ = Quaternion::CreateEuler(0.0f, newAngle, 0.0f);
}

void EnemyActionFacade::PlayAnimation(
	EnemyComponent::ENEMY_ANIM animType, bool isLoop, float blendTime)
{
	if (!registry_.HasComponent<AnimationComponent>(enemyEntity_))
	{
		return;
	}

	AnimationSystem::Play(
		registry_, enemyEntity_, static_cast<int>(animType), isLoop, blendTime);
}

void EnemyActionFacade::PlayAnimationIfNotPlaying(
	EnemyComponent::ENEMY_ANIM animType, bool isLoop, float blendTime)
{
	if (!registry_.HasComponent<AnimationComponent>(enemyEntity_))
	{
		return;
	}

	if (!AnimationSystem::IsPlaying(registry_, enemyEntity_, static_cast<int>(animType)))
	{
		AnimationSystem::Play(
			registry_, enemyEntity_, static_cast<int>(animType), isLoop, blendTime);
	}
}

bool EnemyActionFacade::CheckAnimationEnded(void) const
{
	if (!registry_.HasComponent<AnimationComponent>(enemyEntity_))
	{
		return true;
	}

	return AnimationSystem::IsEnd(registry_, enemyEntity_);
}

void EnemyActionFacade::SetWeaponActive(bool isActive, bool isRightHand)
{
	if (!registry_.HasComponent<WeaponInventoryComponent>(enemyEntity_))
	{
		return;
	}

	const auto& inventory = registry_.GetComponent<WeaponInventoryComponent>(enemyEntity_);
	const Entity weaponEntity = isRightHand
		? inventory.rightSlots[inventory.activeRightIndex].weaponEntity
		: inventory.leftSlots[inventory.activeLeftIndex].weaponEntity;

	if (weaponEntity == NULL_ENTITY || !registry_.HasComponent<CollisionComponent>(weaponEntity))
	{
		return;
	}

	CollisionComponent& collision = registry_.GetComponent<CollisionComponent>(weaponEntity);
	for (auto& collider : collision.colliders)
	{
		if (collider != nullptr)
		{
			collider->SetActive(isActive);
		}
	}
}

float EnemyActionFacade::GetDistanceToPlayer(const VECTOR& playerPosition) const
{
	if (!registry_.HasComponent<TransformComponent>(enemyEntity_))
	{
		return 0.0f;
	}

	const VECTOR& pos = registry_.GetComponent<TransformComponent>(enemyEntity_).position;
	const float dx = playerPosition.x - pos.x;
	const float dz = playerPosition.z - pos.z;
	return std::sqrtf((dx * dx) + (dz * dz));
}

VECTOR EnemyActionFacade::GetForwardDirection(void) const
{
	if (!registry_.HasComponent<TransformComponent>(enemyEntity_))
	{
		return VGet(0.0f, 0.0f, 1.0f);
	}

	const float angle = registry_.GetComponent<TransformComponent>(enemyEntity_).rotationEuler.y - DX_PI_F;
	return UtilityMath::VNormalize(VGet(std::sinf(angle), 0.0f, std::cosf(angle)));
}

void EnemyActionFacade::MoveTowardsPlayerWithMultiplier(const VECTOR& playerPosition, float speedMultiplier)
{
	MoveTowardsPosition(playerPosition);

	if (registry_.HasComponent<VelocityComponent>(enemyEntity_))
	{
		VelocityComponent& vel = registry_.GetComponent<VelocityComponent>(enemyEntity_);
		vel.velocity.x *= speedMultiplier;
		vel.velocity.z *= speedMultiplier;
	}
}

void EnemyActionFacade::MoveForwardWithSpeed(float speed)
{
	if (!registry_.HasComponent<VelocityComponent>(enemyEntity_))
	{
		return;
	}

	const VECTOR forward = GetForwardDirection();
	VelocityComponent& vel = registry_.GetComponent<VelocityComponent>(enemyEntity_);
	vel.velocity.x = forward.x * speed;
	vel.velocity.z = forward.z * speed;
}

void EnemyActionFacade::SpawnBossAreaAttack(
	float forwardOffset, float radius, float damageMultiplier, float duration)
{
	if (!registry_.HasComponent<TransformComponent>(enemyEntity_))
	{
		return;
	}

	const VECTOR bossPos = registry_.GetComponent<TransformComponent>(enemyEntity_).position;
	const VECTOR forward = GetForwardDirection();
	const VECTOR attackCenter = VAdd(bossPos, VScale(forward, forwardOffset));

	int baseAttack = 25;
	if (registry_.HasComponent<StatusComponent>(enemyEntity_))
	{
		baseAttack = registry_.GetComponent<StatusComponent>(enemyEntity_).attackPower;
	}

	const int areaDamage = (std::max)(1, static_cast<int>(static_cast<float>(baseAttack) * damageMultiplier));

	Entity areaEntity = registry_.CreateEntity();
	TransformComponent areaTransform{};
	areaTransform.position = attackCenter;
	areaTransform.localPosition = attackCenter;
	registry_.AddComponent<TransformComponent>(areaEntity, areaTransform);

	DamageAreaComponent area{};
	area.areaMode = DamageAreaComponent::AREA_MODE::DAMAGE_INSIDE;
	area.targetTag = ColliderBase::TAG::PLAYER;
	area.ownerEntity = enemyEntity_;
	area.radius = radius;
	area.useCylinderXz = true;
	area.fixedDamage = areaDamage;
	area.damageInterval = 1.0f;
	area.isPermanent = false;
	area.isActive = true;
	area.activeTimer = duration;
	registry_.AddComponent<DamageAreaComponent>(areaEntity, area);
}

void EnemyActionFacade::PlaySe3D(SOUND_ID id, float radius)
{
	if (registry_.HasComponent<SoundComponent>(enemyEntity_))
	{
		RequestSoundPlay3D(registry_.GetComponent<SoundComponent>(enemyEntity_), id, radius);
	}
}

void EnemyActionFacade::UpdateTelekinesisRightWeapon(
	float progress, float maxRange, int motionType)
{
	if (!registry_.HasComponent<WeaponInventoryComponent>(enemyEntity_) ||
		!registry_.HasComponent<TransformComponent>(enemyEntity_))
	{
		return;
	}

	const auto& inventory = registry_.GetComponent<WeaponInventoryComponent>(enemyEntity_);
	const Entity weaponEntity = inventory.rightSlots[inventory.activeRightIndex].weaponEntity;
	if (weaponEntity == NULL_ENTITY || !registry_.HasComponent<TransformComponent>(weaponEntity))
	{
		return;
	}

	if (registry_.HasComponent<HierarchyComponent>(weaponEntity))
	{
		registry_.GetComponent<HierarchyComponent>(weaponEntity).parent = NULL_ENTITY;
	}

	const float t = std::clamp(progress, 0.0f, 1.0f);
	const float travelRatio = std::sinf(t * DX_PI_F);
	const auto& bossTransform = registry_.GetComponent<TransformComponent>(enemyEntity_);
	const VECTOR forward = GetForwardDirection();
	const VECTOR rightVec = VCross(VGet(0.0f, 1.0f, 0.0f), forward);

	constexpr float SWORD_FLIGHT_HEIGHT = 8.0f;
	VECTOR targetPos = VAdd(bossTransform.position, VGet(0.0f, SWORD_FLIGHT_HEIGHT, 0.0f));
	targetPos = VAdd(targetPos, VScale(forward, maxRange * travelRatio));

	const float forwardYaw = bossTransform.rotationEuler.y - DX_PI_F;
	const Quaternion pitchForward = Quaternion::CreateEuler(DX_PI_F * 0.5f, 0.0f, 0.0f);
	Quaternion finalRot{};

	if (motionType == 0 || motionType == 3)
	{
		// 3段階軌道：伸びる（0〜0.25）→ 伸びた状態で左右に振る（0.25〜0.75）→ 戻る（0.75〜1.0）
		const float dirSign = (motionType == 3) ? -1.0f : 1.0f;
		float extendRatio = 1.0f;
		float swingAngle = 0.0f;
		float lateralOffset = 0.0f;

		if (t < 0.25f)
		{
			extendRatio = t / 0.25f;
		}
		else if (t <= 0.75f)
		{
			const float sweep = (t - 0.25f) / 0.50f;
			const float sweepCentered = sweep - 0.5f;
			extendRatio = 1.0f;
			swingAngle = sweepCentered * DX_PI_F * 0.90f * dirSign;
			lateralOffset = std::sinf(sweepCentered * DX_PI_F) * 55.0f * dirSign;
		}
		else
		{
			extendRatio = 1.0f - ((t - 0.75f) / 0.25f);
		}

		targetPos = VAdd(bossTransform.position, VGet(0.0f, SWORD_FLIGHT_HEIGHT, 0.0f));
		targetPos = VAdd(targetPos, VScale(forward, maxRange * extendRatio));
		targetPos = VAdd(targetPos, VScale(rightVec, lateralOffset));

		finalRot = Quaternion::CreateEuler(0.0f, forwardYaw + swingAngle, 0.0f).Multiply(pitchForward);
	}
	else if (motionType == 4)
	{
		// 3段目フィニッシュ：伸びて上へ掲げる（0〜0.25）→ 上から下へ叩き斬る（0.25〜0.75）→ 戻る（0.75〜1.0）
		float extendRatio = 1.0f;
		float heightOffset = SWORD_FLIGHT_HEIGHT;
		float pitchAngle = DX_PI_F * 0.5f;

		if (t < 0.25f)
		{
			const float p = t / 0.25f;
			extendRatio = p;
			heightOffset = SWORD_FLIGHT_HEIGHT + (22.0f * p);
			pitchAngle = DX_PI_F * 0.15f;
		}
		else if (t <= 0.75f)
		{
			const float chop = (t - 0.25f) / 0.50f;
			const float smoothChop = chop * chop;
			extendRatio = 1.0f;
			heightOffset = (SWORD_FLIGHT_HEIGHT + 22.0f) - (26.0f * smoothChop);
			pitchAngle = (DX_PI_F * 0.15f) + (DX_PI_F * 0.65f * smoothChop);
		}
		else
		{
			const float p = 1.0f - ((t - 0.75f) / 0.25f);
			extendRatio = p;
			heightOffset = SWORD_FLIGHT_HEIGHT - (4.0f * p);
			pitchAngle = DX_PI_F * 0.5f;
		}

		targetPos = VAdd(bossTransform.position, VGet(0.0f, heightOffset, 0.0f));
		targetPos = VAdd(targetPos, VScale(forward, maxRange * extendRatio));
		finalRot = Quaternion::CreateEuler(0.0f, forwardYaw, 0.0f).Multiply(
			Quaternion::CreateEuler(pitchAngle, 0.0f, 0.0f));
	}
	else if (motionType == 1)
	{
		// 念動ドリル：剣先を正面へ向けたまま剣身軸で高速回転
		const Quaternion spinRoll = Quaternion::CreateEuler(0.0f, t * DX_PI_F * 8.0f, 0.0f);
		finalRot = Quaternion::CreateEuler(0.0f, forwardYaw, 0.0f).Multiply(pitchForward).Multiply(spinRoll);
	}
	else
	{
		// 念動投擲：剣先を真っ直ぐ正面へ向けて飛んで戻る
		finalRot = Quaternion::CreateEuler(0.0f, forwardYaw, 0.0f).Multiply(pitchForward);
	}

	auto& weaponTransform = registry_.GetComponent<TransformComponent>(weaponEntity);
	weaponTransform.position = targetPos;
	weaponTransform.localPosition = targetPos;
	weaponTransform.rotation_ = finalRot;
	weaponTransform.rotationEuler = finalRot.ConvertToEuler();
	weaponTransform.scale = bossTransform.scale;

	const MATRIX rotMat = finalRot.ConvertToMatrix();
	const VECTOR swordDir = VTransform(VGet(0.0f, 1.0f, 0.0f), rotMat);
	constexpr float SWORD_TRAIL_LENGTH = 22.0f;
	const VECTOR swordTipPos = VAdd(targetPos, VScale(swordDir, SWORD_TRAIL_LENGTH));
	EffectSystem::SpawnRedSwordTrail(targetPos, swordTipPos);
}

void EnemyActionFacade::ResetRightWeaponAttachment(void)
{
	if (!registry_.HasComponent<WeaponInventoryComponent>(enemyEntity_))
	{
		return;
	}

	const auto& inventory = registry_.GetComponent<WeaponInventoryComponent>(enemyEntity_);
	const Entity weaponEntity = inventory.rightSlots[inventory.activeRightIndex].weaponEntity;
	if (weaponEntity == NULL_ENTITY)
	{
		return;
	}

	if (registry_.HasComponent<HierarchyComponent>(weaponEntity))
	{
		registry_.GetComponent<HierarchyComponent>(weaponEntity).parent = enemyEntity_;
	}

	if (registry_.HasComponent<TransformComponent>(weaponEntity))
	{
		auto& weaponTransform = registry_.GetComponent<TransformComponent>(weaponEntity);
		weaponTransform.localPosition = VGet(0.0f, 0.0f, 0.0f);
		weaponTransform.rotationEuler = VGet(0.0f, 0.0f, 0.0f);
		weaponTransform.rotation_ = Quaternion::CreateEuler(0.0f, 0.0f, 0.0f);
		weaponTransform.scale = VGet(1.0f, 1.0f, 1.0f);
	}
}

bool EnemyActionFacade::CheckAndConsumeHalfHpTelekinesisTrigger(void)
{
	if (!registry_.HasComponent<EnemyComponent>(enemyEntity_) ||
		!registry_.HasComponent<StatusComponent>(enemyEntity_))
	{
		return false;
	}

	auto& enemyComp = registry_.GetComponent<EnemyComponent>(enemyEntity_);
	if (enemyComp.hasUsedHalfHpTelekinesis)
	{
		return false;
	}

	const auto& status = registry_.GetComponent<StatusComponent>(enemyEntity_);
	if (status.maxHp > 0 && status.currentHp <= (status.maxHp / 2))
	{
		enemyComp.hasUsedHalfHpTelekinesis = true;
		return true;
	}

	return false;
}
