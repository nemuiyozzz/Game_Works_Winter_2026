#pragma once
#include <Vector>

enum class SOUND_TYPE
{
	NONE,
	BGM,
	SE,
};

enum class SOUND_ID
{
	// BGM
	NONE,
	BGM_TITLE,
	BGM_STAGE,
	BGM_MINI_BOSS,
	BGM_BOSS,
	BGM_LOBBY,
	BGM_RESULT,

	// SE
	SE_UI_SELECT,
	SE_UI_MAIN_SELECT,
	SE_UI_MOVE,
	SE_UI_CANCEL,
	SE_SWORD_SWING,
	SE_SWORD_HIT,
	SE_ARTS_CHARGE,
	SE_ARTS_LOCK,
	SE_ARTS_EXPLOSION,
	SE_BLESSING_HEAL,
	SE_CRITICAL_HIT,
	SE_DEFEAT,
	SE_ENEMY_ATTACK,
	SE_ENEMY_DEATH,
	SE_ENEMY_STAGGER,
	SE_EVADE,
	SE_EXP_GAIN,
	SE_FOOTSTEP,
	SE_JUMP,
	SE_LAND,
	SE_LEVEL_UP,
	SE_MAP_OPEN,
	SE_PLAYER_DAMAGE,
	SE_REWARD_OPEN,
	SE_SKILL_CLAW,
	SE_SPIRIT_SPRING,
	SE_VICTORY,
	SE_WEAPON_SWAP,
	SE_ZONE_SHRINK,
	SE_HEAVY_SWORD,
	SE_MIND_SWORD,
	SE_BOSS_APPEAR,
};

struct SoundRequest
{
	SOUND_ID soundId = SOUND_ID::NONE;
	bool is3D = false;
	float radius = 0.0f;
};

struct SoundComponent
{
	std::vector<SoundRequest> playRequests;
};

inline void RequestSoundPlay(SoundComponent& sound, SOUND_ID id)
{
	sound.playRequests.push_back({ id, false, 0.0f });
}

inline void RequestSoundPlay3D(SoundComponent& sound, SOUND_ID id, float radius = 1000.0f)
{
	sound.playRequests.push_back({ id, true, radius });
}