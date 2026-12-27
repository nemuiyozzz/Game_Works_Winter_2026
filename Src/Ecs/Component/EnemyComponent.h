#pragma once

#include <memory>
#include <DxLib.h>

class IEnemyState;

/// @brief エネミーのAI状態や索敵・追跡パラメータを保持するコンポーネント
struct EnemyComponent
{
	// エネミー種別（使用するステート群の切り替え用）
	enum class ENEMY_TYPE
	{
		NORMAL,    // 雑魚エネミー
		MINI_BOSS, // 中ボス
		BOSS       // ボス（大ボス）
	};

	// エネミーの行動状態種別
	enum class AI_STATE
	{
		IDLE,   // 未発見
		CHASE,  // 発見・交戦中
		ATTACK, // 攻撃中
		RETURN  // 初期位置への帰還中
	};

	// エネミー内部アニメーション種別（モデル内のアニメーション番号に対応）
	enum class ENEMY_ANIM
	{
		ATTACK_SHIELD    = 0, // 盾攻撃（雑魚）
		ATTACK_SLASH     = 1, // 斬撃攻撃（雑魚）
		BOSS_ATTACK      = 0, // 攻撃（中ボス）
		BOSS_ATTACK_PREP = 1, // 攻撃予備動作（中ボス）
		DAMAGED          = 2, // 被ダメージ
		DEATH            = 3, // 死亡
		IDLE             = 4, // 待機
		ROAR             = 5, // 咆哮
		RUN              = 6, // 走り
		WALK             = 7, // 歩き

		// 大ボス（鈴玉狩り）専用アニメーション
		BOSS_DASH = 8,
		BOSS_PARRIED_1,
		BOSS_STAGGER,
		BOSS_SLASH_DELAY_PREP,
		BOSS_SLASH_DELAY,
		BOSS_MELEE_COMBO_1,
		BOSS_MELEE_COMBO_2,
		BOSS_MELEE_COMBO_3,
		BOSS_THRUST_PREP,
		BOSS_THRUST,
		BOSS_TELEKINESIS_SLASH_PREP,
		BOSS_TELEKINESIS_SLASH_1,
		BOSS_TELEKINESIS_SLASH_2,
		BOSS_TELEKINESIS_SLASH_3,
		BOSS_TELEKINESIS_DRILL_PREP,
		BOSS_TELEKINESIS_DRILL,
		BOSS_TELEKINESIS_THROW,
		BOSS_SHIELD_SLAM_PREP,
		BOSS_SHIELD_SLAM,
		BOSS_SHOULDER_TACKLE_PREP,
		BOSS_SHOULDER_TACKLE,
		BOSS_GRAB_PREP,
		BOSS_GRAB,
	};

	// 種別・現在ステートインスタンス
	ENEMY_TYPE enemyType = ENEMY_TYPE::NORMAL;      // 敵種別
	std::shared_ptr<IEnemyState> stateInstance;     // 実行中のステートインスタンス

	// 状態・タイマー関連
	AI_STATE currentState = AI_STATE::IDLE; // 現在の行動状態
	bool isPlayerDetected = false;          // プレイヤー発見フラグ
	float stateTimer = 0.0f;                // 現在ステートの経過時間
	float attackCooldownTimer = 0.0f;       // 攻撃後のクールダウンタイマー
	float hpBarDisplayTimer = 0.0f;         // 頭上HPバーの表示残り時間（秒）

	// 体勢崩し（致命の一撃受付）関連
	float poise = 100.0f;                   // 現在の体勢値
	float maxPoise = 100.0f;                // 最大体勢値
	float staggerTimer = 0.0f;              // 体勢崩し中の残り時間（0より大きければ致命可能）

	// ノックバック関連
	float knockbackTimer = 0.0f;                 // ノックバック残り時間（秒）
	VECTOR knockbackVelocity = { 0.0f, 0.0f, 0.0f }; // ノックバック速度ベクトル

	// 索敵・交戦維持範囲関連
	float sightDistance = 300.0f;  // 未発見時の前方索敵距離
	float sightHalfAngle = 35.0f;  // 未発見時の前方視野角の半分
	float aggroRadius = 250.0f;    // 発見後の交戦維持半径
	float attackRange = 60.0f;     // 攻撃を開始する距離

	// 移動・帰還パラメータ関連
	VECTOR homePosition = { 0.0f, 0.0f, 0.0f }; // スポーン時の初期位置
	float moveSpeed = 65.0f;                    // 追跡・帰還時の移動速度
	bool isHomeInitialized = false;             // 初期位置の記録完了フラグ

	// 黒紫の霧出現演出関連
	float spawnEffectTimer = 0.0f;    // スポーンからの経過時間（秒）
	float spawnEffectDuration = 4.2f; // 完全に実体化するまでの時間（秒）
	bool hasSpawnedMist = false;      // 周囲の黒紫霧パーティクルを発生済みか
	bool hasUsedHalfHpTelekinesis = false; // 大ボスのHP半分以下時確定遠距離攻撃を使用済みか

	// 死亡アニメーション終了後の消滅管理関連
	bool isDeathSequenceStarted = false; // 死亡アニメーション・無敵化を開始済みか
	bool isDeathRewardGranted = false;   // 撃破経験値・報酬オーブを付与済みか
};