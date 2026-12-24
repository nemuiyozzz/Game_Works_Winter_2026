#include "../../../Pch.h"
#include "PlayerClawAimState.h"
#include "PlayerClawShotState.h"
#include "PlayerEvadeState.h"
#include "PlayerIdleState.h"

namespace
{
	constexpr float CLAW_AIM_MAX_RANGE = 320.0f;    // 長押しエイムの最大射程
	constexpr float CLAW_QUICK_TAP_TIME = 0.16f;   // 短押しと判定する最大保持秒数
	constexpr float CLAW_AIM_DECELERATION = 0.85f; // エイム中の減速率
	constexpr float CLAW_AIM_ZOOM_SCALE = 0.15f;   // エイム中のカメラズーム倍率
	constexpr float CLAW_AIM_ZOOM_SPEED = 6.0f;    // エイム中のカメラ補間速度
	constexpr float CLAW_RESET_ZOOM_SPEED = 5.0f;  // 通常距離へ戻る補間速度
	const VECTOR CLAW_AIM_CAMERA_OFFSET = VGet(1.5f, 5.0f, 1.0f); // 右横前オフセット（高さ維持）
}

void PlayerClawAimState::EnterState(PlayerActions& action)
{
	action.PlayIdleAnimation();
	aimTarget_ = action.FindClawShotAimTarget(CLAW_AIM_MAX_RANGE);
	action.SetClawAimState(false, aimTarget_);
}

std::shared_ptr<IPlayerState> PlayerClawAimState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	action.DecelerateHorizontalMovement(CLAW_AIM_DECELERATION);

	const float timer = action.GetStateTimer();
	const bool isLongHold = (timer >= CLAW_QUICK_TAP_TIME);

	if (isLongHold)
	{
		action.SetCameraZoomScale(CLAW_AIM_ZOOM_SCALE, CLAW_AIM_ZOOM_SPEED);
		action.SetCameraAimOffset(CLAW_AIM_CAMERA_OFFSET, CLAW_AIM_ZOOM_SPEED);
		aimTarget_ = action.FindClawShotAimTarget(CLAW_AIM_MAX_RANGE);
		action.SetClawAimState(true, aimTarget_);
		action.FaceCameraForward(0.5f);

		// 長押しエイム中に回避入力でキャンセル（クールタイム消費なし）
		if (action.CheckEvadeTriggered())
		{
			if (action.TryConsumeStamina(PlayerActions::COST_EVADE))
			{
				return std::make_shared<PlayerEvadeState>();
			}
			return std::make_shared<PlayerIdleState>();
		}
	}

	if (!action.CheckSkillHeld())
	{
		if (isLongHold)
		{
			return std::make_shared<PlayerClawShotState>(aimTarget_);
		}
		const auto quickTarget = action.FindClawShotTarget(CLAW_AIM_MAX_RANGE);
		return std::make_shared<PlayerClawShotState>(quickTarget);
	}

	return nullptr;
}

void PlayerClawAimState::ExitState(PlayerActions& action)
{
	PlayerActions::ClawShotTarget emptyTarget{};
	action.SetClawAimState(false, emptyTarget);
	action.SetCameraZoomScale(1.0f, CLAW_RESET_ZOOM_SPEED);
	action.SetCameraAimOffset(VGet(0.0f, 0.0f, 0.0f), CLAW_RESET_ZOOM_SPEED);
}

IPlayerState::STATE_ID PlayerClawAimState::GetStateId(void) const
{
	return STATE_ID::CLAW_AIM;
}
