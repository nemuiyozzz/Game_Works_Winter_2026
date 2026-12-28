#pragma once

#include <memory>
#include "../System/PlayerState/IPlayerState.h"

/// @brief プレイヤーの現在ステートとスタミナ・コンボ情報を保持するコンポーネント
struct PlayerStateComponent
{
	// ステート・コンボ管理関連
	std::shared_ptr<IPlayerState> currentState = nullptr; // 現在のステートインスタンス
	float stateTimer = 0.0f;                              // 現在ステートの経過時間
	int comboStep = 0;                                    // 現在のコンボ段数
	bool isNextComboBuffered = false;                     // 次段コンボの先行入力フラグ

	// スタミナ管理関連
	float stamina = 100.0f;                 // 現在のスタミナ
	float maxStamina = 100.0f;              // 最大スタミナ
	float staminaRecoveryRate = 25.0f;      // 秒間のスタミナ自然回復量
	float staminaRecoveryDelayTimer = 0.0f; // スタミナ消費後の回復開始待機タイマー

	// 祝福・レベルアップメニュー関連
	bool isTouchingBlessing = false;        // 現在祝福に触れているか
	bool wasTouchingBlessing = false;       // 前フレームに祝福へ触れていたか
	bool isBlessingSealed = false;          // 周囲に敵がいるため祝福が封印されているか
	bool isBlessingMenuOpen = false;        // レベルアップメニューを開いているか
	int blessingMenuIndex = 0;              // 選択中項目（0:レベルアップ, 1:閉じる）
	int prevBlessingInputMask = 0;          // 前フレームのメニュー入力ビットマスク
	float levelUpNoticeTimer = 0.0f;        // レベルアップ通知の表示残り時間（秒）
	bool isFullMapOpen = false;             // 全体マップを開いているか
	bool prevMapKeyPressed = false;         // 前フレームのマップキー押下状態

	// 報酬（潜在する力・3択）＆インベントリUI関連
	Entity touchingRewardEntity = NULL_ENTITY; // 現在触れている報酬オーブ
	bool isRewardMenuOpen = false;             // 報酬3択画面を開いているか
	int rewardMenuIndex = 0;                   // 選択中の報酬インデックス（0〜2）
	int prevRewardInputMask = 0;               // 前フレームの報酬メニュー入力マスク
	bool isInventoryOpen = false;              // 装備インベントリ画面(Tab)を開いているか
	int inventoryCursorRow = 0;                // カーソル行（0:右手, 1:左手）
	int inventoryCursorCol = 0;                // カーソル列（0〜2）
	int inventorySelectedRow = -1;             // 入れ替え元選択中の行（-1で未選択）
	int inventorySelectedCol = -1;             // 入れ替え元選択中の列
	int prevInventoryInputMask = 0;            // 前フレームのインベントリ入力マスク
	bool prevTabPressed = false;               // 前フレームのTab/Menuキー押下状態
	bool prevDpadLeftPressed = false;          // 前フレームの十字キー左
	bool prevDpadRightPressed = false;         // 前フレームの十字キー右

	// 統合メニュータブ種別
	enum class MENU_TAB
	{
		INVENTORY = 0, // インベントリ
		SYSTEM,        // 設定・タイトルへ戻る
		COUNT          // タブ総数
	};

	MENU_TAB currentMenuTab = MENU_TAB::INVENTORY; // 現在表示中のメニュータブ
	int systemMenuIndex = 0;                       // システムタブ内の選択カーソル（0〜3）
	bool prevMenuTabLeftPressed = false;           // 前フレームのF1/LB押下状態
	bool prevMenuTabRightPressed = false;          // 前フレームのF2/RB押下状態
	bool isAudioConfigRequested = false;           // 音量設定シーンを開くリクエストフラグ
	bool isDisplayConfigRequested = false;         // 画面設定シーンを開くリクエストフラグ
	bool isKeyConfigRequested = false;             // キー設定シーンを開くリクエストフラグ

	// タイトル戻り確認UI関連
	bool isTitleConfirmOpen = false;           // Escキーのタイトル戻り確認UIを開いているか
	int titleConfirmIndex = 1;                 // 選択項目（0:はい, 1:いいえ）
	int prevTitleConfirmInputMask = 0;         // 前フレームの確認UI入力マスク
	bool prevEscPressed = false;               // 前フレームのEscキー押下状態

	// スキル（クローショット）関連
	float skillCooldownTimer = 0.0f;            // 現在のスキルクールダウン残り時間（秒）
	float skillMaxCooldown = 8.0f;              // スキルの最大クールダウン時間（秒）
	bool isClawAiming = false;                  // 長押しエイム選択中か
	int clawAimTargetType = 0;                  // 0:範囲外/なし, 1:敵, 2:地面/オブジェクト
	VECTOR clawAimTargetPos = { 0.0f, 0.0f, 0.0f }; // エイム中の照準ターゲット座標
	bool isClawWireActive = false;              // クローワイヤー描画中か
	VECTOR clawWireTargetPos = { 0.0f, 0.0f, 0.0f }; // ワイヤー先端座標

	// アーツ（襲撃の楔）関連
	float artsGauge = 100.0f;               // 現在のアーツゲージ（0〜100）
	float maxArtsGauge = 100.0f;            // 最大アーツゲージ
	float artsChargeRatePerSecond = 2.5f;   // 秒間の自然回復量

	// 連続発動防止クールダウン（秒）
	float spiritSpringCooldown = 0.0f;      

	// 疾走（スプリント）関連
	bool isSprinting = false;               // 疾走トグル状態フラグ

	// 聖杯瓶（回復）関連
	int flaskCount = 3;                     // 現在の聖杯瓶残り回数
	int maxFlaskCount = 3;                  // 聖杯瓶の最大所持回数
	float flaskCooldownTimer = 0.0f;        // 連続使用防止クールダウン（秒）

	// ダメージエリアに入っているかどうか
	bool isInDamageArea = false;

	// ゲーム内リザルト演出関連
	enum class RESULT_STATE
	{
		NONE,
		VICTORY,
		DEFEAT
	};

	RESULT_STATE resultState = RESULT_STATE::NONE; // 現在のリザルト状態
	float resultElapsedTime = 0.0f;                // リザルト開始からの経過時間（秒）
	bool isResultTransitionStarted = false;        // タイトル遷移を開始済みか
	bool isLeftHandAttacking = false;              // 直近の攻撃が左手武器によるものか
	bool isLobbyMode = false;                      // ロビーステージ滞在中か（武器非表示・攻撃不可）
	bool isTouchingRoundtable = false;             // 円卓の出撃判定に触れているか
	bool isSortieRequested = false;                // 円卓からの出撃遷移がリクエストされたか
	bool isTouchingTutorialDoor = false;           // ロビー扉のチュートリアル判定に触れているか
	bool isTutorialRequested = false;              // チュートリアルステージ遷移がリクエストされたか

	// チュートリアル進行管理関連
	enum class TUTORIAL_STEP
	{
		MOVE = 0,          // 移動
		EVADE,             // 回避
		ATTACK,            // 通常攻撃
		SKILL,             // スキル（鉤爪）
		ARTS,              // アーツ
		DEFEAT_ENEMY,      // 雑魚敵を倒す
		DAMAGE_AREA_DEATH, // ダメージエリア収縮による死亡体験
		COMPLETED          // 完了（ロビー帰還待ち）
	};

	bool isTutorialMode = false;                         // チュートリアルステージ滞在中か
	TUTORIAL_STEP tutorialStep = TUTORIAL_STEP::MOVE;    // 現在のチュートリアル段階
	float tutorialStepTimer = 0.0f;                      // 現ステップ内の経過・移動積算タイマー
	bool isReturnToLobbyRequested = false;               // チュートリアル終了後のロビー帰還リクエスト
};