#pragma once

#include <array>

/// @brief 中ボス撃破時にドロップする「潜在する力（3択武器報酬）」のデータを保持するコンポーネント
struct RewardDropComponent
{
	static constexpr int CHOICE_COUNT = 3;

	std::array<int, CHOICE_COUNT> candidateWeaponIds = { -1, -1, -1 }; // 3つの武器ID候補
};
