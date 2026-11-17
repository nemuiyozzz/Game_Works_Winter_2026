#include "PlayerDamageState.h"
#include "PlayerIdleState.h"
#include "PlayerActions.h"
#include "../../System/PlayerControlSystem.h"

void PlayerDamageState::EnterState(PlayerActions& action)
{
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::RIGHT, false);
	action.SetWeaponColliderActive(PlayerActions::ATTACK_HAND::LEFT, false);

	action.PlayDamageAnimation();

	action.ExecuteForwardStep(-1.5f);

	action.SetInvincibleTimer(1.5f);
}

std::shared_ptr<IPlayerState> PlayerDamageState::UpdateState(
	PlayerActions& action, float deltaTime)
{
	action.DecelerateHorizontalMovement(0.9f);


	if (action.CheckAnimationEnded())
	{
		return std::make_shared<PlayerIdleState>();
	}

	return nullptr;
}

void PlayerDamageState::ExitState(PlayerActions& action)
{
	action.StopHorizontalMovement();
}