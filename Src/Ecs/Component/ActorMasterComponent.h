#pragma once

#include "../../Engine/System/ExternalLoader/ActorDataLoader.h"

/// @brief ロード済みアクターマスターデータを保持するシングルトン用コンポーネント
struct ActorMasterComponent
{
	ActorDataLoader::PlayerBinaryData playerData{};		// プレイヤーマスターデータ
	ActorDataLoader::EnemyBinaryData enemyData{};		// エネミーマスターデータ
	ActorDataLoader::EnemyBinaryData miniBossData{};	// 中ボスマスターデータ
	ActorDataLoader::CameraBinaryData cameraData{};		// カメラマスターデータ
	bool isPlayerLoaded = false;						// プレイヤーデータ読込済みフラグ
	bool isEnemyLoaded = false;							// エネミーデータ読込済みフラグ
	bool isMiniBossLoaded = false;                    // 中ボスデータ読込済みフラグ
	bool isCameraLoaded = false;						// カメラデータ読込済みフラグ
};
