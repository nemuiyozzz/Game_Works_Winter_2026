#pragma once

#include <array>
#include <string>
#include "../Entity.h"

/// @brief プレイヤーの左右各3スロット（計6スロット）の武器を保持する純粋なデータコンポーネント
struct WeaponInventoryComponent
{
	static constexpr int SLOT_COUNT_PER_HAND = 3;

	struct WeaponSlot
	{
		int weaponId = -1;                 // 装備中の武器ID (-1は未装備)
		Entity weaponEntity = NULL_ENTITY; // 生成された武器エンティティ
	};

	std::array<WeaponSlot, SLOT_COUNT_PER_HAND> rightSlots{}; // 右手3スロット
	std::array<WeaponSlot, SLOT_COUNT_PER_HAND> leftSlots{};  // 左手3スロット

	int activeRightIndex = 0; // 現在選択中の右手スロット (0〜2)
	int activeLeftIndex = 0;  // 現在選択中の左手スロット (0〜2)

	// 武器をアタッチするボーン名（キャラのモデルに合わせて変更可能）
	std::wstring rightAttachBoneName = L"mixamorig:RightHandIndex2";
	std::wstring leftAttachBoneName = L"mixamorig:LeftHandIndex2";
	std::wstring rightElbowBoneName = L""; // 右手側の向き算出用ひじボーン名
	std::wstring leftElbowBoneName = L"";  // 左手側の向き算出用ひじボーン名
};
