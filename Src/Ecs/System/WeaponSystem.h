#pragma once

#include "ISystem.h"
#include "../EcsRegistry.h"
#include "../Entity.h"
#include "../../Engine/System/ExternalLoader/WeaponDataLoader.h"

/// @brief プレイヤーの武器インベントリ（左右各3スロット）と武器エンティティを管理するシステム
class WeaponSystem : public ISystem
{
public:

	WeaponSystem(void) = default;
	~WeaponSystem(void) override = default;

	/// @brief 毎フレームの武器スロット・装備エンティティ同期
	void Update(EcsRegistry& registry) override;

private:

	/// @brief 武器エンティティを生成し、指定ボーンへアタッチする
	Entity CreateAndAttachWeapon(
		EcsRegistry& registry,
		Entity ownerEntity,
		const WeaponDataLoader::WeaponBinaryData& data,
		bool isRightHand);

	/// @brief 指定スロットの武器エンティティを同期する
	void SyncHandSlot(
		EcsRegistry& registry,
		Entity ownerEntity,
		const WeaponDataLoader::LoadedWeaponData& masterData,
		int weaponId,
		Entity& inOutWeaponEntity,
		bool isRightHand);
};
