#include "../../Pch.h"
#include "EffectSystem.h"
#include <EffekseerForDXLib.h>
#include "../Component/EffectComponent.h"
#include "../Component/TransformComponent.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/System/Time/TimeManager.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

std::vector<EffectSystem::OneShotEffectEntry> EffectSystem::oneShotEffects_;
std::vector<EffectSystem::MistParticle> EffectSystem::mistParticles_;
std::vector<EffectSystem::RedTrailParticle> EffectSystem::redTrailParticles_;
int EffectSystem::mistTextureHandle_ = -1;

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

	// 黒紫の3D霧パーティクルの移動・寿命更新
	mistParticles_.erase(
		std::remove_if(
			mistParticles_.begin(),
			mistParticles_.end(),
			[deltaTime](MistParticle& p)
			{
				p.elapsedTime += deltaTime;
				p.position = VAdd(p.position, VScale(p.velocity, deltaTime));
				p.size += p.growthRate * deltaTime;
				p.angle += p.angularSpeed * deltaTime;
				return p.elapsedTime >= p.totalDuration;
			}),
		mistParticles_.end());

	// 赤色剣軌跡パーティクルの寿命更新
	redTrailParticles_.erase(
		std::remove_if(
			redTrailParticles_.begin(),
			redTrailParticles_.end(),
			[deltaTime](RedTrailParticle& p)
			{
				p.elapsedTime += deltaTime;
				return p.elapsedTime >= p.totalDuration;
			}),
		redTrailParticles_.end());

	// DXライブラリの3Dカメラ設定とEffekseerを同期して全体を更新
	Effekseer_Sync3DSetting();
	UpdateEffekseer3D();
}

void EffectSystem::Draw(void)
{
	DrawEffekseer3D();

	if (mistParticles_.empty() && redTrailParticles_.empty())
	{
		return;
	}

	const int mistTex = GetOrCreateMistTexture();

	if (mistTex == -1)
	{
		return;
	}

	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(FALSE);

	for (const MistParticle& p : mistParticles_)
	{
		const float t = std::clamp(p.elapsedTime / p.totalDuration, 0.0f, 1.0f);
		const float fadeIn = std::clamp(t / 0.18f, 0.0f, 1.0f);
		const float fadeOut = 1.0f - std::clamp((t - 0.45f) / 0.55f, 0.0f, 1.0f);
		const int alpha = static_cast<int>(195.0f * fadeIn * fadeOut);

		if (alpha <= 0)
		{
			continue;
		}

		if (p.isBrightPurple)
		{
			SetDrawBright(145, 50, 215);
		}
		else
		{
			SetDrawBright(42, 12, 72);
		}

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawBillboard3D(p.position, 0.5f, 0.5f, p.size, p.angle, mistTex, TRUE);
	}

	for (const RedTrailParticle& p : redTrailParticles_)
	{
		const float t = std::clamp(p.elapsedTime / p.totalDuration, 0.0f, 1.0f);
		const float fadeOut = 1.0f - t;
		const int alpha = static_cast<int>(220.0f * fadeOut * fadeOut);

		if (alpha <= 0)
		{
			continue;
		}

		if (p.isCoreBright)
		{
			SetDrawBright(255, 75, 55);
		}
		else
		{
			SetDrawBright(210, 15, 25);
		}

		SetDrawBlendMode(DX_BLENDMODE_ADD, alpha);
		const float drawSize = p.size * (0.45f + 0.55f * fadeOut);
		DrawBillboard3D(p.position, 0.5f, 0.5f, drawSize, 0.0f, mistTex, TRUE);
	}

	SetDrawBright(255, 255, 255);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetWriteZBuffer3D(TRUE);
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

void EffectSystem::SpawnPurpleMistBurst(
	const VECTOR& centerPos,
	float duration,
	float spreadRadius)
{
	constexpr int PARTICLE_COUNT = 18;
	constexpr float TWO_PI = 6.2831853f;

	for (int i = 0; i < PARTICLE_COUNT; ++i)
	{
		const float angleRad = (TWO_PI * static_cast<float>(i)) / static_cast<float>(PARTICLE_COUNT)
			+ (static_cast<float>(std::rand() % 100) * 0.005f);
		const float distRatio = 0.25f + (static_cast<float>(std::rand() % 100) * 0.0075f);
		const float r = spreadRadius * distRatio;
		const float heightOffset = -2.0f + (static_cast<float>(std::rand() % 100) * 0.16f);

		MistParticle p{};
		p.position = VAdd(centerPos, VGet(std::cosf(angleRad) * r, heightOffset, std::sinf(angleRad) * r));
		p.velocity = VGet(std::cosf(angleRad) * 2.5f, 3.2f + (static_cast<float>(std::rand() % 10) * 0.35f), std::sinf(angleRad) * 2.5f);
		p.size = 18.0f + static_cast<float>(std::rand() % 12);
		p.growthRate = 5.5f;
		p.angle = static_cast<float>(std::rand() % 360) * (DX_PI_F / 180.0f);
		p.angularSpeed = ((i % 2 == 0) ? 1.0f : -1.0f) * 0.65f;
		p.elapsedTime = 0.0f;
		p.totalDuration = duration * (0.75f + static_cast<float>(std::rand() % 25) * 0.01f);
		p.isBrightPurple = (i % 3 == 0);
		mistParticles_.push_back(p);
	}
}

void EffectSystem::SpawnRedSwordTrail(
	const VECTOR& rootPos,
	const VECTOR& tipPos)
{
	constexpr int TRAIL_POINTS = 5;

	for (int i = 0; i < TRAIL_POINTS; ++i)
	{
		const float ratio = static_cast<float>(i) / static_cast<float>(TRAIL_POINTS - 1);
		RedTrailParticle p{};
		p.position = VAdd(rootPos, VScale(VSub(tipPos, rootPos), ratio));
		p.size = 6.0f + (ratio * 4.0f);
		p.elapsedTime = 0.0f;
		p.totalDuration = 0.36f;
		p.isCoreBright = (i >= TRAIL_POINTS - 2);
		redTrailParticles_.push_back(p);
	}
}

int EffectSystem::GetOrCreateMistTexture(void)
{
	if (mistTextureHandle_ != -1)
	{
		return mistTextureHandle_;
	}

	constexpr int TEX_SIZE = 64;
	const int softImg = MakeARGB8ColorSoftImage(TEX_SIZE, TEX_SIZE);

	if (softImg == -1)
	{
		return -1;
	}

	const float half = static_cast<float>(TEX_SIZE - 1) * 0.5f;

	for (int y = 0; y < TEX_SIZE; ++y)
	{
		for (int x = 0; x < TEX_SIZE; ++x)
		{
			const float dx = (static_cast<float>(x) - half) / half;
			const float dy = (static_cast<float>(y) - half) / half;
			const float dist = std::sqrtf((dx * dx) + (dy * dy));
			const float falloff = std::clamp(1.0f - dist, 0.0f, 1.0f);
			const float smooth = falloff * falloff * (3.0f - 2.0f * falloff);
			const int alpha = static_cast<int>(255.0f * smooth * smooth);
			DrawPixelSoftImage(softImg, x, y, 255, 255, 255, alpha);
		}
	}

	mistTextureHandle_ = CreateGraphFromSoftImage(softImg);
	DeleteSoftImage(softImg);
	return mistTextureHandle_;
}

void EffectSystem::StopAllEffects(EcsRegistry& registry)
{
	mistParticles_.clear();
	redTrailParticles_.clear();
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