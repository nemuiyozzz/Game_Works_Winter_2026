#pragma once
#include <DxLib.h>
#include "../EcsRegistry.h"

/// @brief 2パス描画で影判定に使う共通定数バッファ（b5）
struct CB_PixelShadow
{
	MATRIX lightViewProj;   // ライトの View * Projection 行列
	float  shadowBias;      // シャドウアクネ防止バイアス
	float  shadowStrength;  // 影の濃さ（0.0〜1.0）
	float  shadowMapSize;   // 解像度（例: 2048.0f）
	float  padding;         // 16byte アラインメント用
};

/// @brief オリジナルシャドウマップ（深度描画・行列管理）システム
class ShadowMapSystem
{
public:
	static constexpr int SHADOW_MAP_SIZE = 2048;

	/// @brief コンストラクタ
	ShadowMapSystem(void);

	/// @brief デストラクタ
	~ShadowMapSystem(void);

	/// @brief シャドウマップ用スクリーンとシェーダーを初期化する
	void Initialize(void);

	/// @brief 生成したリソースを解放する
	void Release(void);

	/// @brief プレイヤー位置と太陽方向からライトの View * Projection 行列を更新する
	/// @param focusPos 影の中心にするワールド座標（通常はプレイヤー位置）
	/// @param lightDir 太陽光の向き（正規化済み、光が進む方向）
	void UpdateLightMatrix(const VECTOR& focusPos, const VECTOR& lightDir);

	/// @brief 深度描画パスを開始する
	void BeginDepthPass(void);

	/// @brief 深度描画パスを終了し、描画先を元のスクリーンへ戻す
	void EndDepthPass(void);

	/// @brief 登録済み3Dモデルすべてをシャドウマップへ深度描画する
	/// @param registry ECSデータベース
	void RenderDepthPass(EcsRegistry& registry);

	/// @brief デバッグ用にシャドウマップを画面左上へ小さく描画する
	void DrawDebugPreview(void) const;

	/// @brief シャドウマップのグラフィックハンドルを取得する
	/// @return シャドウマップのハンドル
	int GetShadowMapHandle(void) const { return shadowMapHandle_; }

	/// @brief ピクセルシェーダー用（b5）の定数バッファハンドルを取得する
	/// @return 定数バッファハンドル
	int GetShadowCBHandle(void) const { return pixelShadowCBHandle_; }

	/// @brief 深度用頂点シェーダハンドルを取得する
	/// @return 頂点シェーダハンドル
	int GetDepthVSHandle(void) const { return depthVSHandle_; }

	/// @brief 深度用ピクセルシェーダハンドルを取得する
	/// @return ピクセルシェーダハンドル
	int GetDepthPSHandle(void) const { return depthPSHandle_; }

	/// @brief シャドウアクネ防止バイアスを取得する
	/// @return バイアス値
	float GetShadowBias(void) const { return shadowBias_; }

	/// @brief シャドウアクネ防止バイアスを設定する
	/// @param bias 新しいバイアス値（例: 0.001f〜0.005f）
	void SetShadowBias(float bias) { shadowBias_ = bias; }

	/// @brief 影の濃さを取得する
	/// @return 影の濃さ（0.0〜1.0）
	float GetShadowStrength(void) const { return shadowStrength_; }

	/// @brief 影の濃さを設定する
	/// @param strength 新しい影の濃さ（0.0〜1.0）
	void SetShadowStrength(float strength) { shadowStrength_ = strength; }

	/// @brief 平行投影の表示幅を取得する
	/// @return 影をカバーする横幅
	float GetOrthoWidth(void) const { return orthoWidth_; }

	/// @brief 平行投影の表示幅を設定する
	/// @param width 影をカバーする横幅（狭いほど高精細）
	void SetOrthoWidth(float width) { orthoWidth_ = width; }

	/// @brief デバッグプレビュー表示フラグを取得する
	/// @return 表示するなら true
	bool GetIsDebugPreviewEnabled(void) const { return isDebugPreviewEnabled_; }

	/// @brief デバッグプレビュー表示フラグを設定する
	/// @param isEnabled 表示するなら true
	void SetIsDebugPreviewEnabled(bool isEnabled) { isDebugPreviewEnabled_ = isEnabled; }

private:
	int shadowMapHandle_;            // 深度保存用スクリーン
	int depthVSHandle_;              // 静的メッシュ深度描画用頂点シェーダ
	int depthSkinVSHandle_;          // スキンメッシュ深度描画用頂点シェーダ
	int depthPSHandle_;              // 深度描画用ピクセルシェーダ
	int vertexLightCBHandle_;        // VS b7 用定数バッファ
	int pixelShadowCBHandle_;        // PS b5 用定数バッファ
	int prevDrawScreen_;             // BeginDepthPass 前の描画先退避
	VECTOR prevCamPos_;              // 退避カメラ位置
	VECTOR prevCamTarget_;           // 退避カメラ注視点
	VECTOR prevCamUp_;               // 退避カメラ上ベクトル
	float prevCamNear_;              // 退避カメラニア
	float prevCamFar_;               // 退避カメラファー
	float prevCamFov_;               // 退避カメラ画角

	MATRIX lightViewProj_;           // 最新のライト行列

	// パラメータ調整用（初期値はコンストラクタで設定）
	float orthoWidth_;               // 影をカバーする範囲（狭いほどクッキリ）
	float lightDistance_;            // 注目地点から太陽カメラまでの距離
	float nearClip_;                 // ライトカメラのニアクリップ（lightDistance_ 周辺に絞る）
	float farClip_;                  // ライトカメラのファークリップ（奥行き幅を狭めて精度UP）
	float shadowBias_;               // 縞模様（シャドウアクネ）防止バイアス
	float shadowStrength_;           // 影の濃さ（0.0:影なし〜1.0:真っ暗）
	bool  isDebugPreviewEnabled_;    // 左上に深度マップをプレビュー表示するか

	// デバッグ表示用カウント
	int debugStaticCount_;
	int debugSkinnedCount_;
	int debugSkinnedVertexType_;
};