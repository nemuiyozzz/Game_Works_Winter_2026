#pragma once

#include "../../Engine/System/ExternalLoader/WeaponDataLoader.h"

/// @brief ロード済み武器マスターデータを保持するシングルトン用コンポーネント
struct WeaponMasterComponent
{
	WeaponDataLoader::LoadedWeaponData data; // 武器マスターデータ群
};
