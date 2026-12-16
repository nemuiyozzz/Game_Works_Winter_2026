#include "../../Pch.h"
#include "EffectSystem.h"
#include <EffekseerForDXLib.h>
#include "../Component/EffectComponent.h"
#include "../Component/TransformComponent.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/System/Time/TimeManager.h"
#include <algorithm>

std::vector<EffectSystem::OneShotEffectEntry> EffectSystem::oneShotEffects_;

void EffectSystem::Update(EcsRegistry& registry)
{
	auto entities = registry.GetEntitiesWith<EffectComponent, TransformComponent>();

	for (Entity entity : entities)
	{
		EffectComponent& effect = registry.GetComponent<EffectComponent>(entity);
		const TransformComponent& transform = registry.GetComponent<TransformComponent>(entity);

		if (effect.resourceKey.empty())
		{
			continue;
		}

		bool isCurrentlyPlaying = (effect.playHandle != -1) &&
			(IsEffekseer3DEffectPlaying(effect.playHandle) == 0);

		// 再生リクエストがある、またはループ設定で再生が切れた場合に新規再生
		if (effect.isPlayRequested || (!isCurrentlyPlaying && effect.isLoop))
		{
			if (isCurrentlyPlaying)
			{
				StopEffekseer3DEffect(effect.playHandle);
			}

			int resourceHandle = ResourceManager::GetInstance().GetHandleId(effect.resourceKey);
			if (resourceHandle != -1)
			{
				effect.playHandle = PlayEffekseer3DEffect(resourceHandle);
				isCurrentlyPlaying = (effect.playHandle != -1);
			}

			effect.isPlayRequested = false;
		}

		// 再生中の場合は座標・回転・スケール・速度を同期
		if (isCurrentlyPlaying && effect.isFollow)
		{
			VECTOR worldPos = VAdd(transform.position, effect.localOffset);
			VECTOR euler = transform.rotation_.ConvertToEuler();

			SetPosPlayingEffekseer3DEffect(
				effect.playHandle, worldPos.x, worldPos.y, worldPos.z);
			SetRotationPlayingEffekseer3DEffect(
				effect.playHandle, euler.x, euler.y, euler.z);
			SetScalePlayingEffekseer3DEffect(
				effect.playHandle, effect.scale.x, effect.scale.y, effect.scale.z);
			SetSpeedPlayingEffekseer3DEffect(
				effect.playHandle, effect.speed);
		}
	}

	// 単発再生エフェクトの寿命管理（終了または時間経過で確実に停止）
	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();
	oneShotEffects_.erase(
		std::remove_if(
			oneShotEffects_.begin(),
			oneShotEffects_.end(),
			[deltaTime](OneShotEffectEntry& entry)
			{
				entry.remainingTime -= deltaTime;
				const bool isPlaying = (entry.playHandle != -1) &&
					(IsEffekseer3DEffectPlaying(entry.playHandle) == 0);

				if (!isPlaying || entry.remainingTime <= 0.0f)
				{
					if (entry.playHandle != -1)
					{
						StopEffekseer3DEffect(entry.playHandle);
					}
					return true;
				}
				return false;
			}),
		oneShotEffects_.end());

	// DXライブラリの3Dカメラ設定とEffekseerを同期して全体を更新
	Effekseer_Sync3DSetting();
	UpdateEffekseer3D();
}

void EffectSystem::Draw(void)
{
	DrawEffekseer3D();
}

void EffectSystem::RequestPlayEffect(
	EcsRegistry& registry,
	Entity targetEntity,
	const std::wstring& resourceKey,
	const VECTOR& scale,
	float speed)
{
	if (!registry.HasComponent<EffectComponent>(targetEntity))
	{
		registry.AddComponent<EffectComponent>(targetEntity, EffectComponent{});
	}

	EffectComponent& effect = registry.GetComponent<EffectComponent>(targetEntity);
	effect.resourceKey = resourceKey;
	effect.scale = scale;
	effect.speed = speed;
	effect.isLoop = false;
	effect.isPlayRequested = true;
}

void EffectSystem::PlayOneShotAtPosition(
	const std::wstring& resourceKey,
	const VECTOR& position,
	const VECTOR& scale,
	float speed,
	float duration)
{
	const int resourceHandle = ResourceManager::GetInstance().GetHandleId(resourceKey);

	if (resourceHandle == -1)
	{
		return;
	}

	const int playHandle = PlayEffekseer3DEffect(resourceHandle);

	if (playHandle != -1)
	{
		SetPosPlayingEffekseer3DEffect(playHandle, position.x, position.y, position.z);
		SetScalePlayingEffekseer3DEffect(playHandle, scale.x, scale.y, scale.z);
		SetSpeedPlayingEffekseer3DEffect(playHandle, speed);
		oneShotEffects_.push_back({ playHandle, duration });
	}
}

void EffectSystem::StopAllEffects(EcsRegistry& registry)
{
	for (const OneShotEffectEntry& entry : oneShotEffects_)
	{
		if (entry.playHandle != -1)
		{
			StopEffekseer3DEffect(entry.playHandle);
		}
	}
	oneShotEffects_.clear();
	auto entities = registry.GetEntitiesWith<EffectComponent>();
	for (Entity entity : entities)
	{
		EffectComponent& effect = registry.GetComponent<EffectComponent>(entity);
		if (effect.playHandle != -1)
		{
			StopEffekseer3DEffect(effect.playHandle);
			effect.playHandle = -1;
		}
		effect.isLoop = false;
		effect.isPlayRequested = false;
	}

	// 停止後の残存パーティクルも即座に寿命切れにして完全消去する
	for (int i = 0; i < 180; ++i)
	{
		UpdateEffekseer3D();
	}
}