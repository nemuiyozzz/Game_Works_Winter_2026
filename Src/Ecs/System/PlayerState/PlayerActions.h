#pragma once

#include <DxLib.h>

#include "../../EcsRegistry.h"
#include "../../Entity.h"

/// @brief プレイヤー関連のサブシステム（ECS・入力・アニメーション・物理）を隠蔽し、各ステートへ単一の窓口を提供するFacadeクラス
class PlayerActions
{
public:

	// 攻撃の種別を定義
	enum class ATTACK_HAND
	{
		RIGHT, // 右手武器攻撃
		LEFT   // 左手武器攻撃
	};

	// クローショットのターゲット検索結果
	struct ClawShotTarget
	{
		enum class TARGET_TYPE
		{
			NONE,         // 対象なし（前方へ移動）
			ENEMY,        // 敵にロック
			STAGE_OBJECT  // 地面・壁・オブジェクトにロック
		};

		TARGET_TYPE targetType = TARGET_TYPE::NONE;
		bool hasEnemy = false;
		bool isLargeEnemy = false;
		Entity enemyEntity = NULL_ENTITY;
		VECTOR targetPosition = { 0.0f, 0.0f, 0.0f };
	};

	// アクション別のスタミナ消費量関連
	static constexpr float COST_SPRINT_PER_SECOND = 15.0f; // 戦闘中ダッシュの秒間消費量
	static constexpr float COST_JUMP = 15.0f;              // ジャンプの消費量
	static constexpr float COST_JUMP_ATTACK = 25.0f;       // ジャンプ攻撃の消費量
	static constexpr float COST_ATTACK = 20.0f;            // 地上攻撃1段あたりの消費量
	static constexpr float COST_EVADE = 20.0f;             // 回避ステップの消費量

	/// @brief コンストラクタ
	/// @param registry ECSレジストリ参照
	/// @param entity 操作対象のプレイヤーエンティティ
	PlayerActions(EcsRegistry& registry, Entity entity);

	/// @brief デストラクタ
	~PlayerActions(void) = default;

	/// @brief 移動入力が行われているか確認する
	/// @return 移動入力があればtrue
	bool CheckMoveInput(void) const;

	/// @brief 疾走（ダッシュ）状態が継続中か確認する
	/// @return 疾走中であればtrue
	bool CheckSprintHeld(void) const;

	/// @brief 疾走（スプリント）ボタンが押された瞬間か確認する
	/// @return トリガーされていればtrue
	bool CheckSprintTriggered(void) const;

	/// @brief 疾走（トグル）状態を設定する
	void SetSprinting(bool isSprinting);

	/// @brief 疾走（トグル）状態を取得する
	bool IsSprinting(void) const;

	/// @brief ジャンプ入力がトリガーされたか確認する
	/// @return トリガーされていればtrue
	bool CheckJumpTriggered(void) const;

	/// @brief 攻撃入力がトリガーされたか確認する
	/// @return トリガーされていればtrue
	/// @brief 攻撃（右手）ボタンが押された瞬間か確認する
	bool CheckAttackTriggered(void) const;

	/// @brief 左手攻撃ボタンが押された瞬間か確認する
	bool CheckLeftAttackTriggered(void) const;

	/// @brief 回避入力がトリガーされたか確認する
	/// @return トリガーされていればtrue
	bool CheckEvadeTriggered(void) const;

	/// @brief スキル入力がトリガーされたか確認する
	/// @return トリガーされていればtrue
	bool CheckSkillTriggered(void) const;

	/// @brief スキル入力が押し続けられているか確認する
	/// @return 押し続けられていればtrue
	bool CheckSkillHeld(void) const;

	/// @brief アーツ入力がトリガーされたか確認する
	/// @return トリガーされていればtrue
	bool CheckArtsTriggered(void) const;

	/// @brief アーツ入力が押し続けられているか確認する
	/// @return 押し続けられていればtrue
	bool CheckArtsHeld(void) const;

	/// @brief スキルを使用可能（クールタイム完了）か確認する
	/// @return 使用可能ならtrue
	bool CanUseSkill(void) const;

	/// @brief スキルのクールダウンを開始する
	void StartSkillCooldown(void);

	/// @brief アーツを使用可能（ゲージ満タン）か確認する
	/// @return 使用可能ならtrue
	bool CanUseArts(void) const;

	/// @brief アーツゲージを指定割合消費する
	/// @param consumeRatio 消費割合（0.0〜1.0）
	void ConsumeArtsGauge(float consumeRatio);

	/// @brief 通常移動速度でカメラ基準の移動を行う
	/// @return 移動入力があり移動を実行したらtrue
	bool MoveNormal(void);

	/// @brief 疾走（ダッシュ）速度でカメラ基準の移動を行う
	/// @return 移動入力があり移動を実行したらtrue
	bool MoveSprint(void);

	/// @brief 空中での水平移動を行う（ダッシュ入力に応じて速度自動切替）
	void MoveInAir(void);

	/// @brief 回避ステップの初速を適用する（入力方向、無ければ正面方向）
	void ExecuteEvadeStep(void);

	/// @brief 攻撃時の前方踏み込み初速を適用する
	/// @param forwardSpeedRatio 通常移動速度に対する前方踏み込み速度の倍率
	void ExecuteForwardStep(float forwardSpeedRatio);

	/// @brief 水平方向（X, Z）の速度を指定倍率で減衰させる
	/// @param decelerationRate 減衰率（0.0〜1.0）
	void DecelerateHorizontalMovement(float decelerationRate);

	/// @brief 水平方向（X, Z）の移動を即座に停止させる
	void StopHorizontalMovement(void);

	/// @brief ジャンプの跳躍初速を適用する
	void ExecuteJumpVelocity(void);

	/// @brief 空中からの急降下速度を適用する
	/// @param downwardSpeedRatio ジャンプ力に対する急降下速度の倍率
	void ExecuteDownwardDive(float downwardSpeedRatio);

	/// @brief 地面に接地しているか確認する
	/// @return 接地していればtrue
	bool CheckGrounded(void) const;

	/// @brief スタミナを消費できるか判定し、可能なら消費する
	/// @param cost 消費するスタミナ量
	/// @return 消費に成功したらtrue
	bool TryConsumeStamina(float cost);

	/// @brief 指定した手（右手・左手）に装備中の武器の消費スタミナを取得する
	/// @param hand 取得対象の手（RIGHT / LEFT）
	/// @return 武器の消費スタミナ（未装備時はCOST_ATTACK）
	float GetWeaponStaminaCost(ATTACK_HAND hand) const;

	/// @brief 戦闘中（周囲のエネミーに発見されている状態）か確認する
	/// @return 発見されていればtrue
	bool CheckInCombat(void) const;

	/// @brief ロビーステージ滞在中（武器非表示・攻撃不可）か確認する
	/// @return ロビーモード中ならtrue
	bool CheckIsLobbyMode(void) const;

	/// @brief チュートリアル中に回避が許可されているか確認する
	bool CanTutorialEvade(void) const;

	/// @brief チュートリアル中に通常攻撃が許可されているか確認する
	bool CanTutorialAttack(void) const;

	/// @brief チュートリアル中にスキルが許可されているか確認する
	bool CanTutorialSkill(void) const;

	/// @brief チュートリアル中にアーツが許可されているか確認する
	bool CanTutorialArts(void) const;

	/// @brief 回避の無敵時間を設定する
	/// @param invincibleTime 設定する無敵秒数
	void SetInvincibleTimer(float invincibleTime);

	/// @brief 剣の攻撃判定コライダーの有効・無効を切り替える
	/// @param isActive 有効にするならtrue
	void SetWeaponColliderActive(ATTACK_HAND hand, bool isActive);

	/// @brief 装備中の両手武器モデルの表示・非表示を切り替える
	/// @param isVisible 表示するならtrue
	void SetWeaponsVisible(bool isVisible);

	/// @brief 現在のステート経過時間を取得する
	/// @return 経過秒数
	float GetStateTimer(void) const;

	/// @brief コンボ段数と先行入力フラグを初期化する
	/// @param comboStep 設定するコンボ段数
	void SetupComboStep(int comboStep);

	/// @brief 次段コンボの先行入力フラグを記録する
	/// @param isBuffered 先行入力されたらtrue
	void SetNextComboBuffered(bool isBuffered);

	/// @brief 次段コンボが先行入力されているか確認する
	/// @return 先行入力されていればtrue
	bool CheckNextComboBuffered(void) const;

	/// @brief 現在再生中のアニメーションが終了したか確認する
	/// @return 終了していればtrue
	bool CheckAnimationEnded(void) const;

	/// @brief 右手と左手に同じ種別の武器を装備しているか判定する
	/// @return 両手攻撃が可能ならtrue
	bool CheckCanDualWield(void) const;

	/// @brief 待機アニメーションを再生する
	void PlayIdleAnimation(void);

	/// @brief 通常移動アニメーションを再生する
	void PlayMoveAnimation(void);

	/// @brief 疾走アニメーションを再生する
	void PlaySprintAnimation(void);

	/// @brief ジャンプアニメーションを再生する
	void PlayJumpAnimation(void);

	/// @brief ジャンプ攻撃アニメーションを再生する
	void PlayJumpAttackAnimation(void);

	/// @brief 回避アニメーションを再生する
	void PlayEvadeAnimation(void);

	/// @brief コンボ段階と手に応じた攻撃アニメーションを再生する
	/// @param hand 攻撃する手
	/// @param comboStep コンボの段数
	void PlayAttackComboAnimation(ATTACK_HAND hand, int comboStep);

	/// @brief 両手同時攻撃アニメーションを再生する
	void PlayDualSlashAnimation(void);

	/// @brief クローショット射出アニメーションを再生する
	void PlayClawShotAnimation(void);

	/// @brief クローダッシュ攻撃アニメーションを再生する
	void PlayClawDashAttackAnimation(void);

	/// @brief アーツ予備動作アニメーションとチャージ音を再生する
	void PlayUltimateArtsPrepAnimation(void);

	/// @brief アーツのフルタメ成立（2段階目ロック）時のSEを再生する
	void PlayUltimateArtsLockSound(void);

	/// @brief 足音SEを再生する
	void PlayFootstepSound(void);

	/// @brief 剣の素振りSEを再生する
	void PlaySwordSwingSound(void);

	/// @brief 現在再生中アニメーションの進行割合（0.0〜1.0）を取得する
	float GetAnimationProgress(void) const;

	/// @brief アーツ発動アニメーションを再生する
	void PlayUltimateArtsAnimation(void);

	/// @brief 致命の一撃アニメーションを再生する
	void PlayCriticalHitAnimation(void);

	/// @brief プレイヤーの前方向単位ベクトルを取得する
	/// @return 前方向単位ベクトル（水平XZ）
	VECTOR GetForwardDirection(void) const;

	/// @brief クローショットのロック先または前方移動先を検索する
	/// @param maxRange 最大射程距離
	/// @return ターゲット情報
	ClawShotTarget FindClawShotTarget(float maxRange) const;

	/// @brief 長押しエイム時にカメラ正面レイから敵・地面・オブジェクトを検索する
	/// @param maxRange 最大射程距離
	/// @return ターゲット情報
	ClawShotTarget FindClawShotAimTarget(float maxRange) const;

	/// @brief クローエイムの照準状態を設定する
	/// @param isAiming エイム中ならtrue
	/// @param target 現在の照準ターゲット情報
	void SetClawAimState(bool isAiming, const ClawShotTarget& target);

	/// @brief 指定座標の方向へプレイヤーの向きを向ける
	/// @param targetPos 向きたい目標座標
	void FaceTowardsPoint(const VECTOR& targetPos);

	/// @brief カメラの向いている水平方向へプレイヤーの向きを合わせる
	/// @param smoothness 回転補間率（1.0で即座に向く）
	void FaceCameraForward(float smoothness = 0.35f);

	/// @brief クローワイヤーの描画状態を設定する
	/// @param isActive 描画するならtrue
	/// @param targetPos ワイヤー先端座標
	void SetClawWireState(bool isActive, const VECTOR& targetPos);

	/// @brief 目標座標へ高速移動させる
	/// @param targetPos 目標座標
	/// @param moveSpeed 移動速度
	/// @param arrivalDistance 到達とみなす距離
	/// @return 到達していればtrue
	bool MoveTowardsPoint(const VECTOR& targetPos, float moveSpeed, float arrivalDistance);

	/// @brief 対象エネミーをプレイヤー前方へ引き寄せる
	/// @param enemyEntity 引き寄せるエネミー
	/// @param pullSpeed 引き寄せ速度
	/// @param stopDistance プレイヤーからの停止距離
	void PullEnemyTowardsPlayer(Entity enemyEntity, float pullSpeed, float stopDistance);

	/// @brief クロー移動中のジャンプ抜け慣性跳躍を実行する
	void ExecuteClawJumpBoost(void);

	/// @brief 致命の一撃中、対象エネミーの体勢崩し時間を最低指定秒数まで維持する
	/// @param enemyEntity 対象エネミー
	/// @param minDuration 維持する最低残り秒数
	void KeepEnemyStaggered(Entity enemyEntity, float minDuration);

	/// @brief 致命の一撃終了時に対象エネミーの体勢崩し状態を解除して復帰させる
	/// @param enemyEntity 対象エネミー
	void ClearEnemyStagger(Entity enemyEntity);

	/// @brief アーツ「襲撃の楔」の範囲爆発・高威力ダメージ・強制怯みを実行する
	/// @param radius 爆発半径
	/// @param damageMultiplier 攻撃力倍率
	/// @param forwardOffset プレイヤー前方へのオフセット距離
	void ExecuteUltimateArtsBlast(float radius, float damageMultiplier, float forwardOffset);

	/// @brief カメラの演出ズーム距離倍率を設定する
	/// @param distanceScale 通常距離に対する倍率（1.0で標準）
	/// @param lerpSpeed 補間速度
	void SetCameraZoomScale(float distanceScale, float lerpSpeed);

	/// @brief カメラのエイム時ローカルオフセット（x:右, y:上下, z:前後）を設定する
	/// @param localOffset 目標ローカルオフセット
	/// @param lerpSpeed 補間速度
	void SetCameraAimOffset(const VECTOR& localOffset, float lerpSpeed);

	/// @brief 周囲にいる致命の一撃可能な敵（体勢崩し中）を検索する
	/// @param maxDistance 発動可能な最大距離
	/// @return 対象エネミーID（見つからなければNULL_ENTITY）
	Entity FindCriticalTarget(float maxDistance) const;

	/// @brief 致命の一撃用にプレイヤーを敵の正面間合いへ整列させる
	/// @param enemyEntity 対象エネミー
	/// @param approachDistance 敵との間合い距離
	void AlignToCriticalTarget(Entity enemyEntity, float approachDistance);

	/// @brief 致命の一撃の確定ダメージと撃破処理を実行する
	/// @param enemyEntity 対象エネミー
	/// @param damageMultiplier 攻撃力倍率
	void ExecuteCriticalHitDamage(Entity enemyEntity, float damageMultiplier);
	
	/// @brief ダメージアニメーションを再生する
	void PlayDamageAnimation(void);

private:

	// サブシステム参照関連
	EcsRegistry& registry_; // ECSレジストリ参照
	Entity entity_;         // プレイヤーエンティティID

	/// @brief カメラの向きを基準とした移動速度と回転を適用する内部処理
	/// @param moveSpeed 適用する移動速度
	/// @return 移動入力があり速度を適用したらtrue
	bool ApplyCameraRelativeMovement(float moveSpeed);

	/// @brief 入力方向ベクトルを取得する内部処理
	/// @return 正規化された入力方向ベクトル
	VECTOR GetInputMoveDirection(void) const;

	/// @brief ステージ・建物・壁モデルに対するレイキャスト交点を検索する
	bool FindStageRayHit(
		const VECTOR& rayStart,
		const VECTOR& rayEnd,
		const VECTOR& playerPos,
		float minRange,
		float maxRange,
		VECTOR& outHitPos,
		float& outRayDist) const;

	/// @brief CameraComponentから現在のカメラ位置と視線方向ベクトルを算出する
	/// @param outCamPos カメラワールド座標の出力先
	/// @param outRayDir 正規化されたカメラ前方方向ベクトルの出力先
	/// @return カメラ情報が取得できたらtrue
	bool CalcCameraAimRay(VECTOR& outCamPos, VECTOR& outRayDir) const;
};