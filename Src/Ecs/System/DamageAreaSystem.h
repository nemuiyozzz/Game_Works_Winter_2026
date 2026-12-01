#pragma once

#include "ISystem.h"
#include "../EcsRegistry.h"

/// @brief DamageAreaComponentを持つエリアの範囲判定と継続/単発ダメージ処理を行うシステム
class DamageAreaSystem : public ISystem
{
public:

	/// @brief コンストラクタ
	DamageAreaSystem(void) = default;

	/// @brief デストラクタ
	~DamageAreaSystem(void) override = default;

	/// @brief 全ダメージエリアの判定とダメージ適用を更新する
	/// @param registry ECSデータベース
	void Update(EcsRegistry& registry) override;
};
