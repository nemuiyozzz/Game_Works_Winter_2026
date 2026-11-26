#pragma once

#include <memory>
#include <DxLib.h>
#include "../../Component/EnemyComponent.h"

class EnemyActionFacade;

/// @brief エネミーステートの基底インターフェースクラス
class IEnemyState
{
public:

	IEnemyState(void) = default;
	virtual ~IEnemyState(void) = default;

	/// @brief ステート開始時の処理を行う
	virtual void EnterState(EnemyActionFacade& action) = 0;

	/// @brief ステート更新処理を行う
	/// @return 遷移先のステート（継続時はnullptr）
	virtual std::shared_ptr<IEnemyState> UpdateState(
		EnemyActionFacade& action, const VECTOR& playerPosition, float deltaTime) = 0;

	/// @brief ステート終了時の処理を行う
	virtual void ExitState(EnemyActionFacade& action) = 0;

	/// @brief 対応するAI_STATE種別を取得する
	virtual EnemyComponent::AI_STATE GetStateId(void) const = 0;
};
