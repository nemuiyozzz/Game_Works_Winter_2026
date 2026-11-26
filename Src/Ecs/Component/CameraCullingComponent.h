#pragma once

/// @brief カメラの境界内判定の結果と判定用サイズを保持するコンポーネント
struct CameraCullingComponent
{
	bool isInCameraView = true;		// カメラの視界に入っているか
	float boundsRadius = 100.0f;	// 視界判定用の半径
};