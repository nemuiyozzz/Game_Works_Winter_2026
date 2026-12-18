#include "../../Pch.h"
#include "StageLobby.h"
#include "../../Application.h"
#include "../../Ecs/Component/TransformComponent.h"
#include "../../Ecs/Component/CollisionComponent.h"
#include "../../Ecs/Component/PlayerInputComponent.h"
#include "../../Ecs/Component/PlayerStateComponent.h"
#include "../../Ecs/Component/StatusComponent.h"
#include "../../Ecs/System/PlayerState/PlayerActions.h"
#include "../../Engine/Physics/Collider/ColliderSphere.h"
#include "../../Common/Quaternion.h"
#include <cmath>

namespace
{
	// 円卓の出撃判定球パラメータ
	constexpr VECTOR ROUNDTABLE_CENTER = { 0.0f, 15.0f, 0.0f };
	constexpr float ROUNDTABLE_TRIGGER_RADIUS = 50.0f;

	// ロビー扉のチュートリアル遷移判定球パラメータ
	constexpr VECTOR TUTORIAL_DOOR_CENTER = { 0.0f, 15.0f, -110.0f };
	constexpr float TUTORIAL_DOOR_RADIUS = 55.0f;

	// ロビー広間の壁抜け防止クランプ半径
	constexpr float LOBBY_MOVABLE_RADIUS = 130.0f;
}

StageLobby::StageLobby(EcsRegistry& registry)
	: StageBase(registry)
{
}

void StageLobby::Load(void)
{
	LoadStageDataFile(
		std::wstring(Application::PATH_CSV) + L"StageLobby.csv",
		std::wstring(Application::PATH_BINARY) + L"StageLobby.bin");
}

void StageLobby::Initialize(void)
{
	StageBase::Initialize();

	// プレイヤーをロビーモード（武器非表示・攻撃不可）に設定
	auto players = ecsRegistry_.GetEntitiesWith<PlayerInputComponent>();
	for (Entity playerEntity : players)
	{
		if (!ecsRegistry_.HasComponent<PlayerStateComponent>(playerEntity))
		{
			ecsRegistry_.AddComponent<PlayerStateComponent>(playerEntity, PlayerStateComponent{});
		}

		auto& state = ecsRegistry_.GetComponent<PlayerStateComponent>(playerEntity);
		state.isLobbyMode = true;
		state.isTouchingRoundtable = false;
		state.isSortieRequested = false;
		state.isTouchingTutorialDoor = false;
		state.isTutorialRequested = false;
		state.isTutorialMode = false;
		state.isReturnToLobbyRequested = false;
		state.stamina = state.maxStamina;
		if (ecsRegistry_.HasComponent<StatusComponent>(playerEntity))
		{
			auto& status = ecsRegistry_.GetComponent<StatusComponent>(playerEntity);
			status.currentHp = status.maxHp;
		}

		PlayerActions action(ecsRegistry_, playerEntity);
		action.SetWeaponsVisible(false);
		action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, false);
		action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, false);
	}

	// 円卓に球の当たり判定（出撃ポイント）を配置
	Entity roundtableEntity = CreateStageEntity();

	TransformComponent rtTransform{};
	rtTransform.position = ROUNDTABLE_CENTER;
	rtTransform.localPosition = ROUNDTABLE_CENTER;
	rtTransform.previousPosition = ROUNDTABLE_CENTER;
	rtTransform.rotation_ = Quaternion::CreateEuler(0.0f, 0.0f, 0.0f);
	ecsRegistry_.AddComponent<TransformComponent>(roundtableEntity, rtTransform);

	CollisionComponent rtCol{};
	auto sphereCollider = std::make_shared<ColliderSphere>(
		ColliderBase::TAG::ROUNDTABLE, nullptr, VGet(0.0f, 0.0f, 0.0f), ROUNDTABLE_TRIGGER_RADIUS);
	sphereCollider->SetTrigger(false);
	sphereCollider->AddTargetTag(ColliderBase::TAG::PLAYER);
	rtCol.colliders.push_back(sphereCollider);
	ecsRegistry_.AddComponent<CollisionComponent>(roundtableEntity, rtCol);

	// ロビー扉にチュートリアル遷移用の当たり判定を配置
	Entity doorEntity = CreateStageEntity();

	TransformComponent doorTransform{};
	doorTransform.position = TUTORIAL_DOOR_CENTER;
	doorTransform.localPosition = TUTORIAL_DOOR_CENTER;
	doorTransform.previousPosition = TUTORIAL_DOOR_CENTER;
	doorTransform.rotation_ = Quaternion::CreateEuler(0.0f, 0.0f, 0.0f);
	ecsRegistry_.AddComponent<TransformComponent>(doorEntity, doorTransform);

	CollisionComponent doorCol{};
	auto doorSphere = std::make_shared<ColliderSphere>(
		ColliderBase::TAG::TUTORIAL_DOOR, nullptr, VGet(0.0f, 0.0f, 0.0f), TUTORIAL_DOOR_RADIUS);
	doorSphere->SetTrigger(false);
	doorSphere->AddTargetTag(ColliderBase::TAG::PLAYER);
	doorCol.colliders.push_back(doorSphere);
	ecsRegistry_.AddComponent<CollisionComponent>(doorEntity, doorCol);
}

void StageLobby::Update(void)
{
	// ロビー外周の壁抜け防止（回避等で壁を貫通しないようXZ移動範囲をクランプ）
	auto players = ecsRegistry_.GetEntitiesWith<PlayerInputComponent, TransformComponent>();
	for (Entity playerEntity : players)
	{
		auto& transform = ecsRegistry_.GetComponent<TransformComponent>(playerEntity);
		const float dx = transform.position.x - ROUNDTABLE_CENTER.x;
		const float dz = transform.position.z - ROUNDTABLE_CENTER.z;
		const float distSq = (dx * dx) + (dz * dz);
		if (distSq > (LOBBY_MOVABLE_RADIUS * LOBBY_MOVABLE_RADIUS) && distSq > 0.0001f)
		{
			const float dist = std::sqrtf(distSq);
			const float scale = LOBBY_MOVABLE_RADIUS / dist;
			transform.position.x = ROUNDTABLE_CENTER.x + (dx * scale);
			transform.position.z = ROUNDTABLE_CENTER.z + (dz * scale);
			transform.localPosition = transform.position;
		}
	}
}

void StageLobby::Draw(void)
{
#ifdef _DEBUG
	// デバッグ表示関連
	constexpr int TEXT_POSITION_X = 20;      // テキストのX座標
	constexpr int TEXT_POSITION_Y = 220;     // テキストのY座標
	constexpr int TEXT_COLOR = 0x00ff00;     // テキストの色（緑）

	DrawString(TEXT_POSITION_X, TEXT_POSITION_Y, L"CURRENT STAGE : LOBBY", TEXT_COLOR);

	auto players = ecsRegistry_.GetEntitiesWith<PlayerInputComponent, TransformComponent, PlayerStateComponent>();
	if (!players.empty())
	{
		const auto& tf = ecsRegistry_.GetComponent<TransformComponent>(players.front());
		const auto& st = ecsRegistry_.GetComponent<PlayerStateComponent>(players.front());
		const float dx = tf.position.x - ROUNDTABLE_CENTER.x;
		const float dz = tf.position.z - ROUNDTABLE_CENTER.z;
		const float distXZ = std::sqrtf((dx * dx) + (dz * dz));
		DrawFormatString(
			TEXT_POSITION_X, TEXT_POSITION_Y + 20, TEXT_COLOR,
			L"PlayerPos: (%.1f, %.1f, %.1f) DistXZ: %.1f",
			tf.position.x, tf.position.y, tf.position.z, distXZ);
		DrawFormatString(
			TEXT_POSITION_X, TEXT_POSITION_Y + 40, TEXT_COLOR,
			L"RoundtableHit: %d  DoorHit: %d",
			st.isTouchingRoundtable ? 1 : 0,
			st.isTouchingTutorialDoor ? 1 : 0);
	}
#endif // _DEBUG
}

VECTOR StageLobby::GetPlayerSpawnPosition(void) const
{
	return stageData_.playerSpawnPosition;
}