#pragma once

#include "../../Ecs/EcsRegistry.h"

/// @brief コライダーのデバッグ描画を一括管理するシステム
class ColliderDebugDrawSystem
{
public:

	/// @brief コンストラクタ
	ColliderDebugDrawSystem(void) = default;

	/// @brief デストラクタ
	~ColliderDebugDrawSystem(void) = default;

	/// @brief デバッグ表示の切り替え入力を更新する
	void Update(void);

	/// @brief コライダーのデバッグ描画を行う
	/// @param registry ECSデータベース
	void Draw(EcsRegistry& registry) const;

	/// @brief 2D当たり判定デバッグ表示（F4）の切り替え入力を更新する
	static void Update2DToggleInput(void);

	/// @brief 2D当たり判定デバッグ表示が有効か取得する
	/// @return 有効なら true、無効なら false
	static bool GetIsDebugDraw2DActive(void);

	/// @brief 指定レジストリ内の2Dコライダーを描画する（ON:赤, OFF:青）
	/// @param registry 描画対象のECSデータベース
	static void Draw2DColliders(EcsRegistry& registry);

private:

	static bool isDebugDraw2DActive_; // 2D当たり判定デバッグ表示フラグ（F4・全シーン共有）
	bool isDebugDrawActive_ = false;  // 3D当たり判定デバッグ表示フラグ（F3）
	bool wasKeyPressed_ = false;      // 前フレームのキー状態（トリガー判定用）
};