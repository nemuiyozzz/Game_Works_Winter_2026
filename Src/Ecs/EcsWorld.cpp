#include "EcsWorld.h"
#include "ActorFactory.h"
#include "System/PlayerControlSystem.h"
#include "System/WeaponSystem.h"
#include "System/MovementSystem.h"
#include "System/CollisionSystem.h"
#include "System/Collision2DSystem.h"
#include "System/TransformSystem.h"
#include "System/CameraSystem.h"
#include "System/ModelSystem.h"
#include "System/ImageSystem.h"
#include "System/ShaderSystem.h"
#include "System/ShadowMapSystem.h"
#include "System/ColliderDebugDrawSystem.h"
#include "System/DebugGuiSystem.h"
#include "System/AnimationSystem.h"
#include "System/EnemyAiSystem.h"
#include "System/EnemySpawnerSystem.h"
#include "System/HudDrawSystem.h"
#include "System/SoundSystem.h"
#include "System/StatusSystem.h"
#include "System/DamageAreaSystem.h"
#include "System/EffectSystem.h"
#include "Component/PlayerInputComponent.h"
#include "Component/PlayerStateComponent.h"
#include "Component/TransformComponent.h"
#include "Component/ModelComponent.h"
#include "Component/WeaponInventoryComponent.h"
#include "Component/CollisionComponent.h"
#include "../Engine/Physics/Collider/ColliderBase.h"
#include "../Engine/Physics/Collider/ColliderModel.h"
#include "../Engine/System/Resource/ResourceManager.h"
#include <cmath>
#include <algorithm>

void EcsWorld::Initialize(void)
{
	updateSystems_.clear();
	drawSystems_.clear();

	AddUpdateSystem<PlayerControlSystem>();
	AddUpdateSystem<WeaponSystem>();
	AddUpdateSystem<StatusSystem>();
	AddUpdateSystem<EnemySpawnerSystem>();
	AddUpdateSystem<EnemyAiSystem>();
	AddUpdateSystem<MovementSystem>();
	AddUpdateSystem<TransformSystem>();
	AddUpdateSystem<CollisionSystem>();
	AddUpdateSystem<DamageAreaSystem>();
	AddUpdateSystem<Collision2DSystem>();
	AddUpdateSystem<AnimationSystem>();
	AddUpdateSystem<TransformSystem>();
	AddUpdateSystem<CameraSystem>();
	AddUpdateSystem<EffectSystem>();
	AddUpdateSystem<SoundSystem>();

#ifdef _DEBUG
	AddUpdateSystem<DebugGuiSystem>();
	colliderDebugDrawSystem_ = std::make_shared<ColliderDebugDrawSystem>();
#endif // _DEBUG

	shaderSystem_ = std::make_shared<ShaderSystem>();
	shaderSystem_->Initialize();           
	drawSystems_.push_back(shaderSystem_);

	shadowMapSystem_ = std::make_shared<ShadowMapSystem>();
	shadowMapSystem_->Initialize();

	AddDrawSystem<HudDrawSystem>();

	AddDrawSystem<ImageSystem>();

	ActorFactory::RegisterDefaultRecipes();
}

void EcsWorld::Update(void)
{
	for (auto& system : updateSystems_)
	{
		system->Update(ecsRegistry_);
	}

#ifdef _DEBUG
	if (colliderDebugDrawSystem_ != nullptr)
	{
		colliderDebugDrawSystem_->Update();
	}
#endif // _DEBUG
}

void EcsWorld::UpdateForResult(bool updateAnimation)
{
	if (updateAnimation)
	{
		if (auto animSystem = GetUpdateSystem<AnimationSystem>())
		{
			animSystem->Update(ecsRegistry_);
		}
	}
	if (auto transformSystem = GetUpdateSystem<TransformSystem>())
	{
		transformSystem->Update(ecsRegistry_);
	}
	if (auto cameraSystem = GetUpdateSystem<CameraSystem>())
	{
		cameraSystem->Update(ecsRegistry_);
	}
	if (updateAnimation)
	{
		if (auto effectSystem = GetUpdateSystem<EffectSystem>())
		{
			effectSystem->Update(ecsRegistry_);
		}
	}
	if (shaderSystem_ != nullptr)
	{
		shaderSystem_->Update(ecsRegistry_);
	}
}

void EcsWorld::Draw(void)
{
	// 1パス目：プレイヤー中心でシャドウマップ（深度）を描画
	bool isShadowMapActive = false;
	if (shadowMapSystem_ != nullptr &&
		shadowMapSystem_->GetShadowMapHandle() != -1 &&
		shadowMapSystem_->GetDepthVSHandle() != -1 &&
		shadowMapSystem_->GetDepthPSHandle() != -1)
	{
		VECTOR focusPos = VGet(0.0f, 0.0f, 0.0f);
		auto players = ecsRegistry_.GetEntitiesWith<PlayerInputComponent, TransformComponent>();
		if (!players.empty())
		{
			focusPos = ecsRegistry_.GetComponent<TransformComponent>(players.front()).position;
		}
		// 太陽光の向き（スケールが小さいためほぼ真上に近づけて影のズレを抑える）
		const VECTOR lightDir = VNorm(VGet(0.2f, -1.0f, 0.2f));
		shadowMapSystem_->UpdateLightMatrix(focusPos, lightDir);
		shadowMapSystem_->RenderDepthPass(ecsRegistry_);
		if (shaderSystem_ != nullptr)
		{
			shaderSystem_->SetShadowResources(
				shadowMapSystem_->GetShadowMapHandle(),
				shadowMapSystem_->GetShadowCBHandle());
		}
		isShadowMapActive = true;
	}

	if (shaderSystem_ != nullptr)
	{
		shaderSystem_->ExecuteDrawCommands();
	}

	// オリジナルシャドウマップ無効時のみ従来の丸影へフォールバック
	if (!isShadowMapActive)
	{
		DrawPlayerShadow();
	}

	EffectSystem effectRenderer{};
	effectRenderer.Draw();

	DrawHookshotBillboard();
	DrawHookshotHitPosBillboard();

	for (auto& system : drawSystems_)
	{
		system->Update(ecsRegistry_);
	}

#ifdef _DEBUG
	if (shadowMapSystem_ != nullptr)
	{
		shadowMapSystem_->DrawDebugPreview();
	}

	if (colliderDebugDrawSystem_ != nullptr)
	{
		colliderDebugDrawSystem_->Draw(ecsRegistry_);
	}

	// デバッグ負荷軽減のため索敵範囲描画を一旦無効化
	//EnemyAiSystem::DrawDebugVision(ecsRegistry_);
#endif
}

void EcsWorld::Release(void)
{
	EffectSystem::StopAllEffects(ecsRegistry_);

	updateSystems_.clear();
	drawSystems_.clear();
	colliderDebugDrawSystem_.reset();

	if (shaderSystem_ != nullptr)
	{
		shaderSystem_->SetShadowResources(-1, -1);
	}

	if (shadowMapSystem_ != nullptr)
	{
		shadowMapSystem_->Release();
		shadowMapSystem_.reset();
	}

	if (shaderSystem_ != nullptr)
	{
		shaderSystem_->Release();
		shaderSystem_.reset();
	}
}

Entity EcsWorld::SpawnActor(const std::wstring& actorName)
{
	return ActorFactory::CreateActor(ecsRegistry_, actorName);
}

Entity EcsWorld::SpawnCamera(Entity targetEntity)
{
	return ActorFactory::CreateCamera(ecsRegistry_, targetEntity);
}

void EcsWorld::DrawPlayerShadow(void)
{
	const int shadowHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_PLAYER_SHADOW");
	if (shadowHandle == -1)
	{
		return;
	}

	auto players = ecsRegistry_.GetEntitiesWith<PlayerInputComponent, TransformComponent>();
	if (players.empty())
	{
		return;
	}

	const VECTOR playerPos = ecsRegistry_.GetComponent<TransformComponent>(players.front()).position;
	const VECTOR rayStart = VAdd(playerPos, VGet(0.0f, 15.0f, 0.0f));
	const VECTOR rayEnd = VAdd(playerPos, VGet(0.0f, -180.0f, 0.0f));

	bool hasGroundHit = false;
	float bestHitY = -100000.0f;
	VECTOR bestHitPos = playerPos;
	VECTOR bestNormal = VGet(0.0f, 1.0f, 0.0f);

	auto colEntities = ecsRegistry_.GetEntitiesWith<CollisionComponent>();
	for (Entity ent : colEntities)
	{
		const auto& colComp = ecsRegistry_.GetComponent<CollisionComponent>(ent);
		for (const auto& col : colComp.colliders)
		{
			if (col == nullptr || col->GetShapeType() != ColliderBase::SHAPE::MODEL)
			{
				continue;
			}
			const auto tag = col->GetCollisionTag();
			if (tag != ColliderBase::TAG::STAGE && tag != ColliderBase::TAG::BUILDING)
			{
				continue;
			}

			auto modelCol = std::dynamic_pointer_cast<ColliderModel>(col);
			if (modelCol == nullptr || modelCol->GetModelHandle() == -1)
			{
				continue;
			}

			MV1_COLL_RESULT_POLY hit = MV1CollCheck_Line(modelCol->GetModelHandle(), -1, rayStart, rayEnd);
			if (hit.HitFlag != 0 && hit.Normal.y > 0.2f)
			{
				if (!hasGroundHit || hit.HitPosition.y > bestHitY)
				{
					hasGroundHit = true;
					bestHitY = hit.HitPosition.y;
					bestHitPos = hit.HitPosition;
					bestNormal = hit.Normal;
				}
			}
		}
	}

	if (!hasGroundHit)
	{
		return;
	}

	const float heightDiff = (std::max)(0.0f, playerPos.y - bestHitPos.y);
	constexpr float BASE_HALF_SIZE = 5.0f;
	const float halfSize = BASE_HALF_SIZE * (1.0f - (std::min)(0.50f, heightDiff / 140.0f));
	const int shadowAlpha = static_cast<int>(210.0f * (1.0f - (std::min)(0.80f, heightDiff / 160.0f)));
	if (shadowAlpha <= 2 || halfSize <= 0.5f)
	{
		return;
	}

	const VECTOR normal = VNorm(bestNormal);
	const VECTOR refAxis = (std::fabsf(normal.y) < 0.9f) ? VGet(0.0f, 1.0f, 0.0f) : VGet(1.0f, 0.0f, 0.0f);
	const VECTOR tangent = VNorm(VCross(refAxis, normal));
	const VECTOR bitangent = VNorm(VCross(normal, tangent));
	const VECTOR centerPos = VAdd(bestHitPos, VScale(normal, 0.20f));

	const VECTOR rightVec = VScale(tangent, halfSize);
	const VECTOR forwardVec = VScale(bitangent, halfSize);

	const VECTOR p00 = VAdd(centerPos, VSub(VScale(rightVec, -1.0f), forwardVec));
	const VECTOR p10 = VAdd(centerPos, VSub(rightVec, forwardVec));
	const VECTOR p11 = VAdd(centerPos, VAdd(rightVec, forwardVec));
	const VECTOR p01 = VAdd(centerPos, VAdd(VScale(rightVec, -1.0f), forwardVec));

	const COLOR_U8 diffuse = GetColorU8(255, 255, 255, shadowAlpha);
	const COLOR_U8 specular = GetColorU8(0, 0, 0, 0);

	VERTEX3D verts[6]{};
	auto setVert = [&](int idx, const VECTOR& pos, float u, float v)
	{
		verts[idx].pos = pos;
		verts[idx].norm = normal;
		verts[idx].dif = diffuse;
		verts[idx].spc = specular;
		verts[idx].u = u;
		verts[idx].v = v;
	};

	// 三角形1: p00 -> p10 -> p11
	setVert(0, p00, 0.0f, 0.0f);
	setVert(1, p10, 1.0f, 0.0f);
	setVert(2, p11, 1.0f, 1.0f);
	// 三角形2: p00 -> p11 -> p01
	setVert(3, p00, 0.0f, 0.0f);
	setVert(4, p11, 1.0f, 1.0f);
	setVert(5, p01, 0.0f, 1.0f);

	SetUseLighting(FALSE);
	SetUseBackCulling(FALSE);
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(FALSE);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	DrawPolygon3D(verts, 2, shadowHandle, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetWriteZBuffer3D(TRUE);
	SetUseBackCulling(TRUE);
	SetUseLighting(TRUE);
}

void EcsWorld::DrawHookshotBillboard(void)
{
	auto players = ecsRegistry_.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent, TransformComponent>();
	if (players.empty())
	{
		return;
	}

	const Entity player = players.front();
	const auto& state = ecsRegistry_.GetComponent<PlayerStateComponent>(player);
	if (!state.isClawWireActive)
	{
		return;
	}

	const int hookHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HOOKSHOT");
	if (hookHandle == -1)
	{
		return;
	}

	const VECTOR playerPos = ecsRegistry_.GetComponent<TransformComponent>(player).position;
	VECTOR startWorld = VAdd(playerPos, VGet(0.0f, 9.0f, 0.0f));

	// プレイヤーの左手ボーン座標が始点になるように取得
	if (ecsRegistry_.HasComponent<ModelComponent>(player))
	{
		const int modelHandle = ecsRegistry_.GetComponent<ModelComponent>(player).modelHandle;
		if (modelHandle != -1)
		{
			std::wstring leftBoneName = L"Weapon_L";
			if (ecsRegistry_.HasComponent<WeaponInventoryComponent>(player))
			{
				const auto& inv = ecsRegistry_.GetComponent<WeaponInventoryComponent>(player);
				if (!inv.leftAttachBoneName.empty())
				{
					leftBoneName = inv.leftAttachBoneName;
				}
			}

			int frameIdx = MV1SearchFrame(modelHandle, leftBoneName.c_str());
			if (frameIdx < 0)
			{
				frameIdx = MV1SearchFrame(modelHandle, L"LeftHand");
			}
			if (frameIdx >= 0)
			{
				startWorld = MV1GetFramePosition(modelHandle, frameIdx);
			}
		}
	}

	// 終点はターゲット座標そのもの（地形表面または敵中心）に刺す
	const VECTOR endWorld = state.clawWireTargetPos;
	const VECTOR wireVec = VSub(endWorld, startWorld);
	const float wireLength = VSize(wireVec);
	if (wireLength <= 1.0f)
	{
		return;
	}

	const VECTOR dir = VScale(wireVec, 1.0f / wireLength);
	const VECTOR midPos = VScale(VAdd(startWorld, endWorld), 0.5f);
	const VECTOR camPos = GetCameraPosition();
	VECTOR toCam = VSub(camPos, midPos);
	if (VSize(toCam) <= 0.001f)
	{
		toCam = VGet(0.0f, 1.0f, 0.0f);
	}
	else
	{
		toCam = VNorm(toCam);
	}

	VECTOR side = VCross(dir, toCam);
	if (VSize(side) <= 0.001f)
	{
		side = VGet(0.0f, 1.0f, 0.0f);
	}
	else
	{
		side = VNorm(side);
	}

	constexpr float BILLBOARD_HALF_WIDTH = 4.0f;
	const VECTOR offset = VScale(side, BILLBOARD_HALF_WIDTH);

	const VECTOR sTop = VAdd(startWorld, offset);
	const VECTOR sBot = VSub(startWorld, offset);
	const VECTOR eTop = VAdd(endWorld, offset);
	const VECTOR eBot = VSub(endWorld, offset);

	const COLOR_U8 diffuse = GetColorU8(255, 255, 255, 255);
	const COLOR_U8 specular = GetColorU8(0, 0, 0, 0);

	// Hookshot.png は左端(u=0)が鉤爪先端、右端(u=1)が手元リングのため、始点側=1.0f、終点側=0.0fを割り当てる
	VERTEX3D verts[6]{};
	auto setVert = [&](int idx, const VECTOR& pos, float u, float v)
	{
		verts[idx].pos = pos;
		verts[idx].norm = toCam;
		verts[idx].dif = diffuse;
		verts[idx].spc = specular;
		verts[idx].u = u;
		verts[idx].v = v;
	};

	setVert(0, sTop, 1.0f, 0.0f);
	setVert(1, eTop, 0.0f, 0.0f);
	setVert(2, eBot, 0.0f, 1.0f);

	setVert(3, sTop, 1.0f, 0.0f);
	setVert(4, eBot, 0.0f, 1.0f);
	setVert(5, sBot, 1.0f, 1.0f);

	SetUseLighting(FALSE);
	SetUseBackCulling(FALSE);
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(FALSE);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	DrawPolygon3D(verts, 2, hookHandle, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetWriteZBuffer3D(TRUE);
	SetUseBackCulling(TRUE);
	SetUseLighting(TRUE);
}

void EcsWorld::DrawHookshotHitPosBillboard(void)
{
	auto players = ecsRegistry_.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent>();
	if (players.empty())
	{
		return;
	}

	const auto& state = ecsRegistry_.GetComponent<PlayerStateComponent>(players.front());
	if (!state.isClawAiming || state.clawAimTargetType == 0)
	{
		return;
	}

	const int hitPosHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HOOKSHOT_HIT_POS");
	if (hitPosHandle == -1)
	{
		return;
	}

	// 地形・建物・敵モデルに半分めり込まないよう、カメラ方向へわずかに手前へ寄せて描画する
	VECTOR drawPos = state.clawAimTargetPos;
	const VECTOR camPos = GetCameraPosition();
	const VECTOR toCam = VSub(camPos, drawPos);
	const float toCamDist = VSize(toCam);
	if (toCamDist > 1.0f)
	{
		constexpr float HIT_POS_CAMERA_PULL_OFFSET = 4.0f;
		drawPos = VAdd(drawPos, VScale(toCam, HIT_POS_CAMERA_PULL_OFFSET / toCamDist));
	}

	constexpr float HIT_POS_BILLBOARD_SIZE = 18.0f;
	SetUseLighting(FALSE);
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(FALSE);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 240);
	DrawBillboard3D(drawPos, 0.5f, 0.5f, HIT_POS_BILLBOARD_SIZE, 0.0f, hitPosHandle, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetWriteZBuffer3D(TRUE);
	SetUseLighting(TRUE);
}