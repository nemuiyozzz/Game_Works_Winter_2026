#pragma once

#include "../SceneBase.h"

/// @brief リザルトシーンクラス（勝利 / 敗北のナイトレイン風リザルト画面）
class SceneResult : public SceneBase
{
public:

	/// @brief リザルト種別
	enum class RESULT_TYPE
	{
		VICTORY, // ボス撃破（勝利）
		DEFEAT   // プレイヤー死亡（敗北）
	};

	/// @brief コンストラクタ
	explicit SceneResult(RESULT_TYPE resultType = RESULT_TYPE::DEFEAT);

	/// @brief デストラクタ
	~SceneResult(void) override;

	/// @brief リソースの非同期ロード処理
	void Load(void) override;

	/// @brief ロード完了時の処理
	void EndLoad(void) override;

	/// @brief 初期化処理
	void Initialize(void) override;

	/// @brief 更新処理
	void Update(void) override;

	/// @brief 描画処理
	void Draw(void) override;

	/// @brief 解放処理
	void Release(void) override;

private:

	/// @brief 左右端がフェードアウトする水平装飾ラインを描画する
	void DrawHorizontalFadeLine(
		int centerX, int y, int halfWidth, unsigned int color, int maxAlpha) const;

	RESULT_TYPE resultType_; // 勝利 / 敗北種別
	float elapsedTime_;      // 演出用経過時間（秒）
	int bannerHandle_;       // リザルトバナー画像ハンドル
	int titleFontHandle_;    // メインタイトル用フォント
	int subFontHandle_;      // サブタイトル用フォント
	int promptFontHandle_;   // 操作ガイド用フォント
};