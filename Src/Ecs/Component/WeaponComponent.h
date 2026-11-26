#pragma once

#include "../../Engine/System/ExternalLoader/WeaponDataLoader.h"
#include "../Entity.h"

/// @brief 生成された武器エンティティが保持する武器パラメータコンポーネント
struct WeaponComponent
{
	int weaponId = -1;                                     // 武器ID
	WEAPON_TYPE weaponType = WEAPON_TYPE::COLOSSAL_WEAPON; // 武器種
	float attackMultiplier = 1.0f;                         // 攻撃力倍率
	float staminaCost = 15.0f;                             // 消費スタミナ
	Entity ownerEntity = NULL_ENTITY;                      // 所有者エンティティ
	bool isRightHand = true;                               // 右手装備か
};
