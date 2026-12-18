#include "../../../Pch.h"
#include "PlayerCriticalHitState.h"
#include "PlayerIdleState.h"
#include "PlayerMoveState.h"
#include "PlayerActions.h"

namespace
{
	constexpr float CRITICAL_APPROACH_DISTANCE = 18.0f; // 致命時の敵との間合い
	constexpr float CRITICAL_INVINCIBLE_STEP = 0.25f;   // 毎フレーム維持する無敵時間
	constexpr float CRITICAL_STAGGER_HOLD_STEP = 0.35f; // 毎フレーム維持する敵スタン時間
	constexpr float CRITICAL_ZOOM_SCALE = 0.58f;        // 致命演出中のカメラ距離倍率
	constexpr float CRITICAL_ZOOM_SPEED = 9.0f;         // カメラズーム速度
	constexpr float CRITICAL_RESET_ZOOM_SPEED = 5.0f;   // カメラ復帰速度
	constexpr float CRITICAL_HIT_TIME = 0.55f;          // 致命ダメージ発生タイミング（秒）
	constexpr float CRITICAL_DAMAGE_MULTIPLIER = 4.5f;  // 致命ダメージ倍率
	constexpr float CRITICAL_FALLBACK_DURATION = 2.8f;  // 保険終了時間（秒）
}

PlayerCriticalHitState::PlayerCriticalHitState(Entity targetEnemy)
	: targetEnemy_(targetEnemy)
{
}

void PlayerCriticalHitState::EnterState(PlayerActions& action)
{
	action.StopHorizontalMovement();
	action.AlignToCriticalTarget(targetEnemy_, CRITICAL_APPROACH_DISTANCE);
	action.SetInvincibleTimer(CRITICAL_INVINCIBLE_STEP);
	action.KeepEnemyStaggered(targetEnemy_, CRITICAL_STAGGER_HOLD_STEP);
	action.SetCameraZoomScale(CRITICAL_ZOOM_SCALE, CRITICAL_ZOOM_SPEED);
	action.PlayCriticalHitAnimation();
	hasDealtDamage_ = false;
}

std::shared_ptr<IPlayerState> PlayerCriticalHitState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	action.StopHorizontalMovement();
	action.SetInvincibleTimer(CRITICAL_INVINCIBLE_STEP);
	action.KeepEnemyStaggered(targetEnemy_, CRITICAL_STAGGER_HOLD_STEP);

	const float timer = action.GetStateTimer();
	if (!hasDealtDamage_ && timer >= CRITICAL_HIT_TIME)
	{
		hasDealtDamage_ = true;
		action.ExecuteCriticalHitDamage(targetEnemy_, CRITICAL_DAMAGE_MULTIPLIER);
	}

	if (action.CheckAnimationEnded() || timer >= CRITICAL_FALLBACK_DURATION)
	{
		if (action.CheckMoveInput())
		{
			return std::make_shared<PlayerMoveState>();
		}
		return std::make_shared<PlayerIdleState>();
	}

	return nullptr;
}

void PlayerCriticalHitState::ExitState(PlayerActions& action)
{
	action.ClearEnemyStagger(targetEnemy_);
	action.SetCameraZoomScale(1.0f, CRITICAL_RESET_ZOOM_SPEED);
}

IPlayerState::STATE_ID PlayerCriticalHitState::GetStateId(void) const
{
	return STATE_ID::CRITICAL_HIT;
}
