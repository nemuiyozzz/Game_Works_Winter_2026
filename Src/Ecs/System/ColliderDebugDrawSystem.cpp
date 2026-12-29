#include "../../Pch.h"
#include "ColliderDebugDrawSystem.h"
#include "../Component/CollisionComponent.h"
#include "../Component/Collision2DComponent.h"
#include "../Component/TransformComponent.h"
#include "../../Engine/System/Input/KeyConfInputManager.h"

bool ColliderDebugDrawSystem::isDebugDraw2DActive_ = false;

void ColliderDebugDrawSystem::Update(void)
{
	// F3：3Dコライダーのデバッグ表示切り替え
	if (KeyConfInputManager::GetInstance().IsTriggerDown(L"DEBUG_COLLIDER"))
	{
		isDebugDrawActive_ = !isDebugDrawActive_;
	}

	// F4：2Dコライダーのデバッグ表示切り替え
	Update2DToggleInput();
}

void ColliderDebugDrawSystem::Update2DToggleInput(void)
{
	if (KeyConfInputManager::GetInstance().IsTriggerDown(L"DEBUG_COLLIDER_2D"))
	{
		isDebugDraw2DActive_ = !isDebugDraw2DActive_;
	}
}

bool ColliderDebugDrawSystem::GetIsDebugDraw2DActive(void)
{
	return isDebugDraw2DActive_;
}

void ColliderDebugDrawSystem::Draw2DColliders(EcsRegistry& registry)
{
	if (!isDebugDraw2DActive_)
	{
		return;
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetDrawBright(255, 255, 255);
	DrawString(12, 10, L"[2D COLLIDER: ON]  赤=有効 / 青=無効 (F4で切替)", 0xff4040);

	auto entities2D = registry.GetEntitiesWith<Collision2DComponent>();
	for (Entity entity : entities2D)
	{
		const Collision2DComponent& collision2D = registry.GetComponent<Collision2DComponent>(entity);
		for (const auto& collider : collision2D.colliders)
		{
			if (collider == nullptr)
			{
				continue;
			}
			// 有効な2D当たり判定は赤、無効（OFF）は青で描画
			const int color = collider->GetIsActive() ? 0xff2828 : 0x3080ff;
			collider->DrawDebug(color);
		}
	}
}

void ColliderDebugDrawSystem::Draw(EcsRegistry& registry) const
{
	if (isDebugDrawActive_)
	{
		SetZBufferCmpType(DX_CMP_ALWAYS);
		SetWriteZBuffer3D(false);
		SetUseLighting(false);

		auto entities3D = registry.GetEntitiesWith<TransformComponent, CollisionComponent>();
		for (Entity entity : entities3D)
		{
			const TransformComponent& transform =
				registry.GetComponent<TransformComponent>(entity);
			CollisionComponent& collision =
				registry.GetComponent<CollisionComponent>(entity);

			for (auto& collider : collision.colliders)
			{
				if (collider != nullptr)
				{
					collider->SetFollowTarget(&transform);
					collider->Draw();
				}
			}
		}

		SetZBufferCmpType(DX_CMP_LESSEQUAL);
		SetWriteZBuffer3D(true);
		SetUseLighting(true);
	}

	// F4がONのときのみ2Dコライダーを描画
	Draw2DColliders(registry);
}
