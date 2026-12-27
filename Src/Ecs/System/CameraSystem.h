#pragma once

#include "ISystem.h"
#include "../EcsRegistry.h"

struct TransformComponent;
struct CameraComponent;

/// @brief CameraSystemのデータをもとにカメラを更新するシステム
class CameraSystem : public ISystem
{
public:

	/// @brief コンストラクタ 
	CameraSystem(void) = default;

	/// @brief デストラクタ 
	~CameraSystem(void) = default;

	/// @brief カメラを持つすべてのエンティティの座標を計算し、DxLibに適用する
	/// @param registry ECSデータベース
	void Update(EcsRegistry& registry) override;

private:

	/// @brief 追従カメラの更新処理を行う
	/// @param registry ECSデータベース
	/// @param cameraTransform カメラのトランスフォーム
	/// @param camera カメラコンポーネント
	void UpdateTrackingCamera(EcsRegistry& registry, TransformComponent& cameraTransform,
		CameraComponent& camera);

	/// @brief フリーカメラの更新処理を行う
	/// @param cameraTransform カメラのトランスフォーム
	/// @param camera カメラコンポーネント
	void UpdateFreeCamera(TransformComponent& cameraTransform, CameraComponent& camera);

	/// @brief 線分とAABBの交差パラメータt(0.0〜1.0)をスラブ法で求める
	bool IntersectSegmentAabb(
		const VECTOR& rayStart,
		const VECTOR& rayDelta,
		const VECTOR& boxCenter,
		const VECTOR& boxHalfSize,
		float& outT) const;

	/// @brief 注視点からカメラ目標位置へのレイで地面・建物を検査し、手前に寄せたカメラ位置を返す
	VECTOR ResolveCameraObstruction(
		EcsRegistry& registry,
		const VECTOR& lookAtPos,
		const VECTOR& desiredCameraPos) const;

	/// @brief ロックオン対象となる最も画面中央寄りの生存エネミーを検索する
	Entity FindLockOnTarget(
		EcsRegistry& registry,
		const CameraComponent& camera,
		const VECTOR& playerPos) const;

	/// @brief ロックオン入力・追従補間・対象不在時の背後カメラリセットを更新する
	void UpdateLockOnAndReset(
		EcsRegistry& registry,
		CameraComponent& camera,
		const VECTOR& playerPos,
		float deltaTime,
		bool hasManualCameraInput);
};