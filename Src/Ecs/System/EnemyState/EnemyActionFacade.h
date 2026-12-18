#pragma once

#include <DxLib.h>
#include "../../EcsRegistry.h"
#include "../../Entity.h"
#include "../../Component/EnemyComponent.h"
#include "../../Component/SoundComponent.h"

/// @brief エネミー関連のサブシステムを隠蔽し、AIシステムへ単一の窓口を提供するFacadeクラス
class EnemyActionFacade
{
public:

	/// @brief コンストラクタ
	/// @param registry ECSレジストリ参照
	/// @param enemyEntity 操作対象のエネミーエンティティ
	EnemyActionFacade(EcsRegistry& registry, Entity enemyEntity);

	/// @brief デストラクタ
	~EnemyActionFacade(void) = default;

	/// @brief スポーン座標の初期記録とタイマー更新を行う
	/// @param deltaTime フレーム経過時間
	void UpdateTimersAndInitializeHome(float deltaTime);

	/// @brief エネミーが死亡しているか確認する
	/// @return HPが0以下ならtrue
	bool CheckDead(void) const;

	/// @brief 現在のAIステートを取得する
	/// @return 現在のAI_STATE
	EnemyComponent::AI_STATE GetCurrentState(void) const;

	/// @brief AIステートを変更し、経過タイマーをリセットする
	/// @param nextState 遷移先のAI_STATE
	void ChangeState(EnemyComponent::AI_STATE nextState);

	/// @brief 現在のステート経過時間を取得する
	/// @return 経過秒数
	float GetStateTimer(void) const;

	/// @brief プレイヤー発見フラグを設定する
	/// @param isDetected 発見状態ならtrue
	void SetPlayerDetected(bool isDetected);

	/// @brief 攻撃クールダウンタイマーを設定する
	/// @param cooldownTime クールダウン秒数
	void SetAttackCooldown(float cooldownTime);

	/// @brief 未発見時の前方扇形視野内にプレイヤーがいるか判定する
	/// @param playerPosition プレイヤーのワールド座標
	/// @return 扇形視野内にいればtrue
	bool CheckPlayerInConeVision(const VECTOR& playerPosition) const;

	/// @brief 発見後の球状（360度）アグロ範囲内にプレイヤーがいるか判定する
	/// @param playerPosition プレイヤーのワールド座標
	/// @return 球状範囲内にいればtrue
	bool CheckPlayerInSphericalAggro(const VECTOR& playerPosition) const;

	/// @brief 攻撃可能距離内にプレイヤーがいるか判定する（クールダウン不問）
	/// @param playerPosition プレイヤーのワールド座標
	/// @return 攻撃距離内ならtrue
	bool CheckInAttackRange(const VECTOR& playerPosition) const;

	/// @brief 攻撃可能距離内にプレイヤーがおり、クールダウンが完了しているか判定する
	/// @param playerPosition プレイヤーのワールド座標
	/// @return 攻撃開始可能ならtrue
	bool CheckCanStartAttack(const VECTOR& playerPosition) const;

	/// @brief 初期スポーン位置へ帰還完了したか判定する
	/// @return 初期位置付近に到着していればtrue
	bool CheckArrivedAtHome(void) const;

	/// @brief プレイヤーの座標へ向かって移動・回転する
	/// @param playerPosition プレイヤーのワールド座標
	void MoveTowardsPlayer(const VECTOR& playerPosition);

	/// @brief 初期スポーン位置へ向かって移動・回転する
	void MoveTowardsHome(void);

	/// @brief 水平方向（X, Z）の移動速度をゼロに停止させる
	void StopHorizontalMovement(void);

	/// @brief 待機中の索敵用にモデルをY軸回転させる
	/// @param deltaTime フレーム経過時間
	/// @param angularSpeedRad 回転速度（ラジアン/秒）
	void RotateSearch(float deltaTime, float angularSpeedRad);

	/// @brief 移動せずに指定座標の方向へモデルをY軸回転させる
	/// @param targetPosition 目標ワールド座標
	void FaceTarget(const VECTOR& targetPosition);

	/// @brief デバッグ用の索敵範囲（未発見時は扇形、発見時は球状）を描画する
	void DrawDebugVisionRange(void) const;

	/// @brief 指定したエネミーアニメーションを再生する
	/// @param animType 再生するアニメーション種別
	/// @param isLoop ループ再生するか
	/// @param blendTime ブレンド時間（秒）
	void PlayAnimation(EnemyComponent::ENEMY_ANIM animType, bool isLoop, float blendTime = 0.2f);

	/// @brief 現在再生中のアニメーションと異なる場合のみ再生を切り替える
	void PlayAnimationIfNotPlaying(EnemyComponent::ENEMY_ANIM animType, bool isLoop, float blendTime = 0.2f);

	/// @brief 現在のアニメーションが終了したか判定する
	bool CheckAnimationEnded(void) const;

	/// @brief 装備中の武器コライダーの有効/無効を切り替える
	/// @param isActive trueで攻撃判定ON、falseでOFF
	/// @param isRightHand trueで右手、falseで左手
	void SetWeaponActive(bool isActive, bool isRightHand = true);

	/// @brief プレイヤーとの水平距離（XZ）を取得する
	float GetDistanceToPlayer(const VECTOR& playerPosition) const;

	/// @brief エネミーの現在の正面方向ベクトル（正規化済み）を取得する
	VECTOR GetForwardDirection(void) const;

	/// @brief プレイヤーへ向かって指定倍率の移動速度で移動・回転する
	void MoveTowardsPlayerWithMultiplier(const VECTOR& playerPosition, float speedMultiplier);

	/// @brief 現在の正面方向へ指定速度で前進（踏み込み・突進）させる
	void MoveForwardWithSpeed(float speed);

	/// @brief ボス前方に範囲ダメージエリア（衝撃波・念動遠隔攻撃等）を生成する
	void SpawnBossAreaAttack(float forwardOffset, float radius, float damageMultiplier, float duration = 0.2f);

	/// @brief エネミーの現在位置から3D空間のSEを再生リクエストする
	void PlaySe3D(SOUND_ID id, float radius = 500.0f);

	/// @brief 念動力攻撃中に右手武器をボーンから切り離して前方へ飛ばし・回転させる
	void UpdateTelekinesisRightWeapon(float progress, float maxRange, int motionType);

	/// @brief 念動力攻撃終了後に右手武器のボーン追従とローカル姿勢を元に戻す
	void ResetRightWeaponAttachment(void);

	/// @brief HPが半分以下になった際、未発動であれば確定遠距離攻撃フラグを消費してtrueを返す
	bool CheckAndConsumeHalfHpTelekinesisTrigger(void);

private:

	// サブシステム参照関連
	EcsRegistry& registry_; // ECSレジストリ参照
	Entity enemyEntity_;    // エネミーエンティティID

	/// @brief 指定した目標座標へ向かって水平移動とY軸回転を行う内部処理
	/// @param targetPosition 目標ワールド座標
	void MoveTowardsPosition(const VECTOR& targetPosition);
};