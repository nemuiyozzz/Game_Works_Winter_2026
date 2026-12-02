#include "PlayerJumpAttackState.h"
#include "PlayerIdleState.h"

void PlayerJumpAttackState::EnterState(PlayerActions& action)
{
	// ジャンプ力に対する急降下速度の倍率
	constexpr float JUMP_ATTACK_DIVE_RATIO = 1.5f;

	action.ExecuteDownwardDive(JUMP_ATTACK_DIVE_RATIO);

	// 右手武器のコライダーを有効化
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, true);
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, true);

	// ジャンプ攻撃アニメーションを再生
	action.PlayJumpAttackAnimation();
}

std::shared_ptr<IPlayerState> PlayerJumpAttackState::UpdateState(
	PlayerActions& action, float /*deltaTime*/)
{
	constexpr float JUMP_ATTACK_FALLBACK_DURATION = 2.5f; // アニメ終了判定の保険秒数
	const bool isAnimationEnded = action.CheckAnimationEnded();

	// アニメーション再生中のみ両手武器コライダーを有効にする
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, !isAnimationEnded);
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, !isAnimationEnded);

	if (action.CheckGrounded())
	{
		action.StopHorizontalMovement();

		if (isAnimationEnded || action.GetStateTimer() >= JUMP_ATTACK_FALLBACK_DURATION)
		{
			return std::make_shared<PlayerIdleState>();
		}
	}

	return nullptr;
}

void PlayerJumpAttackState::ExitState(PlayerActions& action)
{
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, false);
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, false);
}

IPlayerState::STATE_ID PlayerJumpAttackState::GetStateId(void) const
{
	return STATE_ID::JUMP_ATTACK;
}