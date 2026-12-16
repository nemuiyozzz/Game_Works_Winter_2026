#include "../../../Pch.h"
#include "PlayerArtsPrepState.h"
#include "PlayerArtsState.h"
#include "PlayerActions.h"

namespace
{
	constexpr float ARTS_PREP_INVINCIBLE_STEP = 0.2f; // 毎フレーム更新する無敵時間
	constexpr float ARTS_FULL_CHARGE_TIME = 0.5f;     // フルタメ成立時間（秒）
	constexpr float ARTS_MAX_PREP_TIME = 3.0f;        // 自動発動までの最大タメ時間（秒）
	constexpr float ARTS_PREP_FACE_SMOOTHNESS = 0.5f; // タメ中のカメラ正面追従補間率
	constexpr float ARTS_PREP_ZOOM_SCALE = 0.55f;     // タメ中のカメラズーム倍率
	constexpr float ARTS_PREP_ZOOM_SPEED = 6.0f;      // タメ中のカメラ補間速度
	constexpr float ARTS_RESET_ZOOM_SPEED = 5.0f;     // 通常距離へ戻る補間速度
}

void PlayerArtsPrepState::EnterState(PlayerActions& action)
{
	action.StopHorizontalMovement();
	action.SetInvincibleTimer(ARTS_PREP_INVINCIBLE_STEP);
	action.SetCameraZoomScale(ARTS_PREP_ZOOM_SCALE, ARTS_PREP_ZOOM_SPEED);
	action.SetWeaponsVisible(false);
	action.FaceCameraForward(1.0f);
	action.PlayUltimateArtsPrepAnimation();
	hasPlayedLockSound_ = false;
}

std::shared_ptr<IPlayerState> PlayerArtsPrepState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	action.StopHorizontalMovement();
	action.SetInvincibleTimer(ARTS_PREP_INVINCIBLE_STEP);
	action.FaceCameraForward(ARTS_PREP_FACE_SMOOTHNESS);

	const float timer = action.GetStateTimer();
	if (!hasPlayedLockSound_ && timer >= ARTS_FULL_CHARGE_TIME)
	{
		hasPlayedLockSound_ = true;
		action.PlayUltimateArtsLockSound();
	}

	if (timer >= ARTS_MAX_PREP_TIME)
	{
		return std::make_shared<PlayerArtsState>(true);
	}

	if (!action.CheckArtsHeld() && timer >= 0.08f)
	{
		const bool isFullCharge = (timer >= ARTS_FULL_CHARGE_TIME);
		return std::make_shared<PlayerArtsState>(isFullCharge);
	}

	return nullptr;
}

void PlayerArtsPrepState::ExitState(PlayerActions& action)
{
	action.SetWeaponsVisible(true);
	action.SetCameraZoomScale(1.0f, ARTS_RESET_ZOOM_SPEED);
}

IPlayerState::STATE_ID PlayerArtsPrepState::GetStateId(void) const
{
	return STATE_ID::ARTS_PREP;
}
