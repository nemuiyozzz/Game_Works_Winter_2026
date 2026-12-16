#include "PlayerDualAttackState.h"
#include "PlayerIdleState.h"
#include "PlayerEvadeState.h"
#include "PlayerActions.h"

namespace
{
	// 両手同時攻撃の時間・速度倍率関連
	constexpr float DUAL_ATTACK_FALLBACK_DURATION = 2.5f; // アニメ終了判定の保険秒数
	constexpr float DUAL_HIT_START_TIME = 0.10f;          // 武器コライダーをオンにする開始秒数
	constexpr float DUAL_EVADE_CANCEL_TIME = 0.45f;       // 回避キャンセルを許可する開始秒数
	constexpr float DUAL_STEP_SPEED_RATIO = 0.50f;        // 通常移動速度に対する前方踏み込み倍率
	constexpr float DUAL_DECELERATION_RATE = 0.85f;       // 踏み込み速度の減衰率
}

void PlayerDualAttackState::EnterState(PlayerActions& action)
{
	if (action.CheckMoveInput())
	{
		action.ExecuteForwardStep(DUAL_STEP_SPEED_RATIO);
	}
	else
	{
		action.StopHorizontalMovement();
	}

	action.PlayDualSlashAnimation();
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, false);
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, false);
	hasPlayedSwingSe_ = false;
}

std::shared_ptr<IPlayerState> PlayerDualAttackState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	const float currentTimer = action.GetStateTimer();
	const bool isAnimationEnded = action.CheckAnimationEnded();
	const bool isHitActiveWindow = (currentTimer >= DUAL_HIT_START_TIME && !isAnimationEnded);

	// 右手・左手両方の武器コライダーを有効にする
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, isHitActiveWindow);
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, isHitActiveWindow);

	if (!hasPlayedSwingSe_ && currentTimer >= DUAL_HIT_START_TIME)
	{
		hasPlayedSwingSe_ = true;
		action.PlaySwordSwingSound();
	}

	if (currentTimer > DUAL_HIT_START_TIME)
	{
		action.DecelerateHorizontalMovement(DUAL_DECELERATION_RATE);
	}

	if (currentTimer >= DUAL_EVADE_CANCEL_TIME && action.CheckEvadeTriggered())
	{
		if (action.TryConsumeStamina(PlayerActions::COST_EVADE))
		{
			return std::make_shared<PlayerEvadeState>();
		}
	}

	if (isAnimationEnded || currentTimer >= DUAL_ATTACK_FALLBACK_DURATION)
	{
		return std::make_shared<PlayerIdleState>();
	}

	return nullptr;
}

void PlayerDualAttackState::ExitState(PlayerActions& action)
{
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, false);
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, false);
}

IPlayerState::STATE_ID PlayerDualAttackState::GetStateId(void) const
{
	return STATE_ID::DUAL_ATTACK;
}
