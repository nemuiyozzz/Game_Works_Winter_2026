#include "../../../Pch.h"
#include "PlayerArtsState.h"
#include "PlayerIdleState.h"
#include "PlayerMoveState.h"
#include "PlayerActions.h"

namespace
{
	constexpr float ARTS_CONSUME_QUICK = 0.7f;          // 即撃ち時のゲージ消費割合（30%残し）
	constexpr float ARTS_CONSUME_FULL = 1.0f;           // フルタメ時のゲージ消費割合
	constexpr float ARTS_STEP_RATIO = 1.2f;             // 発動時の前方踏み込み倍率
	constexpr float ARTS_DECELERATION = 0.85f;          // 発動中の減速率
	constexpr float ARTS_INVINCIBLE_STEP = 0.25f;       // 発動中の無敵維持時間
	constexpr float ARTS_BLAST_TRIGGER_TIME = 0.22f;    // 鉄杭爆発の発生タイミング（秒）
	constexpr float ARTS_QUICK_RADIUS = 38.0f;          // 即撃ち時の爆発半径
	constexpr float ARTS_FULL_RADIUS = 58.0f;           // フルタメ時の爆発半径
	constexpr float ARTS_QUICK_MULTIPLIER = 3.5f;       // 即撃ち時の攻撃力倍率
	constexpr float ARTS_FULL_MULTIPLIER = 5.5f;        // フルタメ時の攻撃力倍率
	constexpr float ARTS_BLAST_FORWARD_OFFSET = 18.0f;  // プレイヤー前方への爆発中心オフセット
	constexpr float ARTS_FALLBACK_DURATION = 2.0f;      // 保険終了秒数
	constexpr float ARTS_ACTIVE_ZOOM_SCALE = 0.68f;     // 発動中のカメラズーム倍率
	constexpr float ARTS_ACTIVE_ZOOM_SPEED = 10.0f;     // 発動中のカメラ補間速度
	constexpr float ARTS_RESET_ZOOM_SPEED = 5.0f;       // 終了後の復帰補間速度
}

PlayerArtsState::PlayerArtsState(bool isFullCharge)
	: isFullCharge_(isFullCharge)
{
}

void PlayerArtsState::EnterState(PlayerActions& action)
{
	action.ConsumeArtsGauge(isFullCharge_ ? ARTS_CONSUME_FULL : ARTS_CONSUME_QUICK);
	action.SetInvincibleTimer(ARTS_INVINCIBLE_STEP);
	action.SetCameraZoomScale(ARTS_ACTIVE_ZOOM_SCALE, ARTS_ACTIVE_ZOOM_SPEED);
	action.SetWeaponsVisible(false);
	action.FaceCameraForward(1.0f);
	action.ExecuteForwardStep(ARTS_STEP_RATIO);
	action.PlayUltimateArtsAnimation();
	hasTriggeredBlast_ = false;
}

std::shared_ptr<IPlayerState> PlayerArtsState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	action.DecelerateHorizontalMovement(ARTS_DECELERATION);
	action.SetInvincibleTimer(ARTS_INVINCIBLE_STEP);
	if (!hasTriggeredBlast_)
	{
		action.FaceCameraForward(0.5f);
	}

	const float timer = action.GetStateTimer();
	if (!hasTriggeredBlast_ && timer >= ARTS_BLAST_TRIGGER_TIME)
	{
		hasTriggeredBlast_ = true;
		const float radius = isFullCharge_ ? ARTS_FULL_RADIUS : ARTS_QUICK_RADIUS;
		const float multiplier = isFullCharge_ ? ARTS_FULL_MULTIPLIER : ARTS_QUICK_MULTIPLIER;
		action.ExecuteUltimateArtsBlast(radius, multiplier, ARTS_BLAST_FORWARD_OFFSET);
	}

	if (action.CheckAnimationEnded() || timer >= ARTS_FALLBACK_DURATION)
	{
		if (action.CheckMoveInput())
		{
			return std::make_shared<PlayerMoveState>();
		}
		return std::make_shared<PlayerIdleState>();
	}

	return nullptr;
}

void PlayerArtsState::ExitState(PlayerActions& action)
{
	action.SetWeaponsVisible(true);
	action.SetCameraZoomScale(1.0f, ARTS_RESET_ZOOM_SPEED);
}

IPlayerState::STATE_ID PlayerArtsState::GetStateId(void) const
{
	return STATE_ID::ARTS;
}
