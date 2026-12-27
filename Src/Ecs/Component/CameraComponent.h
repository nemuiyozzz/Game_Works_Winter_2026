#pragma once

#include <DxLib.h>

#include "../../Ecs/Entity.h"

/// @brief カメラのモード
enum class CAMERA_MODE
{
	TRACKING, // 追従カメラ
	FREE,     // フリーカメラ
};

/// @brief カメラの追従設定や視野角を保持するコンポーネント
struct CameraComponent
{
	// モード関連
	CAMERA_MODE mode = CAMERA_MODE::TRACKING;      // 現在のカメラモード

	// 追従カメラ関連
	Entity targetEntity = NULL_ENTITY;
	VECTOR targetOffset = VGet(0.0f, 50.0f, 0.0f); // 注視点のズレ
	float distance = 300.0f;                       // ターゲットからの距離

	// 共通・回転関連
	float angleH = 0.0f;                           // 水平角度
	float angleV = 15.0f * (DX_PI_F / 180.0f);     // 垂直角度
	float rotationSpeed = 0.05f;                   // カメラの回転速度
	bool isCursorLocked = true;                    // マウスを画面中央に固定するか

	// フリーカメラ関連
	float freeMoveSpeed = 2.0f;                    // フリーカメラの通常移動速度

	// 描画設定関連
	float fov = 60.0f * (DX_PI_F / 180.0f);
	float nearZ = 1.0f;
	float farZ = 20000.0f;

	// アーツ等の演出ズーム補間関連
	float currentDistanceScale = 1.0f; // 現在の距離倍率
	float targetDistanceScale = 1.0f;  // 目標の距離倍率
	float distanceLerpSpeed = 8.0f;    // 距離倍率の補間速度

	// エイム時の肩越しオフセット補間関連（x:右, y:上下, z:前後）
	VECTOR currentAimOffset = { 0.0f, 0.0f, 0.0f }; // 現在のエイムオフセット
	VECTOR targetAimOffset = { 0.0f, 0.0f, 0.0f };  // 目標のエイムオフセット
	float aimOffsetLerpSpeed = 8.0f;                // オフセット補間速度

	// ガタつき防止用の追従・遮蔽距離スムージング状態
	bool hasSmoothedState = false;                  // 補間座標が初期化済みか
	VECTOR smoothedTargetPos = { 0.0f, 0.0f, 0.0f }; // 補間後のターゲット座標
	float smoothedObstructionDist = 300.0f;         // 補間後のカメラ距離

	// ロックオン・カメラリセット関連
	Entity lockOnTarget = NULL_ENTITY;                  // ロックオン中の敵エンティティ
	bool isCameraResetting = false;                     // 背後リセット補間中か
	float resetTargetAngleH = 0.0f;                     // リセット目標の水平角
	float resetTargetAngleV = 15.0f * (DX_PI_F / 180.0f); // リセット目標の垂直角
};