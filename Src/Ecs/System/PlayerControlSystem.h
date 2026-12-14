#pragma once

#include "ISystem.h"
#include "../EcsRegistry.h"
#include "../Entity.h"
#include "../Component/SoundComponent.h"

/// @brief プレイヤー入力を受け取り、ステートパターンとFacadeを介してエンティティを操作するシステムクラス
class PlayerControlSystem : public ISystem
{
public:

	// プレイヤーのアニメーション種別（Player.mv1 内部アニメーション番号に対応）
	enum class PLAYER_ANIM
	{
		ATTACK = 0,              // 単発攻撃
		ATTACK_CHARGE = 1,       // チャージ攻撃
		ATTACK_CHARGE_PREP = 2,  // チャージ攻撃予備動作
		ATTACK_COMBO_1 = 3,      // コンボ1段目
		ATTACK_COMBO_2 = 4,      // コンボ2段目
		ATTACK_COMBO_3 = 5,      // コンボ3段目
		ATTACK_PREP = 6,         // 攻撃予備動作
		CLAW_DASH_ATTACK = 7,    // 鉤爪ダッシュ攻撃
		CLAW_SHOT = 8,           // 鉤爪射出
		CRITICAL_HIT = 9,        // 致命の一撃
		DAMAGED = 10,            // 被ダメージ
		DEATH = 11,              // 死亡
		DEATH_MOVE = 12,         // 死亡（移動あり）
		DODGE_ROLL = 13,         // ローリング回避
		DUAL_SLASH = 14,         // 両手同時斬撃
		GUARD = 15,              // ガード
		IDLE = 16,               // 待機
		JUMP = 17,               // ジャンプ
		JUMP_ATTACK = 18,        // ジャンプ攻撃
		PARRY = 19,              // パリィ
		RUN = 20,                // 走り
		SPRINT = 21,             // 疾走
		STAGGER = 22,            // 体勢崩し
		ULTIMATE_ARTS = 23,      // アーツ発動
		ULTIMATE_ARTS_PREP = 24, // アーツ予備動作
		WALK = 25,               // 歩き
		COUNT                    // 総数
	};

	/// @brief コンストラクタ 
	PlayerControlSystem(void) = default;

	/// @brief デストラクタ
	~PlayerControlSystem(void) = default;

	/// @brief プレイヤー入力コンポーネントを持つすべてのエンティティを操作する
	/// @param registry ECSデータベース
	void Update(EcsRegistry& registry) override;

	/// @brief プレイヤーのステート更新とスタミナ回復を行う
	/// @param registry ECSデータベース
	/// @param entity 対象のエンティティID
	void UpdatePlayerControl(EcsRegistry& registry, Entity entity);

private:

	/// @brief スタミナの自然回復処理を行う
	/// @param registry ECSデータベース
	/// @param entity 対象のエンティティID
	/// @param deltaTime フレーム経過時間
	void UpdateStaminaRecovery(EcsRegistry& registry, Entity entity, float deltaTime);

	/// @brief 敵からの被弾判定とダメージ適用を行う
	/// @param registry ECSデータベース
	/// @param playerEntity プレイヤーエンティティID
	void CheckDamage(EcsRegistry& registry, Entity playerEntity);

	/// @brief 祝福との接触回復およびレベルアップメニュー入力を処理する
	/// @param registry ECSデータベース
	/// @param playerEntity プレイヤーエンティティID
	/// @param deltaTime フレーム経過時間
	void UpdateBlessingInteraction(
		EcsRegistry& registry, Entity playerEntity, float deltaTime);

	/// @brief 中ボス報酬オーブとの接触および3択入手メニュー入力を処理する
	/// @param registry ECSデータベース
	/// @param playerEntity プレイヤーエンティティID
	void UpdateRewardInteraction(EcsRegistry& registry, Entity playerEntity);

	/// @brief Tab装備インベントリ画面と武器スロット切替を処理する
	/// @param registry ECSデータベース
	/// @param playerEntity プレイヤーエンティティID
	void UpdateInventoryAndWeaponSwitch(EcsRegistry& registry, Entity playerEntity);

	/// @brief Escキーによるタイトル画面戻り確認UIを処理する
	/// @param registry ECSデータベース
	/// @param playerEntity プレイヤーエンティティID
	void UpdateTitleConfirmUi(EcsRegistry& registry, Entity playerEntity);

	/// @brief 祝福・報酬・インベントリUI用の入力ビットマスクを構築する
	int BuildBlessingInputMask(void) const;

	/// @brief プレイヤーにSoundComponentがあれば指定SEの再生をリクエストする
	void PlayPlayerSe(EcsRegistry& registry, Entity playerEntity, SOUND_ID soundId) const;
};