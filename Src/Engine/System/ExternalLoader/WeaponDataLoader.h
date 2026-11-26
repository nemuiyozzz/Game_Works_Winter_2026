#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <DxLib.h>

/// @brief 武器の種類
enum class WEAPON_TYPE : int
{
	COLOSSAL_WEAPON = 0, // 特大武器
	GREATSWORD      = 1, // 大剣
};

/// @brief 武器マスターデータの読み込み・バイナリ変換を行うローダー
class WeaponDataLoader
{
public:

	/// @brief バイナリ化可能な武器マスターデータ構造体
	struct WeaponBinaryData
	{
		int id = -1;                         // 武器ID
		wchar_t name[64]{};                  // 武器名
		wchar_t modelResourceKey[64]{};      // モデルリソースキー
		int weaponType = 0;                  // 武器種 (WEAPON_TYPE)
		float attackMultiplier = 1.0f;       // 攻撃力倍率 (プレイヤー攻撃力 × 武器倍率)
		float staminaCost = 15.0f;           // 攻撃時の消費スタミナ
		VECTOR localPosition = { 0.0f, 0.0f, 0.0f };    // 手ボーンからのローカル位置
		VECTOR localRotation = { DX_PI_F, 0.0f, 0.0f }; // 手ボーンからのローカル回転(ラジアン)
		VECTOR localScale = { 1.0f, 1.0f, 1.0f };       // ローカルスケール
		VECTOR colliderStart = { 0.0f, 0.0f, 0.0f };    // コライダー始点
		VECTOR colliderEnd = { 0.0f, 50.0f, 0.0f };     // コライダー終点
		float colliderRadius = 14.0f;                   // 当たり判定カプセル半径
	};

	/// @brief ロード済み武器データ群
	struct LoadedWeaponData
	{
		std::vector<WeaponBinaryData> weapons;
		std::unordered_map<int, size_t> idToIndexMap;
	};

	/// @brief CSVファイルを読み込みバイナリファイルへ変換・保存する
	static bool ConvertCsvToBinary(
		const std::wstring& csvFilePath,
		const std::wstring& binaryFilePath);

	/// @brief バイナリファイルから武器データを読み込む
	static bool LoadFromBinary(
		const std::wstring& binaryFilePath,
		LoadedWeaponData& outData);

	/// @brief 武器データをCSVとバイナリファイルの両方へ保存する
	static bool SaveToCsvAndBinary(
		const std::wstring& csvFilePath,
		const std::wstring& binaryFilePath,
		const LoadedWeaponData& data);
};
