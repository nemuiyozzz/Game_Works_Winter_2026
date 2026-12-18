#include "PlayerAttackComboState.h"
#include "PlayerIdleState.h"
#include "PlayerEvadeState.h"

namespace
{
	// コンボ攻撃のフレーム時間・速度倍率関連
	constexpr float ATTACK_FALLBACK_DURATION = 2.5f; // アニメ終了判定の保険秒数
	constexpr float ATTACK_HIT_START_TIME = 0.08f;   // 剣の当たり判定が発生する秒数
	constexpr float COMBO_BUFFER_START_TIME = 0.20f; // 次段の先行入力を受け付ける開始秒数
	constexpr float EVADE_CANCEL_START_TIME = 0.35f; // 回避キャンセルを許可する開始秒数
	constexpr float ATTACK_STEP_SPEED_RATIO = 0.45f; // 通常移動速度に対する前方踏み込み倍率
	constexpr float STEP_DECELERATION_RATE = 0.85f;  // 踏み込み速度の減衰率
}

PlayerAttackComboState::PlayerAttackComboState(PlayerActions::ATTACK_HAND hand, int comboStep)
	: hand_(hand)
	, currentStep_(comboStep)
	, hasPlayedSwingSe_(false)
{
}
void PlayerAttackComboState::EnterState(PlayerActions& action)
{
	action.SetupComboStep(currentStep_);
	if (action.CheckMoveInput())
	{
		action.ExecuteForwardStep(ATTACK_STEP_SPEED_RATIO);
	}
	else
	{
		action.StopHorizontalMovement();
	}
	action.PlayAttackComboAnimation(hand_, currentStep_);
	action.SetWeaponColliderActive(hand_, true);
	hasPlayedSwingSe_ = false;
}

std::shared_ptr<IPlayerState> PlayerAttackComboState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	const float currentTimer = action.GetStateTimer();
	const bool isAnimationEnded = action.CheckAnimationEnded();

	// 攻撃アニメーション再生中かつ発生タイミング以降のみ武器コライダーを有効にする
	const bool isHitActiveWindow = (currentTimer >= ATTACK_HIT_START_TIME && !isAnimationEnded);
	action.SetWeaponColliderActive(hand_, isHitActiveWindow);

	if (!hasPlayedSwingSe_ && currentTimer >= ATTACK_HIT_START_TIME)
	{
		hasPlayedSwingSe_ = true;
		action.PlaySwordSwingSound();
	}

	if (currentTimer > ATTACK_HIT_START_TIME)
	{
		action.DecelerateHorizontalMovement(STEP_DECELERATION_RATE);
	}

	if (currentTimer >= COMBO_BUFFER_START_TIME && currentStep_ < MAX_COMBO_STEP)
	{
		bool isComboTriggered = (hand_ == PlayerActions::ATTACK_HAND::RIGHT)
			? action.CheckAttackTriggered()
			: action.CheckLeftAttackTriggered();
		if (isComboTriggered)
		{
			action.SetNextComboBuffered(true);
		}
	}

	if (currentTimer >= EVADE_CANCEL_START_TIME && action.CheckEvadeTriggered())
	{
		if (action.TryConsumeStamina(PlayerActions::COST_EVADE))
		{
			return std::make_shared<PlayerEvadeState>();
		}
	}

	if (isAnimationEnded || currentTimer >= ATTACK_FALLBACK_DURATION)
	{
		if (action.CheckNextComboBuffered())
		{
			if (action.TryConsumeStamina(action.GetWeaponStaminaCost(hand_)))
			{
				return std::make_shared<PlayerAttackComboState>(hand_, currentStep_ + 1);
			}
		}
		return std::make_shared<PlayerIdleState>();
	}

	return nullptr;
}

void PlayerAttackComboState::ExitState(PlayerActions& action)
{
	action.SetWeaponColliderActive(hand_, false);
}

IPlayerState::STATE_ID PlayerAttackComboState::GetStateId(void) const
{
	return STATE_ID::ATTACK_COMBO;
}