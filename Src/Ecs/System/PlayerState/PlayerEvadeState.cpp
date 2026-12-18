#include "PlayerEvadeState.h"
#include "PlayerIdleState.h"

namespace
{
	// 回避アクションの持続時間・減速関連
	constexpr float EVADE_FALLBACK_DURATION = 1.40f; // アニメ終了判定の保険秒数
	constexpr float EVADE_INVINCIBLE_TIME = 0.35f;  // 回避開始からの無敵持続時間
	constexpr float EVADE_DECELERATION = 0.50f;     // 回避後半の減速率
}

void PlayerEvadeState::EnterState(PlayerActions& action)
{
	action.SetInvincibleTimer(EVADE_INVINCIBLE_TIME);
	action.ExecuteEvadeStep();
	action.PlayEvadeAnimation();
}

std::shared_ptr<IPlayerState> PlayerEvadeState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	const float currentTimer = action.GetStateTimer();

	if (currentTimer >= EVADE_INVINCIBLE_TIME)
	{
		action.DecelerateHorizontalMovement(EVADE_DECELERATION);
	}

	if (action.CheckAnimationEnded() || currentTimer >= EVADE_FALLBACK_DURATION)
	{
		return std::make_shared<PlayerIdleState>();
	}

	return nullptr;
}

void PlayerEvadeState::ExitState(PlayerActions& action)
{
}

IPlayerState::STATE_ID PlayerEvadeState::GetStateId(void) const
{
	return STATE_ID::EVADE;
}