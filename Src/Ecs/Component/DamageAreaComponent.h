#pragma once

#include <vector>
#include "../Entity.h"
#include "../../Engine/Physics/Collider/ColliderBase.h"

/// @brief ダメージエリアの判定方式や対象・ダメージ間隔を保持するコンポーネント
struct DamageAreaComponent
{
	// ダメージ判定モード
	enum class AREA_MODE
	{
		DAMAGE_INSIDE,  // 範囲の「内側」にいる対象にダメージ（攻撃判定・毒沼・罠など）
		DAMAGE_OUTSIDE, // 範囲の「外側」にいる対象にダメージ（バトルロイヤルの収縮ゾーンなど）
	};

	// 対象ごとの次回ダメージまでの待機時間
	struct HitCooldown
	{
		Entity entity = NULL_ENTITY;
		float remainingTime = 0.0f;
	};

	AREA_MODE areaMode = AREA_MODE::DAMAGE_INSIDE;          // 内側/外側の判定モード
	ColliderBase::TAG targetTag = ColliderBase::TAG::PLAYER; // ダメージを与える対象のタグ
	Entity ownerEntity = NULL_ENTITY;                        // 発生元（攻撃力参照・自爆防止用）

	// 範囲・形状関連
	float radius = 300.0f;     // 判定半径
	bool useCylinderXz = true; // trueならY座標を無視した水平円（円柱）で判定

	// ダメージ・間隔関連
	int fixedDamage = 5;              // 固定ダメージ（0以下ならownerのattackPowerを参照）
	float damageInterval = 1.0f;      // 継続ダメージの間隔（秒）。0以下で1回のみヒット
	bool causesInstantStagger = false;// 命中した敵を即座に体勢崩し（スタン）にするか

	// 寿命管理関連
	bool isPermanent = false; // trueなら時間経過で消滅しない（ステージ常設ゾーン用）
	bool isActive = true;     // 有効/無効フラグ
	float activeTimer = 0.0f; // 一時エリアの残り時間（isPermanent == false時に使用）

	// 対象ごとのクールダウンリスト
	std::vector<HitCooldown> hitCooldowns;
};
