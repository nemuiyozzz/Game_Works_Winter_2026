#pragma once

#include <vector>

/// @brief シェーダのハンドルやパラメータを保持する純粋なデータコンポーネント
struct ShaderComponent
{
	// シェーダのハンドル関連
	int vertexShaderHandle = -1; // 頂点シェーダのID
	int pixelShaderHandle = -1;  // ピクセルシェーダのID
	int textureHandle = -1;      // メインテクスチャのハンドル
	int normalMapHandle = -1;    // ノーマルマップのハンドル
	bool isClamp = false;           // テクスチャをクランプするか
	bool enableCulling = true;      // 距離カリングを有効にするか

	// シェーダのパラメータ関連
	std::vector<unsigned char> vertexParameterData; // 頂点シェーダ用パラメータデータ
	std::vector<unsigned char> pixelParameterData;  // ピクセルシェーダ用パラメータデータ
};

/// @brief 頂点シェーダ用のパラメータ構造体をセットする
template <typename ParameterType>
inline void SetShaderVertexParameter(ShaderComponent& shader, const ParameterType& parameters)
{
	const unsigned char* bytePointer = reinterpret_cast<const unsigned char*>(&parameters);
	shader.vertexParameterData.assign(bytePointer, bytePointer + sizeof(ParameterType));
}

/// @brief ピクセルシェーダ用のパラメータ構造体をセットする
template <typename ParameterType>
inline void SetShaderPixelParameter(ShaderComponent& shader, const ParameterType& parameters)
{
	const unsigned char* bytePointer = reinterpret_cast<const unsigned char*>(&parameters);
	shader.pixelParameterData.assign(bytePointer, bytePointer + sizeof(ParameterType));
}