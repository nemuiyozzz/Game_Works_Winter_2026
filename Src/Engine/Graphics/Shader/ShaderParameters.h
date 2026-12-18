#pragma once
#include <DxLib.h>

// ランバート
struct CB_PixelLambert
{
	COLOR_F diffuseColor; 
	COLOR_F ambientColor; 
	VECTOR  lightDirection;
	float   padding;

	// バトロワエリア演出用
	VECTOR  zoneCenter{};
	float   zoneRadius = 0.0f;
	COLOR_F zoneColor{};

	// 距離・高さフォグ演出用
	COLOR_F fogColor = { 0.62f, 0.72f, 0.82f, 1.0f }; // 霧の色（a=強さ）
	float   fogStart = 350.0f;                        // フォグ開始距離
	float   fogEnd = 950.0f;                          // フォグ最大距離（カリング距離1000手前）
	float   fogHeightStart = 0.0f;                    // 高さフォグが最も濃い基準Y
	float   fogHeightEnd = 500.0f;                    // 高さフォグが薄くなる上限Y
};

// 金属
struct CB_PixelMetal
{
	COLOR_F diffuseColor;  
	COLOR_F ambientColor;  
	COLOR_F specularColor; 
	VECTOR  lightDirection;

	float   specularPower; 
	float   cameraPosX;    
	float   cameraPosY;  
	float   cameraPosZ;    
};

/// @brief スカイボックス用ピクセルシェーダ定数バッファ
struct CB_PixelSkyBox
{
	VECTOR front;       // カメラ正面ベクトル
	float fov;          // 画角
	float aspect;       // アスペクト比
	float screenWidth;  // スクリーン幅
	float screenHeight; // スクリーン高さ
	float timeOfDay;    // 1日の経過割合 (0.0:深夜 0.25:夜明け 0.5:昼 0.75:夕方)
	COLOR_F fogColor = { 0.62f, 0.72f, 0.82f, 1.0f }; // 水平線〜下部の霧色
};

/// @brief 雨用のピクセルシェーダ定数バッファ
struct RainShaderParam
{
	float time;
	float intensity;
	float screenWidth;
	float screenHeight;
};

/// @brief 敵出現時の黒紫霧ディゾルブ用定数バッファ
struct CB_PixelSpawnFog
{
	float progress = 0.0f;
	float time = 0.0f;
	float edgeWidth = 0.28f;
	float dummy = 0.0f;
	COLOR_F fogColor = { 0.14f, 0.04f, 0.22f, 1.0f };     // 黒紫
	COLOR_F fogEdgeColor = { 0.58f, 0.18f, 0.85f, 1.0f }; // 境界の紫発光
};