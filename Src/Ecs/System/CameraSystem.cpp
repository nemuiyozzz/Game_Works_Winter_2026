#include "../../Pch.h"
#include "CameraSystem.h"
#include "../Component/TransformComponent.h"
#include "../Component/CameraComponent.h"
#include "../Component/CollisionComponent.h"
#include "../Component/EnemyComponent.h"
#include "../Component/StatusComponent.h"
#include "../Component/PlayerStateComponent.h"
#include "../../Engine/Physics/Collider/ColliderModel.h"
#include "../../Engine/Physics/Collider/ColliderBox.h"
#include "../../Engine/System/Input/KeyConfInputManager.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "../../../Libs/ImGui/imgui.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
	// カメラ角度・感度関連
	constexpr float MOUSE_SENSITIVITY_SCALE = 0.01f;                // マウス感度の基本倍率
	constexpr float MAX_ANGLE_VERTICAL = 80.0f * (DX_PI_F / 180.0f); // 追従時の最大仰角
	constexpr float MIN_ANGLE_VERTICAL = -20.0f * (DX_PI_F / 180.0f);// 追従時の最小俯角

	// フリーカメラ角度制限関連
	constexpr float FREE_MAX_ANGLE_VERTICAL = DX_PI_F / 2.0f - 0.01f;  // フリー時の最大角度
	constexpr float FREE_MIN_ANGLE_VERTICAL = -DX_PI_F / 2.0f + 0.01f; // フリー時の最小角度

	// フリーカメラ移動・ズーム倍率関連
	constexpr float DASH_SPEED_MULTIPLIER = 5.0f;   // Shift押下時の加速倍率
	constexpr float WHEEL_ZOOM_MULTIPLIER = 25.0f;  // ホイール回転時のズーム速度倍率
	constexpr float MIDDLE_PAN_MULTIPLIER = 0.5f;   // 中ボタンドラッグ時の平行移動倍率

	// カメラ地形・建物遮蔽回避・スムージング関連
	constexpr float CAMERA_WALL_MARGIN = 12.0f;     // 壁・地面手前に残す余白距離
	constexpr float MIN_CAMERA_DISTANCE = 15.0f;    // カメラが近づける最小距離
	constexpr float TARGET_SMOOTH_XZ_SPEED = 25.0f; // ターゲットXZ追従補間速度
	constexpr float TARGET_SMOOTH_Y_SPEED = 12.0f;  // ターゲットY（段差吸収）補間速度
	constexpr float OBSTRUCT_IN_SPEED = 22.0f;      // 障害物で近づくときの補間速度
	constexpr float OBSTRUCT_OUT_SPEED = 8.0f;      // 障害物を抜けて戻る時の補間速度

	// ロックオン・カメラリセット関連
	constexpr float LOCK_ON_MAX_DISTANCE = 450.0f;                  // ロックオン開始の最大距離
	constexpr float LOCK_ON_BREAK_DISTANCE = 550.0f;                // 自動解除される最大距離
	constexpr float LOCK_ON_MIN_FORWARD_DOT = 0.2f;                 // 画面前方判定の最小内積
	constexpr float LOCK_ON_ANGLE_LERP_SPEED = 10.0f;               // ロックオン中のカメラ追従補間速度
	constexpr float LOCK_ON_LOOK_PITCH_OFFSET = 8.0f * (DX_PI_F / 180.0f); // 少し見下ろす角度補正
	constexpr float CAMERA_RESET_ANGLE_V = 15.0f * (DX_PI_F / 180.0f);     // リセット時の標準垂直角
	constexpr float CAMERA_RESET_LERP_SPEED = 10.0f;                // リセット補間速度
	constexpr float CAMERA_RESET_FINISH_EPS = 0.01f;                // リセット完了とみなす角度差
	constexpr float MANUAL_INPUT_CANCEL_EPS = 0.05f;                // 手動入力でリセット解除する閾値
}

bool CameraSystem::IntersectSegmentAabb(
	const VECTOR& rayStart,
	const VECTOR& rayDelta,
	const VECTOR& boxCenter,
	const VECTOR& boxHalfSize,
	float& outT) const
{
	float tMin = 0.0f;
	float tMax = 1.0f;

	const float starts[3] = { rayStart.x, rayStart.y, rayStart.z };
	const float deltas[3] = { rayDelta.x, rayDelta.y, rayDelta.z };
	const float mins[3] = {
		boxCenter.x - boxHalfSize.x,
		boxCenter.y - boxHalfSize.y,
		boxCenter.z - boxHalfSize.z
	};
	const float maxs[3] = {
		boxCenter.x + boxHalfSize.x,
		boxCenter.y + boxHalfSize.y,
		boxCenter.z + boxHalfSize.z
	};

	for (int i = 0; i < 3; ++i)
	{
		if (std::fabsf(deltas[i]) < 1e-6f)
		{
			if (starts[i] < mins[i] || starts[i] > maxs[i])
			{
				return false;
			}
		}
		else
		{
			const float invD = 1.0f / deltas[i];
			float t1 = (mins[i] - starts[i]) * invD;
			float t2 = (maxs[i] - starts[i]) * invD;
			if (t1 > t2)
			{
				std::swap(t1, t2);
			}
			tMin = (std::max)(tMin, t1);
			tMax = (std::min)(tMax, t2);
			if (tMin > tMax)
			{
				return false;
			}
		}
	}

	outT = tMin;
	return true;
}

VECTOR CameraSystem::ResolveCameraObstruction(
	EcsRegistry& registry,
	const VECTOR& lookAtPos,
	const VECTOR& desiredCameraPos) const
{
	const VECTOR rayDelta = VSub(desiredCameraPos, lookAtPos);
	const float desiredDist = VSize(rayDelta);
	if (desiredDist <= MIN_CAMERA_DISTANCE)
	{
		return desiredCameraPos;
	}

	float bestDist = desiredDist;
	auto entities = registry.GetEntitiesWith<CollisionComponent>();
	for (Entity entity : entities)
	{
		const auto& colComp = registry.GetComponent<CollisionComponent>(entity);
		for (const auto& collider : colComp.colliders)
		{
			if (collider == nullptr || !collider->IsActive())
			{
				continue;
			}
			const auto tag = collider->GetCollisionTag();
			if (tag != ColliderBase::TAG::STAGE &&
				tag != ColliderBase::TAG::BUILDING &&
				tag != ColliderBase::TAG::WALL)
			{
				continue;
			}

			if (collider->GetShapeType() == ColliderBase::SHAPE::MODEL)
			{
				const auto* modelCol = static_cast<const ColliderModel*>(collider.get());
				const int modelHandle = modelCol->GetModelHandle();
				if (modelHandle == -1)
				{
					continue;
				}
				const MV1_COLL_RESULT_POLY hit =
					MV1CollCheck_Line(modelHandle, -1, lookAtPos, desiredCameraPos);
				if (hit.HitFlag != 0 && !modelCol->IsExcludedFrame(hit.FrameIndex))
				{
					const float hitDist = VSize(VSub(hit.HitPosition, lookAtPos));
					if (hitDist < bestDist)
					{
						bestDist = hitDist;
					}
				}
			}
			else if (collider->GetShapeType() == ColliderBase::SHAPE::BOX)
			{
				const auto* boxCol = static_cast<const ColliderBox*>(collider.get());
				float hitT = 1.0f;
				if (IntersectSegmentAabb(
					lookAtPos,
					rayDelta,
					boxCol->GetWorldCenter(),
					VScale(boxCol->GetSize(), 0.5f),
					hitT))
				{
					const float hitDist = desiredDist * hitT;
					if (hitDist < bestDist)
					{
						bestDist = hitDist;
					}
				}
			}
		}
	}

	if (bestDist < desiredDist)
	{
		const float clampedDist = (std::max)(MIN_CAMERA_DISTANCE, bestDist - CAMERA_WALL_MARGIN);
		const VECTOR rayDir = VScale(rayDelta, 1.0f / desiredDist);
		return VAdd(lookAtPos, VScale(rayDir, clampedDist));
	}
	return desiredCameraPos;
}

void CameraSystem::Update(EcsRegistry& registry)
{
	auto cameras = registry.GetEntitiesWith<TransformComponent, CameraComponent>();

	for (Entity cameraEntity : cameras)
	{
		TransformComponent& cameraTransform =
			registry.GetComponent<TransformComponent>(cameraEntity);
		CameraComponent& camera =
			registry.GetComponent<CameraComponent>(cameraEntity);

		if (KeyConfInputManager::GetInstance().IsTriggerDown(L"DEBUG_GUI"))
		{
			camera.isCursorLocked = false;
			SetMouseDispFlag(true);
		}

		if (camera.mode == CAMERA_MODE::TRACKING)
		{
			UpdateTrackingCamera(registry, cameraTransform, camera);
		}
		else if (camera.mode == CAMERA_MODE::FREE)
		{
			UpdateFreeCamera(cameraTransform, camera);
		}
	}
}

void CameraSystem::UpdateTrackingCamera(EcsRegistry& registry,
	TransformComponent& cameraTransform, CameraComponent& camera)
{
	bool isAnyMenuOpen = false;
	if (camera.targetEntity != NULL_ENTITY &&
		registry.HasComponent<PlayerStateComponent>(camera.targetEntity))
	{
		const auto& pState = registry.GetComponent<PlayerStateComponent>(camera.targetEntity);
		isAnyMenuOpen = pState.isInventoryOpen ||
			pState.isBlessingMenuOpen ||
			pState.isRewardMenuOpen ||
			pState.isTitleConfirmOpen ||
			pState.isFullMapOpen;
	}

	Vector2F mouseMovement = { 0.0f, 0.0f };
	Vector2F rightStickInput = { 0.0f, 0.0f };

	if (isAnyMenuOpen)
	{
		// メニュー・統合メニュー表示中はマウス固定を解除し、Pad操作中でなければカーソルを表示する
		if (!KeyConfInputManager::GetInstance().IsUsingGamepad() &&
			GetMouseDispFlag() == FALSE)
		{
			SetMouseDispFlag(TRUE);
		}
	}
	else
	{
		if (camera.isCursorLocked)
		{
			mouseMovement =
				KeyConfInputManager::GetInstance().GetMouseVelocityAndFixCenter();
		}
		rightStickInput = KeyConfInputManager::GetInstance().GetRIghtStick();
	}

	VECTOR targetPosition = VGet(0.0f, 0.0f, 0.0f);

	if (camera.targetEntity != NULL_ENTITY &&
		registry.HasComponent<TransformComponent>(camera.targetEntity))
	{
		TransformComponent& targetTransformComponent =
			registry.GetComponent<TransformComponent>(camera.targetEntity);
		targetPosition = targetTransformComponent.position;
	}

	// 演出用カメラ距離倍率・ターゲット座標の滑らかな補間
	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();

	// 入力量を統合（どちらも右入力でカメラが右を向く）
	float horizontalAngleAmount = -((mouseMovement.x_ * MOUSE_SENSITIVITY_SCALE) + rightStickInput.x_);
	float verticalAngleAmount = (mouseMovement.y_ * MOUSE_SENSITIVITY_SCALE) + (-rightStickInput.y_);
	const bool hasManualCameraInput =
		(std::fabsf(horizontalAngleAmount) > MANUAL_INPUT_CANCEL_EPS) ||
		(std::fabsf(verticalAngleAmount) > MANUAL_INPUT_CANCEL_EPS);

	UpdateLockOnAndReset(registry, camera, targetPosition, deltaTime, hasManualCameraInput);

	if (camera.lockOnTarget == NULL_ENTITY && !camera.isCameraResetting)
	{
		// 回転速度をかけて角度を更新
		camera.angleH += horizontalAngleAmount * camera.rotationSpeed;
		camera.angleV += verticalAngleAmount * camera.rotationSpeed;
	}

	// 垂直角度の制限
	if (camera.angleV > MAX_ANGLE_VERTICAL)
	{
		camera.angleV = MAX_ANGLE_VERTICAL;
	}
	if (camera.angleV < MIN_ANGLE_VERTICAL)
	{
		camera.angleV = MIN_ANGLE_VERTICAL;
	}

	if (!camera.hasSmoothedState)
	{
		camera.smoothedTargetPos = targetPosition;
		camera.smoothedObstructionDist = camera.distance;
		camera.hasSmoothedState = true;
	}
	else
	{
		const float alphaXZ = (std::min)(1.0f, deltaTime * TARGET_SMOOTH_XZ_SPEED);
		const float alphaY = (std::min)(1.0f, deltaTime * TARGET_SMOOTH_Y_SPEED);
		camera.smoothedTargetPos.x += (targetPosition.x - camera.smoothedTargetPos.x) * alphaXZ;
		camera.smoothedTargetPos.y += (targetPosition.y - camera.smoothedTargetPos.y) * alphaY;
		camera.smoothedTargetPos.z += (targetPosition.z - camera.smoothedTargetPos.z) * alphaXZ;
	}

	const float lerpFactor = (std::min)(1.0f, deltaTime * camera.distanceLerpSpeed);
	camera.currentDistanceScale +=
		(camera.targetDistanceScale - camera.currentDistanceScale) * lerpFactor;
	const float effectiveDistance = camera.distance * camera.currentDistanceScale;

	// 球面座標からXYZのオフセット座標へ変換
	float cosineVertical = std::cos(camera.angleV);
	float sineVertical = std::sin(camera.angleV);
	float cosineHorizontal = std::cos(camera.angleH);
	float sineHorizontal = std::sin(camera.angleH);

	VECTOR offsetPosition{};
	offsetPosition.x = effectiveDistance * cosineVertical * sineHorizontal;
	offsetPosition.y = effectiveDistance * sineVertical;
	offsetPosition.z = effectiveDistance * cosineVertical * -cosineHorizontal;

	const float aimLerpFactor = (std::min)(1.0f, deltaTime * camera.aimOffsetLerpSpeed);
	camera.currentAimOffset.x += (camera.targetAimOffset.x - camera.currentAimOffset.x) * aimLerpFactor;
	camera.currentAimOffset.y += (camera.targetAimOffset.y - camera.currentAimOffset.y) * aimLerpFactor;
	camera.currentAimOffset.z += (camera.targetAimOffset.z - camera.currentAimOffset.z) * aimLerpFactor;

	const VECTOR camRight = VGet(cosineHorizontal, 0.0f, sineHorizontal);
	const VECTOR camForwardHoriz = VGet(-sineHorizontal, 0.0f, cosineHorizontal);
	const VECTOR aimWorldOffset = VAdd(
		VAdd(VScale(camRight, camera.currentAimOffset.x), VGet(0.0f, camera.currentAimOffset.y, 0.0f)),
		VScale(camForwardHoriz, camera.currentAimOffset.z));

	// カメラ座標と注視点の計算（地面・建物へのめり込み防止＋距離スムージング）
	VECTOR lookAtPosition = VAdd(VAdd(camera.smoothedTargetPos, camera.targetOffset), aimWorldOffset);
	VECTOR desiredCameraPos = VAdd(lookAtPosition, offsetPosition);
	const VECTOR rawObstructedPos = ResolveCameraObstruction(
		registry, lookAtPosition, desiredCameraPos);
	const VECTOR diffFromLookAt = VSub(rawObstructedPos, lookAtPosition);
	const float targetObstructDist = VSize(diffFromLookAt);
	const float obstructLerpSpeed = (targetObstructDist < camera.smoothedObstructionDist)
		? OBSTRUCT_IN_SPEED
		: OBSTRUCT_OUT_SPEED;
	const float obstructAlpha = (std::min)(1.0f, deltaTime * obstructLerpSpeed);
	camera.smoothedObstructionDist +=
		(targetObstructDist - camera.smoothedObstructionDist) * obstructAlpha;

	if (targetObstructDist > 0.001f)
	{
		const VECTOR dir = VScale(diffFromLookAt, 1.0f / targetObstructDist);
		cameraTransform.position = VAdd(lookAtPosition, VScale(dir, camera.smoothedObstructionDist));
	}
	else
	{
		cameraTransform.position = rawObstructedPos;
	}

	// DxLibのカメラ設定を更新
	SetupCamera_Perspective(camera.fov);
	SetCameraNearFar(camera.nearZ, camera.farZ);
	SetCameraPositionAndTarget_UpVecY(cameraTransform.position, lookAtPosition);
}

Entity CameraSystem::FindLockOnTarget(
	EcsRegistry& registry,
	const CameraComponent& camera,
	const VECTOR& playerPos) const
{
	const float cosV = std::cosf(camera.angleV);
	const float sinV = std::sinf(camera.angleV);
	const float cosH = std::cosf(camera.angleH);
	const float sinH = std::sinf(camera.angleH);
	const VECTOR camForward = VNorm(VGet(-cosV * sinH, -sinV, cosV * cosH));

	Entity bestEntity = NULL_ENTITY;
	float bestScore = -2.0f;

	auto enemies = registry.GetEntitiesWith<EnemyComponent, TransformComponent, StatusComponent>();
	for (Entity enemyEntity : enemies)
	{
		const auto& status = registry.GetComponent<StatusComponent>(enemyEntity);
		if (status.currentHp <= 0)
		{
			continue;
		}

		const auto& enemyComp = registry.GetComponent<EnemyComponent>(enemyEntity);
		const bool isLarge =
			(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS) ||
			(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
		const VECTOR enemyCenter = VAdd(
			registry.GetComponent<TransformComponent>(enemyEntity).position,
			VGet(0.0f, isLarge ? 14.0f : 8.0f, 0.0f));

		const VECTOR toEnemy = VSub(enemyCenter, playerPos);
		const float dist = VSize(toEnemy);
		if (dist <= 0.01f || dist > LOCK_ON_MAX_DISTANCE)
		{
			continue;
		}

		const VECTOR dirToEnemy = VScale(toEnemy, 1.0f / dist);
		const float dot = VDot(camForward, dirToEnemy);
		if (dot < LOCK_ON_MIN_FORWARD_DOT)
		{
			continue;
		}

		if (dot > bestScore)
		{
			bestScore = dot;
			bestEntity = enemyEntity;
		}
	}

	return bestEntity;
}

void CameraSystem::UpdateLockOnAndReset(
	EcsRegistry& registry,
	CameraComponent& camera,
	const VECTOR& playerPos,
	float deltaTime,
	bool hasManualCameraInput)
{
	if (KeyConfInputManager::GetInstance().IsTriggerDown(L"LOCK_ON"))
	{
		if (camera.lockOnTarget != NULL_ENTITY)
		{
			camera.lockOnTarget = NULL_ENTITY;
			camera.isCameraResetting = false;
		}
		else
		{
			const Entity foundTarget = FindLockOnTarget(registry, camera, playerPos);
			if (foundTarget != NULL_ENTITY)
			{
				camera.lockOnTarget = foundTarget;
				camera.isCameraResetting = false;
			}
			else if (camera.targetEntity != NULL_ENTITY &&
				registry.HasComponent<TransformComponent>(camera.targetEntity))
			{
				const auto& targetTransform =
					registry.GetComponent<TransformComponent>(camera.targetEntity);
				const float forwardAngle = targetTransform.rotationEuler.y - DX_PI_F;
				const float forwardX = std::sinf(forwardAngle);
				const float forwardZ = std::cosf(forwardAngle);

				camera.resetTargetAngleH = std::atan2f(-forwardX, forwardZ);
				camera.resetTargetAngleV = CAMERA_RESET_ANGLE_V;
				camera.isCameraResetting = true;
			}
		}
	}

	if (camera.lockOnTarget != NULL_ENTITY)
	{
		const bool isValid =
			registry.HasComponent<EnemyComponent>(camera.lockOnTarget) &&
			registry.HasComponent<TransformComponent>(camera.lockOnTarget) &&
			registry.HasComponent<StatusComponent>(camera.lockOnTarget) &&
			(registry.GetComponent<StatusComponent>(camera.lockOnTarget).currentHp > 0);

		if (!isValid)
		{
			camera.lockOnTarget = NULL_ENTITY;
		}
		else
		{
			const auto& enemyComp = registry.GetComponent<EnemyComponent>(camera.lockOnTarget);
			const bool isLarge =
				(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS) ||
				(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
			const VECTOR enemyCenter = VAdd(
				registry.GetComponent<TransformComponent>(camera.lockOnTarget).position,
				VGet(0.0f, isLarge ? 14.0f : 8.0f, 0.0f));
			const VECTOR toEnemy = VSub(enemyCenter, playerPos);
			const float dist = VSize(toEnemy);

			if (dist > LOCK_ON_BREAK_DISTANCE || dist <= 0.01f)
			{
				camera.lockOnTarget = NULL_ENTITY;
			}
			else
			{
				const VECTOR dir = VScale(toEnemy, 1.0f / dist);
				const float targetAngleH = std::atan2f(-dir.x, dir.z);
				const float clampedNegY = (std::max)(-1.0f, (std::min)(1.0f, -dir.y));
				const float targetAngleV = std::asinf(clampedNegY) + LOCK_ON_LOOK_PITCH_OFFSET;

				const float diffH = targetAngleH - camera.angleH;
				const float shortestH = std::atan2f(std::sinf(diffH), std::cosf(diffH));
				const float alpha = (std::min)(1.0f, deltaTime * LOCK_ON_ANGLE_LERP_SPEED);

				camera.angleH += shortestH * alpha;
				camera.angleV += (targetAngleV - camera.angleV) * alpha;
			}
		}
	}
	else if (camera.isCameraResetting)
	{
		if (hasManualCameraInput)
		{
			camera.isCameraResetting = false;
			return;
		}

		const float diffH = camera.resetTargetAngleH - camera.angleH;
		const float shortestH = std::atan2f(std::sinf(diffH), std::cosf(diffH));
		const float diffV = camera.resetTargetAngleV - camera.angleV;
		const float alpha = (std::min)(1.0f, deltaTime * CAMERA_RESET_LERP_SPEED);

		camera.angleH += shortestH * alpha;
		camera.angleV += diffV * alpha;

		if (std::fabsf(shortestH) < CAMERA_RESET_FINISH_EPS &&
			std::fabsf(diffV) < CAMERA_RESET_FINISH_EPS)
		{
			camera.angleH = camera.resetTargetAngleH;
			camera.angleV = camera.resetTargetAngleV;
			camera.isCameraResetting = false;
		}
	}
}

void CameraSystem::UpdateFreeCamera(TransformComponent& cameraTransform,
	CameraComponent& camera)
{
	auto& inputManager = KeyConfInputManager::GetInstance();

	// カーソル非固定時でもドラッグ操作ができるよう、前フレームとのマウス座標差分を計算
	static Vector2 previousMousePos = inputManager.GetMousePosition();
	Vector2 currentMousePos = inputManager.GetMousePosition();
	Vector2F mouseDragDelta =
	{
		static_cast<float>(currentMousePos.x_ - previousMousePos.x_),
		static_cast<float>(currentMousePos.y_ - previousMousePos.y_)
	};
	previousMousePos = currentMousePos;

	// ImGuiのウィンドウ上にマウスがあるかどうかを判定
	bool isImGuiCapturingMouse = false;
	if (ImGui::GetCurrentContext() != nullptr)
	{
		isImGuiCapturingMouse = ImGui::GetIO().WantCaptureMouse;
	}

	const int mouseButtonState = GetMouseInput();
	const bool isRightMouseDown = (mouseButtonState & MOUSE_INPUT_RIGHT) != 0;
	const bool isMiddleMouseDown = (mouseButtonState & MOUSE_INPUT_MIDDLE) != 0;

	// 視点回転：カーソルロック中、または右クリックドラッグ中に視点を回す
	Vector2F lookMouseMovement = { 0.0f, 0.0f };
	if (camera.isCursorLocked)
	{
		lookMouseMovement = inputManager.GetMouseVelocityAndFixCenter();
		previousMousePos = inputManager.GetMousePosition();
	}
	else if (!isImGuiCapturingMouse && isRightMouseDown)
	{
		lookMouseMovement = mouseDragDelta;
	}

	Vector2F rightStickInput = inputManager.GetRIghtStick();

	float horizontalAngleAmount =
		(lookMouseMovement.x_ * MOUSE_SENSITIVITY_SCALE) + rightStickInput.x_;
	float verticalAngleAmount =
		(lookMouseMovement.y_ * MOUSE_SENSITIVITY_SCALE) + (-rightStickInput.y_);

	camera.angleH += horizontalAngleAmount * camera.rotationSpeed;
	camera.angleV += verticalAngleAmount * camera.rotationSpeed;

	if (camera.angleV > FREE_MAX_ANGLE_VERTICAL)
	{
		camera.angleV = FREE_MAX_ANGLE_VERTICAL;
	}
	if (camera.angleV < FREE_MIN_ANGLE_VERTICAL)
	{
		camera.angleV = FREE_MIN_ANGLE_VERTICAL;
	}

	// SetCameraPositionAndAngleの回転仕様に一致する前方・右方・上方ベクトルを算出
	float cosineVertical = std::cos(camera.angleV);
	float sineVertical = std::sin(camera.angleV);
	float cosineHorizontal = std::cos(camera.angleH);
	float sineHorizontal = std::sin(camera.angleH);

	VECTOR forwardVector = VGet(
		cosineVertical * sineHorizontal,
		-sineVertical,
		cosineVertical * cosineHorizontal);
	VECTOR rightVector = VGet(cosineHorizontal, 0.0f, -sineHorizontal);
	VECTOR cameraUpVector = VCross(forwardVector, rightVector);
	VECTOR worldUpVector = VGet(0.0f, 1.0f, 0.0f);

	// Shiftキー押下時は移動スピードを加速
	float currentSpeed = camera.freeMoveSpeed;
	if (CheckHitKey(KEY_INPUT_LSHIFT) != 0)
	{
		currentSpeed *= DASH_SPEED_MULTIPLIER;
	}

	if (!isImGuiCapturingMouse)
	{
		// マウスホイール回転：向いている方向へ拡大・縮小
		int wheelRotation = inputManager.GetMouseWheelVolume();
		if (wheelRotation != 0)
		{
			float zoomDistance =
				static_cast<float>(wheelRotation) * currentSpeed * WHEEL_ZOOM_MULTIPLIER;
			cameraTransform.position = VAdd(
				cameraTransform.position, VScale(forwardVector, zoomDistance));
		}

		// 中ボタンドラッグ：カメラ平面に沿った平行移動
		if (isMiddleMouseDown)
		{
			float panSpeed = currentSpeed * MIDDLE_PAN_MULTIPLIER;
			VECTOR panRight = VScale(rightVector, -mouseDragDelta.x_ * panSpeed);
			VECTOR panUp = VScale(cameraUpVector, mouseDragDelta.y_ * panSpeed);
			cameraTransform.position = VAdd(
				cameraTransform.position, VAdd(panRight, panUp));
		}
	}

	// キーボード移動
	VECTOR moveVector = VGet(0.0f, 0.0f, 0.0f);

	if (inputManager.IsPressed(L"CAMERA_UP") ||
		(isRightMouseDown && inputManager.IsPressed(L"UP")))
	{
		moveVector = VAdd(moveVector, forwardVector);
	}
	if (inputManager.IsPressed(L"CAMERA_DOWN") ||
		(isRightMouseDown && inputManager.IsPressed(L"DOWN")))
	{
		moveVector = VSub(moveVector, forwardVector);
	}
	if (inputManager.IsPressed(L"CAMERA_RIGHT") ||
		(isRightMouseDown && inputManager.IsPressed(L"RIGHT")))
	{
		moveVector = VAdd(moveVector, rightVector);
	}
	if (inputManager.IsPressed(L"CAMERA_LEFT") ||
		(isRightMouseDown && inputManager.IsPressed(L"LEFT")))
	{
		moveVector = VSub(moveVector, rightVector);
	}
	if (CheckHitKey(KEY_INPUT_E) != 0)
	{
		moveVector = VAdd(moveVector, worldUpVector);
	}
	if (CheckHitKey(KEY_INPUT_Q) != 0)
	{
		moveVector = VSub(moveVector, worldUpVector);
	}

	if (VSquareSize(moveVector) > 0.0f)
	{
		moveVector = VNorm(moveVector);
		moveVector = VScale(moveVector, currentSpeed);
		cameraTransform.position = VAdd(cameraTransform.position, moveVector);
	}

	SetupCamera_Perspective(camera.fov);
	SetCameraNearFar(camera.nearZ, camera.farZ);
	SetCameraPositionAndAngle(
		cameraTransform.position, camera.angleV, camera.angleH, 0.0f);
}
