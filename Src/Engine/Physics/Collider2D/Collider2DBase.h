#pragma once

#include <vector>

/// @brief 2Dコライダーの共通親クラス
class Collider2DBase
{
public:

	/// @brief 2D形状の種別
	enum class SHAPE_2D
	{
		CIRCLE,  // 円
		BOX,     // 矩形
	};

	/// @brief 衝突の識別タグ
	enum class TAG_2D
	{
		NONE,                    // 未設定
		MOUSE_CURSOR,
		BUTTON_NEWGAME,
		BUTTON_QUITGAME,
		UI_BUTTON                // 汎用UIボタン（設定画面・メニュー等）
	};

	/// @brief コンストラクタ
	/// @param shapeType 2D形状の種類
	/// @param collisionTag 衝突の2D識別タグ
	Collider2DBase(SHAPE_2D shapeType, TAG_2D collisionTag);

	/// @brief デストラクタ
	virtual ~Collider2DBase(void) = default;

	/// @brief 2D形状タイプの取得
	/// @return 2D形状タイプ
	SHAPE_2D GetShapeType(void) const;

	/// @brief 2Dタグの取得 
	/// @return 衝突2Dタグ
	TAG_2D GetCollisionTag(void) const;

	/// @brief デバッグ描画
	/// @param color 描画色
	virtual void DrawDebug(int color) const = 0;

	/// @brief 衝突対象にタグを追加する
	/// @param targetTag 追加するタグ
	void AddTargetTag(TAG_2D targetTag);

	/// @brief 指定したタグが衝突対象に含まれているか確認する
	/// @param targetTag 確認するタグ
	/// @return 含まれていれば true
	bool IsTargetTag(TAG_2D targetTag) const;

	/// @brief 当たり判定が有効か取得する
	/// @return 有効なら true、無効なら false
	bool GetIsActive(void) const;

	/// @brief 当たり判定の有効・無効を設定する
	/// @param isActive 有効にするなら true、無効にするなら false
	void SetIsActive(bool isActive);

protected:

	// コライダー設定関連
	SHAPE_2D shapeType_;      // 2D形状の種別
	TAG_2D collisionTag_;     // 衝突の2D識別タグ
	bool isActive_;           // 当たり判定が有効か

	// 衝突対象のタグリスト
	std::vector<TAG_2D> targetTags_;
};