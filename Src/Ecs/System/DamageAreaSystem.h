#pragma once

#include "ISystem.h"
#include "../EcsRegistry.h"
#include "../../Engine/Physics/Collider/ColliderBase.h"

struct DamageAreaComponent;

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

private:

	/// @brief 対象が指定タグのコライダーを持っているか判定する
	bool HasTargetTag(EcsRegistry& registry, Entity targetEntity, ColliderBase::TAG targetTag) const;

	/// @brief 2点間の距離（2乗）を計算する
	float CalcDistanceSq(const VECTOR& a, const VECTOR& b, bool useCylinderXz) const;

	/// @brief 対象ごとのクールダウン時間を更新する
	void UpdateHitCooldowns(DamageAreaComponent& area, float deltaTime) const;

	/// @brief 対象がクールダウン中（または単発ヒット済み）か調べる
	bool IsCoolingDown(const DamageAreaComponent& area, Entity targetEntity) const;
};
