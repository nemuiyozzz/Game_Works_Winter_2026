#pragma once

#include "ISystem.h"
#include "../EcsRegistry.h"
#include "../Entity.h"
#include "../Component/PlayerStateComponent.h"
#include <DxLib.h>

/// @brief ステータスの時間経過更新やダメージ・レベルアップ計算を行うシステム
class StatusSystem : public ISystem
{
public:

	/// @brief コンストラクタ
	StatusSystem(void) = default;

	/// @brief デストラクタ
	~StatusSystem(void) override = default;

	/// @brief 無敵時間などのタイマーを更新する
	/// @param registry ECSデータベース
	void Update(EcsRegistry& registry) override;

	/// @brief 攻撃側から防御側へダメージを与え、死亡したかを返す
	/// @param registry ECSデータベース
	/// @param attackerEntity 攻撃側のエンティティID
	/// @param targetEntity ダメージを受ける側のエンティティID
	/// @return ダメージによって対象のHPが0以下になったら true
	static bool ApplyDamage(
		EcsRegistry& registry, Entity attackerEntity, Entity targetEntity);

	/// @brief 指定エンティティに経験値を加算し、必要量に達していればレベルアップさせる
	/// @param registry ECSデータベース
	/// @param targetEntity 経験値を得るエンティティID
	/// @param experienceAmount 獲得する経験値量
	static void AddExperience(
		EcsRegistry& registry, Entity targetEntity, int experienceAmount);

	/// @brief 経験値が足りている場合にレベルアップ処理を行う
	/// @param registry ECSデータベース
	/// @param targetEntity 対象エンティティID
	/// @return レベルアップしたら true
	static bool TryLevelUp(EcsRegistry& registry, Entity targetEntity);

	/// @brief 対象エネミーへ攻撃者から離れる方向のノックバックを適用する
	/// @param registry ECSデータベース
	/// @param targetEntity ノックバックさせるエネミー
	/// @param attackerPos 攻撃者のワールド座標
	/// @param force 初速の大きさ
	/// @param duration ノックバック継続時間（秒）
	static void ApplyKnockback(
		EcsRegistry& registry,
		Entity targetEntity,
		const VECTOR& attackerPos,
		float force,
		float duration);

	/// @brief 中ボス撃破位置に「潜在する力（3択武器報酬）」オーブを生成する
	/// @param registry ECSデータベース
	/// @param position 生成するワールド座標
	static void SpawnMiniBossRewardOrb(
		EcsRegistry& registry,
		const VECTOR& position);

	/// @brief ゲーム内リザルト演出（勝利／敗北）を開始する
	/// @param registry ECSデータベース
	/// @param resultState 開始するリザルト種別
	static void TriggerGameResult(
		EcsRegistry& registry,
		PlayerStateComponent::RESULT_STATE resultState);
};