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
		ATTACK = 0,                  // 単発攻撃（右）
		ATTACK_CHARGE = 1,           // チャージ攻撃（右）
		ATTACK_CHARGE_PREP = 2,      // チャージ攻撃予備動作（右）
		ATTACK_COMBO_1 = 3,          // コンボ1段目（右）
		ATTACK_COMBO_2 = 4,          // コンボ2段目（右）
		ATTACK_COMBO_3 = 5,          // コンボ3段目（右）
		ATTACK_LEFT = 6,             // 単発攻撃（左）
		ATTACK_LEFT_CHARGE = 7,      // チャージ攻撃（左）
		ATTACK_LEFT_CHARGE_PREP = 8, // チャージ攻撃予備動作（左）
		ATTACK_LEFT_COMBO_1 = 9,     // コンボ1段目（左）
		ATTACK_LEFT_COMBO_2 = 10,    // コンボ2段目（左）
		ATTACK_LEFT_COMBO_3 = 11,    // コンボ3段目（左）
		ATTACK_LEFT_PREP = 12,       // 攻撃予備動作（左）
		ATTACK_PREP = 13,            // 攻撃予備動作（右）
		CLAW_DASH_ATTACK = 14,       // 鉤爪ダッシュ攻撃
		CLAW_SHOT = 15,              // 鉤爪射出
		CRITICAL_HIT = 16,           // 致命の一撃
		DAMAGED = 17,                // 被ダメージ
		DEATH = 18,                  // 死亡
		DODGE_ROLL = 19,             // ローリング回避
		DUAL_SLASH = 20,             // 両手同時斬撃
		GUARD = 21,                  // ガード
		IDLE = 22,                   // 待機
		JUMP = 22,                   // ジャンプ（新モデル未収録のため暫定でIDLEと同番号）
		JUMP_ATTACK = 23,            // ジャンプ攻撃
		PARRY = 24,                  // パリィ
		RUN = 25,                    // 走り
		SPRINT = 26,                 // 疾走
		STAGGER = 27,                // 体勢崩し
		ULTIMATE_ARTS = 28,          // アーツ発動
		ULTIMATE_ARTS_PREP = 29,     // アーツ予備動作
		WALK = 30,                   // 歩き
		WEAPON_SKILL_PREP = 31,      // 武器戦技予備動作
		WEAPON_SKILL_UPPER = 32,     // 武器戦技アッパー
		COUNT = 33                   // 総数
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

	/// @brief 攻撃してきた敵種別に応じた被弾ダメージ量を算出する
	int CalcIncomingEnemyWeaponDamage(EcsRegistry& registry, Entity playerEntity) const;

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

	/// @brief ロビーの円卓との接触および出撃入力を処理する
	/// @param registry ECSデータベース
	/// @param playerEntity プレイヤーエンティティID
	void UpdateSortieInteraction(EcsRegistry& registry, Entity playerEntity);

	/// @brief チュートリアル中の行動達成判定とステップ進行を行う
	/// @param registry ECSデータベース
	/// @param playerEntity プレイヤーエンティティID
	/// @param deltaTime フレーム経過時間
	void UpdateTutorialProgress(EcsRegistry& registry, Entity playerEntity, float deltaTime);

	/// @brief Tab装備インベントリ画面と武器スロット切替を処理する
	/// @param registry ECSデータベース
	/// @param playerEntity プレイヤーエンティティID
	void UpdateInventoryAndWeaponSwitch(EcsRegistry& registry, Entity playerEntity);

	/// @brief Escキーによるタイトル画面戻り確認UIを処理する
	/// @param registry ECSデータベース
	/// @param playerEntity プレイヤーエンティティID
	void UpdateTitleConfirmUi(EcsRegistry& registry, Entity playerEntity);

	/// @brief 聖杯瓶（エスト瓶）によるHP回復入力とクールダウンを処理する
	/// @param registry ECSデータベース
	/// @param playerEntity プレイヤーエンティティID
	/// @param deltaTime フレーム経過時間
	void UpdateFlaskHeal(EcsRegistry& registry, Entity playerEntity, float deltaTime);

	/// @brief 周囲の敵の有無に応じて祝福エフェクトの再生・停止を切り替える
	/// @param registry ECSデータベース
	void UpdateBlessingEffects(EcsRegistry& registry);

	/// @brief 祝福・報酬・インベントリUI用の入力ビットマスクを構築する
	int BuildBlessingInputMask(void) const;

	/// @brief プレイヤーにSoundComponentがあれば指定SEの再生をリクエストする
	void PlayPlayerSe(EcsRegistry& registry, Entity playerEntity, SOUND_ID soundId) const;

	// 統合メニュー・確認ダイアログ用2D当たり判定管理
	bool isMenuUiCollidersReady_ = false; // 2Dコライダー生成済みか
	Entity menuCursorEntity_ = NULL_ENTITY;
	Entity tabIconEntities_[2] = { NULL_ENTITY, NULL_ENTITY };
	Entity invSlotEntities_[6] = { NULL_ENTITY, NULL_ENTITY, NULL_ENTITY, NULL_ENTITY, NULL_ENTITY, NULL_ENTITY };
	Entity systemBtnEntities_[4] = { NULL_ENTITY, NULL_ENTITY, NULL_ENTITY, NULL_ENTITY };
	Entity confirmBtnEntities_[2] = { NULL_ENTITY, NULL_ENTITY };
	int prevMenuMouseX_ = 0;
	int prevMenuMouseY_ = 0;
	bool prevMenuLeftMouse_ = false;

	/// @brief 統合メニュー・確認ダイアログ用の2D当たり判定を初回のみ生成する
	/// @param registry ECSデータベース
	void EnsureMenuUiColliders(EcsRegistry& registry);

	/// @brief 指定エンティティの2Dコライダーの有効・無効を切り替える
	/// @param registry ECSデータベース
	/// @param targetEntity 対象エンティティ
	/// @param isActive 有効なら true、無効なら false
	void SetEntity2DColliderActive(EcsRegistry& registry, Entity targetEntity, bool isActive) const;

	/// @brief 指定エンティティの2Dコライダーがカーソルと衝突中か返す
	/// @param registry ECSデータベース
	/// @param targetEntity 対象エンティティ
	/// @return 衝突中なら true
	bool IsEntity2DColliderHit(EcsRegistry& registry, Entity targetEntity) const;
};