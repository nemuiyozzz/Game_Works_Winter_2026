#include "../../Pch.h"
#include "SoundSystem.h"
#include "../Component/TransformComponent.h"
#include "../Component/CameraComponent.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/System/Time/TimeManager.h"
#include <algorithm>

SoundSystem::SoundSystem(void)
	: masterVolumeBGM_(DEFAULT_BGM_VOLUME)
	, masterVolumeSE_(DEFAULT_SE_VOLUME)
{
	struct SoundEntry
	{
		SOUND_TYPE type;
		SOUND_ID id;
		const wchar_t* key;
	};

	static constexpr SoundEntry SOUND_ENTRIES[] = {
		{ SOUND_TYPE::BGM, SOUND_ID::BGM_TITLE,        L"BGM_TITLE" },
		{ SOUND_TYPE::BGM, SOUND_ID::BGM_STAGE,        L"BGM_STAGE" },
		{ SOUND_TYPE::BGM, SOUND_ID::BGM_MINI_BOSS,    L"BGM_MINI_BOSS" },
		{ SOUND_TYPE::BGM, SOUND_ID::BGM_BOSS,         L"BGM_BOSS" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_SWORD_SWING,   L"SE_SWORD_SWING" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_SWORD_HIT,     L"SE_SWORD_HIT" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_ARTS_CHARGE,   L"SE_ARTS_CHARGE" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_ARTS_LOCK,     L"SE_ARTS_LOCK" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_ARTS_EXPLOSION,L"SE_ARTS_EXPLOSION" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_BLESSING_HEAL, L"SE_BLESSING_HEAL" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_CRITICAL_HIT,  L"SE_CRITICAL_HIT" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_DEFEAT,        L"SE_DEFEAT" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_ENEMY_ATTACK,  L"SE_ENEMY_ATTACK" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_ENEMY_DEATH,   L"SE_ENEMY_DEATH" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_ENEMY_STAGGER, L"SE_ENEMY_STAGGER" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_EVADE,         L"SE_EVADE" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_EXP_GAIN,      L"SE_EXP_GAIN" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_FOOTSTEP,      L"SE_FOOTSTEP" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_JUMP,          L"SE_JUMP" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_LAND,          L"SE_LAND" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_LEVEL_UP,      L"SE_LEVEL_UP" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_MAP_OPEN,      L"SE_MAP_OPEN" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_PLAYER_DAMAGE, L"SE_PLAYER_DAMAGE" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_REWARD_OPEN,   L"SE_REWARD_OPEN" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_SKILL_CLAW,    L"SE_SKILL_CLAW" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_SPIRIT_SPRING, L"SE_SPIRIT_SPRING" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_UI_CANCEL,     L"SE_UI_CANCEL" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_UI_MAIN_SELECT,L"SE_UI_MAIN_SELECT" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_UI_MOVE,       L"SE_UI_MOVE" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_UI_SELECT,     L"SE_UI_SELECT" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_VICTORY,       L"SE_VICTORY" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_WEAPON_SWAP,   L"SE_WEAPON_SWAP" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_ZONE_SHRINK,   L"SE_ZONE_SHRINK" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_HEAVY_SWORD,   L"SE_HEAVY_SWORD" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_MIND_SWORD,    L"SE_MIND_SWORD" },
		{ SOUND_TYPE::SE,  SOUND_ID::SE_BOSS_APPEAR,   L"SE_BOSS_APPEAR" },
	};

	for (const SoundEntry& entry : SOUND_ENTRIES)
	{
		const int handle = ResourceManager::GetInstance().GetHandleId(entry.key);
		if (handle != -1)
		{
			AddSound(entry.type, entry.id, handle);
		}
	}
}

SoundSystem::~SoundSystem(void)
{
	std::lock_guard<std::recursive_mutex> lock(soundMutex_);
	for (auto& sound : sounds_)
	{
		if (sound.handle > 0)
		{
			StopSoundMem(sound.handle);
		}
	}

	if (staggerEchoHandle1_ != -1)
	{
		DeleteSoundMem(staggerEchoHandle1_);
		staggerEchoHandle1_ = -1;
	}

	if (staggerEchoHandle2_ != -1)
	{
		DeleteSoundMem(staggerEchoHandle2_);
		staggerEchoHandle2_ = -1;
	}

	for (int& handle : expGainEchoHandles_)
	{
		if (handle != -1)
		{
			DeleteSoundMem(handle);
			handle = -1;
		}
	}

	int* resultHandles[] = { &victoryEchoHandle1_, &victoryEchoHandle2_, &defeatEchoHandle1_, &defeatEchoHandle2_ };
	for (int* handlePtr : resultHandles)
	{
		if (*handlePtr != -1)
		{
			DeleteSoundMem(*handlePtr);
			*handlePtr = -1;
		}
	}

	sounds_.clear();
}

void SoundSystem::AddSound(SOUND_TYPE type, SOUND_ID id, int dxHandle)
{
	std::lock_guard<std::recursive_mutex> lock(soundMutex_);

	// 重複登録の防止
	auto it = std::find_if(sounds_.begin(), sounds_.end(),
		[id](const SoundData& s) { return s.id == id; });
	if (it != sounds_.end()) { return; }

	int mode = (type == SOUND_TYPE::BGM) ? DX_PLAYTYPE_LOOP : DX_PLAYTYPE_BACK;
	const int priority = GetSoundPriority(id);
	sounds_.push_back(SoundData{ id, dxHandle, type, mode, false, VGet(0,0,0), 0.0f, priority, -10.0f });

	int targetVol = (type == SOUND_TYPE::BGM) ? masterVolumeBGM_ : masterVolumeSE_;
	ChangeVolumeSoundMem(ToDxVolume(targetVol), dxHandle);

	if (id == SOUND_ID::SE_ENEMY_STAGGER && dxHandle > 0)
	{
		staggerBaseFreq_ = GetFrequencySoundMem(dxHandle);
		staggerEchoHandle1_ = DuplicateSoundMem(dxHandle);
		staggerEchoHandle2_ = DuplicateSoundMem(dxHandle);
	}
	else if (id == SOUND_ID::SE_EXP_GAIN && dxHandle > 0)
	{
		const int baseFreq = GetFrequencySoundMem(dxHandle);

		for (int i = 0; i < EXP_GAIN_REPEAT_COUNT; ++i)
		{
			expGainEchoHandles_[i] = DuplicateSoundMem(dxHandle);

			if (expGainEchoHandles_[i] != -1 && baseFreq > 0)
			{
				const int pitchedFreq = static_cast<int>(static_cast<float>(baseFreq) * EXP_GAIN_PITCH_RATIOS[i]);
				SetFrequencySoundMem(pitchedFreq, expGainEchoHandles_[i]);
			}
		}
	}
	else if ((id == SOUND_ID::SE_VICTORY || id == SOUND_ID::SE_DEFEAT) && dxHandle > 0)
	{
		const int baseFreq = GetFrequencySoundMem(dxHandle);

		if (baseFreq > 0)
		{
			const int loweredFreq = static_cast<int>(static_cast<float>(baseFreq) * RESULT_SE_PITCH_RATIO);
			SetFrequencySoundMem(loweredFreq, dxHandle);
		}

		if (id == SOUND_ID::SE_VICTORY)
		{
			victoryEchoHandle1_ = DuplicateSoundMem(dxHandle);
			victoryEchoHandle2_ = DuplicateSoundMem(dxHandle);
		}
		else
		{
			defeatEchoHandle1_ = DuplicateSoundMem(dxHandle);
			defeatEchoHandle2_ = DuplicateSoundMem(dxHandle);
		}
	}
}

void SoundSystem::Update(EcsRegistry& registry)
{
	VECTOR listenerPos = VGet(0.0f, 0.0f, 0.0f);
	bool hasListener = false;

	// 聞き手となるカメラ座標の取得
	auto cameras = registry.GetEntitiesWith<TransformComponent, CameraComponent>();
	if (!cameras.empty())
	{
		listenerPos = registry.GetComponent<TransformComponent>(cameras.front()).position;
		hasListener = true;
	}

	std::lock_guard<std::recursive_mutex> lock(soundMutex_);
	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();

	if (bgmDuckTimer_ > 0.0f)
	{
		bgmDuckTimer_ = (std::max)(0.0f, bgmDuckTimer_ - deltaTime);

		if (bgmDuckTimer_ <= 0.0f)
		{
			ApplyMasterVolumes();
		}
	}

	if (staggerEchoTimer1_ > 0.0f)
	{
		staggerEchoTimer1_ -= deltaTime;

		if (staggerEchoTimer1_ <= 0.0f)
		{
			staggerEchoTimer1_ = 0.0f;

			if (staggerEchoHandle1_ != -1)
			{
				ChangeVolumeSoundMem(ToDxVolume(STAGGER_ECHO_VOLUME_1), staggerEchoHandle1_);
				PlaySoundMem(staggerEchoHandle1_, DX_PLAYTYPE_BACK);
			}
		}
	}

	if (staggerEchoTimer2_ > 0.0f)
	{
		staggerEchoTimer2_ -= deltaTime;

		if (staggerEchoTimer2_ <= 0.0f)
		{
			staggerEchoTimer2_ = 0.0f;

			if (staggerEchoHandle2_ != -1)
			{
				ChangeVolumeSoundMem(ToDxVolume(STAGGER_ECHO_VOLUME_2), staggerEchoHandle2_);
				PlaySoundMem(staggerEchoHandle2_, DX_PLAYTYPE_BACK);
			}
		}
	}

	if (expGainRepeatRemaining_ > 0)
	{
		expGainRepeatTimer_ -= deltaTime;

		if (expGainRepeatTimer_ <= 0.0f)
		{
			const int echoIndex = EXP_GAIN_REPEAT_COUNT - expGainRepeatRemaining_;
			expGainRepeatRemaining_--;
			expGainRepeatTimer_ = (expGainRepeatRemaining_ > 0) ? EXP_GAIN_REPEAT_INTERVAL : 0.0f;

			if (echoIndex >= 0 && echoIndex < EXP_GAIN_REPEAT_COUNT && expGainEchoHandles_[echoIndex] != -1)
			{
				ChangeVolumeSoundMem(ToDxVolume(masterVolumeSE_), expGainEchoHandles_[echoIndex]);
				PlaySoundMem(expGainEchoHandles_[echoIndex], DX_PLAYTYPE_BACK);
			}
		}
	}

	if (resultEchoTimer1_ > 0.0f)
	{
		resultEchoTimer1_ -= deltaTime;

		if (resultEchoTimer1_ <= 0.0f)
		{
			resultEchoTimer1_ = 0.0f;

			if (activeResultEchoHandle1_ != -1)
			{
				ChangeVolumeSoundMem(ToDxVolume(RESULT_ECHO_VOLUME_1), activeResultEchoHandle1_);
				PlaySoundMem(activeResultEchoHandle1_, DX_PLAYTYPE_BACK);
			}
		}
	}

	if (resultEchoTimer2_ > 0.0f)
	{
		resultEchoTimer2_ -= deltaTime;

		if (resultEchoTimer2_ <= 0.0f)
		{
			resultEchoTimer2_ = 0.0f;

			if (activeResultEchoHandle2_ != -1)
			{
				ChangeVolumeSoundMem(ToDxVolume(RESULT_ECHO_VOLUME_2), activeResultEchoHandle2_);
				PlaySoundMem(activeResultEchoHandle2_, DX_PLAYTYPE_BACK);
			}
		}
	}

	if (hasListener)
	{
		for (auto& sound : sounds_)
		{
			if (sound.is3D && CheckSoundMem(sound.handle) == 1)
			{
				VECTOR diff = VSub(sound.playPos, listenerPos);
				float distance = VSize(diff);
				int volume = 0;
				if (distance <= sound.radius)
				{
					float ratio = 1.0f - (distance / sound.radius);
					volume = static_cast<int>(static_cast<float>(masterVolumeSE_) * ratio);
				}
				ChangeVolumeSoundMem(ToDxVolume(volume), sound.handle);
			}
		}
	}

	// 1フレーム内の全リクエストを集約し、優先度順かつ重複なしで再生する
	struct QueuedRequest
	{
		SoundRequest req;
		VECTOR playPos;
		bool hasTransform;
		int priority;
	};
	std::vector<QueuedRequest> queued;

	auto entities = registry.GetEntitiesWith<SoundComponent>();
	for (Entity entity : entities)
	{
		SoundComponent& soundComp = registry.GetComponent<SoundComponent>(entity);
		if (soundComp.playRequests.empty()) { continue; }

		VECTOR playPos = VGet(0.0f, 0.0f, 0.0f);
		bool hasTransform = registry.HasComponent<TransformComponent>(entity);
		if (hasTransform)
		{
			playPos = registry.GetComponent<TransformComponent>(entity).position;
		}

		for (const SoundRequest& req : soundComp.playRequests)
		{
			const bool alreadyQueued = std::any_of(queued.begin(), queued.end(),
				[&req](const QueuedRequest& q) { return q.req.soundId == req.soundId; });
			if (!alreadyQueued)
			{
				queued.push_back({ req, playPos, hasTransform, GetSoundPriority(req.soundId) });
			}
		}
		soundComp.playRequests.clear();
	}

	std::sort(queued.begin(), queued.end(),
		[](const QueuedRequest& a, const QueuedRequest& b) { return a.priority > b.priority; });

	const float currentTime = TimeManager::GetInstance().GetGameTime();
	for (const QueuedRequest& q : queued)
	{
		auto it = std::find_if(sounds_.begin(), sounds_.end(),
			[&q](const SoundData& s) { return s.id == q.req.soundId; });

		if (it == sounds_.end() || it->handle <= 0)
		{
			continue;
		}

		if (it->type == SOUND_TYPE::SE && !TryAcquireSeSlot(it->priority, currentTime, *it))
		{
			continue;
		}

		if (q.req.is3D && q.hasTransform)
		{
			it->is3D = true;
			it->playPos = q.playPos;
			it->radius = q.req.radius;

			int volume = 0;
			if (hasListener)
			{
				VECTOR diff = VSub(q.playPos, listenerPos);
				float distance = VSize(diff);
				if (distance <= q.req.radius)
				{
					float ratio = 1.0f - (distance / q.req.radius);
					volume = static_cast<int>(static_cast<float>(masterVolumeSE_) * ratio);
				}
			}
			ChangeVolumeSoundMem(ToDxVolume(volume), it->handle);
		}
		else
		{
			it->is3D = false;
			int vol = (it->type == SOUND_TYPE::BGM) ? masterVolumeBGM_ : masterVolumeSE_;

			if (it->id == SOUND_ID::SE_ARTS_LOCK ||
				it->id == SOUND_ID::SE_VICTORY ||
				it->id == SOUND_ID::SE_DEFEAT)
			{
				vol = MAX_PERCENT;
			}

			ChangeVolumeSoundMem(ToDxVolume(vol), it->handle);
		}

		if (it->id == SOUND_ID::SE_ARTS_LOCK)
		{
			Stop(SOUND_ID::SE_ARTS_CHARGE);
		}

		if (it->type == SOUND_TYPE::SE && CheckSoundMem(it->handle) == 1)
		{
			StopSoundMem(it->handle);
		}
		it->lastPlayedTime = currentTime;
		PlaySoundMem(it->handle, it->playMode);

		if (it->id == SOUND_ID::SE_EXP_GAIN)
		{
			expGainRepeatRemaining_ = EXP_GAIN_REPEAT_COUNT;
			expGainRepeatTimer_ = EXP_GAIN_REPEAT_INTERVAL;
		}
		else if (it->id == SOUND_ID::SE_VICTORY || it->id == SOUND_ID::SE_DEFEAT)
		{
			activeResultEchoHandle1_ = (it->id == SOUND_ID::SE_VICTORY) ? victoryEchoHandle1_ : defeatEchoHandle1_;
			activeResultEchoHandle2_ = (it->id == SOUND_ID::SE_VICTORY) ? victoryEchoHandle2_ : defeatEchoHandle2_;
			resultEchoTimer1_ = RESULT_ECHO_DELAY_1;
			resultEchoTimer2_ = RESULT_ECHO_DELAY_2;
		}
	}
}

void SoundSystem::PlayBGM(SOUND_ID id)
{
	std::lock_guard<std::recursive_mutex> lock(soundMutex_);
	if (IsPlaying(id))
	{
		return;
	}

	StopAllBGM();

	auto it = std::find_if(sounds_.begin(), sounds_.end(),
		[id](const SoundData& s) { return s.id == id; });
	if (it != sounds_.end() && it->handle > 0)
	{
		const int vol = isBgmMuted_
			? 0
			: (bgmDuckTimer_ > 0.0f ? static_cast<int>(static_cast<float>(masterVolumeBGM_) * STAGGER_BGM_DUCK_RATIO) : masterVolumeBGM_);
		ChangeVolumeSoundMem(ToDxVolume(vol), it->handle);
		PlaySoundMem(it->handle, DX_PLAYTYPE_LOOP);
	}
}

void SoundSystem::PlaySE(SOUND_ID id)
{
	std::lock_guard<std::recursive_mutex> lock(soundMutex_);
	auto it = std::find_if(sounds_.begin(), sounds_.end(),
		[id](const SoundData& s) { return s.id == id; });
	if (it != sounds_.end() && it->handle > 0)
	{
		const float currentTime = TimeManager::GetInstance().GetGameTime();
		if (!TryAcquireSeSlot(it->priority, currentTime, *it))
		{
			return;
		}
		if (CheckSoundMem(it->handle) == 1)
		{
			StopSoundMem(it->handle);
		}
		it->lastPlayedTime = currentTime;

		const bool isBoosted = (id == SOUND_ID::SE_ENEMY_STAGGER ||
			id == SOUND_ID::SE_ARTS_LOCK ||
			id == SOUND_ID::SE_VICTORY ||
			id == SOUND_ID::SE_DEFEAT);
		const int targetVolume = isBoosted ? MAX_PERCENT : masterVolumeSE_;

		if (id == SOUND_ID::SE_ARTS_LOCK)
		{
			Stop(SOUND_ID::SE_ARTS_CHARGE);
		}

		ChangeVolumeSoundMem(ToDxVolume(targetVolume), it->handle);
		PlaySoundMem(it->handle, DX_PLAYTYPE_BACK);

		if (id == SOUND_ID::SE_ENEMY_STAGGER)
		{
			bgmDuckTimer_ = STAGGER_BGM_DUCK_DURATION;
			staggerEchoTimer1_ = STAGGER_ECHO_DELAY_1;
			staggerEchoTimer2_ = STAGGER_ECHO_DELAY_2;
			ApplyMasterVolumes();
		}
		else if (id == SOUND_ID::SE_EXP_GAIN)
		{
			expGainRepeatRemaining_ = EXP_GAIN_REPEAT_COUNT;
			expGainRepeatTimer_ = EXP_GAIN_REPEAT_INTERVAL;
		}
		else if (id == SOUND_ID::SE_VICTORY || id == SOUND_ID::SE_DEFEAT)
		{
			activeResultEchoHandle1_ = (id == SOUND_ID::SE_VICTORY) ? victoryEchoHandle1_ : defeatEchoHandle1_;
			activeResultEchoHandle2_ = (id == SOUND_ID::SE_VICTORY) ? victoryEchoHandle2_ : defeatEchoHandle2_;
			resultEchoTimer1_ = RESULT_ECHO_DELAY_1;
			resultEchoTimer2_ = RESULT_ECHO_DELAY_2;
		}
	}
}

void SoundSystem::Stop(SOUND_ID id)
{
	std::lock_guard<std::recursive_mutex> lock(soundMutex_);
	auto it = std::find_if(sounds_.begin(), sounds_.end(),
		[id](const SoundData& s) { return s.id == id; });

	if (it != sounds_.end())
	{
		StopSoundMem(it->handle);
	}
}

void SoundSystem::StopAllBGM(void)
{
	std::lock_guard<std::recursive_mutex> lock(soundMutex_);
	for (auto& sound : sounds_)
	{
		if (sound.type == SOUND_TYPE::BGM)
		{
			StopSoundMem(sound.handle);
		}
	}
}

void SoundSystem::SetMasterVolumeBGM(int volume)
{
	masterVolumeBGM_ = std::clamp(volume, 0, MAX_PERCENT);
	ApplyMasterVolumes();
}

void SoundSystem::SetMasterVolumeSE(int volume)
{
	masterVolumeSE_ = std::clamp(volume, 0, MAX_PERCENT);
	ApplyMasterVolumes();
}

void SoundSystem::SetBgmMuted(bool isMuted)
{
	std::lock_guard<std::recursive_mutex> lock(soundMutex_);
	if (isBgmMuted_ == isMuted)
	{
		return;
	}
	isBgmMuted_ = isMuted;
	ApplyMasterVolumes();
}

bool SoundSystem::IsPlaying(SOUND_ID id)
{
	std::lock_guard<std::recursive_mutex> lock(soundMutex_);
	auto it = std::find_if(sounds_.begin(), sounds_.end(),
		[id](const SoundData& s) { return s.id == id; });

	if (it == sounds_.end()) { return false; }
	return CheckSoundMem(it->handle) == 1;
}

int SoundSystem::ToDxVolume(int percent) const
{
	return percent * DX_MAX_VOLUME / MAX_PERCENT;
}

void SoundSystem::ApplyMasterVolumes(void)
{
	std::lock_guard<std::recursive_mutex> lock(soundMutex_);
	for (auto& sound : sounds_)
	{
		int targetPercent = masterVolumeSE_;

		if (sound.type == SOUND_TYPE::BGM)
		{
			if (isBgmMuted_)
			{
				targetPercent = 0;
			}
			else if (bgmDuckTimer_ > 0.0f)
			{
				targetPercent = static_cast<int>(static_cast<float>(masterVolumeBGM_) * STAGGER_BGM_DUCK_RATIO);
			}
			else
			{
				targetPercent = masterVolumeBGM_;
			}
		}

		ChangeVolumeSoundMem(ToDxVolume(targetPercent), sound.handle);
	}
}

int SoundSystem::GetSoundPriority(SOUND_ID id) const
{
	switch (id)
	{
	case SOUND_ID::SE_ENEMY_STAGGER:
		return 5;

	case SOUND_ID::SE_VICTORY:
	case SOUND_ID::SE_DEFEAT:
	case SOUND_ID::SE_CRITICAL_HIT:
	case SOUND_ID::SE_ARTS_CHARGE:
	case SOUND_ID::SE_ARTS_LOCK:
	case SOUND_ID::SE_ARTS_EXPLOSION:
	case SOUND_ID::SE_LEVEL_UP:
	case SOUND_ID::SE_ZONE_SHRINK:
		return 4;

	case SOUND_ID::SE_PLAYER_DAMAGE:
	case SOUND_ID::SE_BOSS_APPEAR:
	case SOUND_ID::SE_SWORD_HIT:
	case SOUND_ID::SE_FOOTSTEP:
	case SOUND_ID::SE_SPIRIT_SPRING:
	case SOUND_ID::SE_BLESSING_HEAL:
	case SOUND_ID::SE_REWARD_OPEN:
	case SOUND_ID::SE_EXP_GAIN:
	case SOUND_ID::SE_UI_MAIN_SELECT:
	case SOUND_ID::SE_UI_SELECT:
	case SOUND_ID::SE_UI_CANCEL:
		return 3;

	case SOUND_ID::SE_SKILL_CLAW:
	case SOUND_ID::SE_EVADE:
	case SOUND_ID::SE_SWORD_SWING:
	case SOUND_ID::SE_HEAVY_SWORD:
	case SOUND_ID::SE_MIND_SWORD:
	case SOUND_ID::SE_ENEMY_DEATH:
	case SOUND_ID::SE_WEAPON_SWAP:
	case SOUND_ID::SE_MAP_OPEN:
	case SOUND_ID::SE_UI_MOVE:
		return 2;

	default:
		return 1;
	}
}

bool SoundSystem::TryAcquireSeSlot(int priority, float currentTime, SoundData& targetSound)
{
	if ((currentTime - targetSound.lastPlayedTime) < MIN_RETRIGGER_INTERVAL)
	{
		return false;
	}

	int activeCount = 0;
	SoundData* lowestPlaying = nullptr;
	for (auto& s : sounds_)
	{
		if (s.type != SOUND_TYPE::SE || s.handle <= 0 || &s == &targetSound)
		{
			continue;
		}
		if (CheckSoundMem(s.handle) == 1)
		{
			++activeCount;
			if (lowestPlaying == nullptr || s.priority < lowestPlaying->priority)
			{
				lowestPlaying = &s;
			}
		}
	}

	if (activeCount < MAX_CONCURRENT_SE)
	{
		return true;
	}

	if (lowestPlaying != nullptr && priority > lowestPlaying->priority)
	{
		StopSoundMem(lowestPlaying->handle);
		return true;
	}

	return false;
}