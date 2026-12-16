#pragma once

#include <vector>
#include <string>

#include "../Entity.h"
#include "../../Common/Quaternion.h"

/// @brief エンティティ間の親子関係を保持するコンポーネント
struct HierarchyComponent
{
	Entity parent = NULL_ENTITY;		// 親となるエンティティのID
	std::vector<Entity> children = {};	// 子となるエンティティのIDリスト

	std::wstring attachBoneName = L"";	// 追従するボーン名
	int attachFrameIndex = -1;			// 検索済みのフレーム番号キャッシュ

	std::wstring elbowBoneName = L"";	// 向き算出用のひじボーン名
	int elbowFrameIndex = -1;			// ひじボーンのフレーム番号キャッシュ
	Quaternion smoothedBoneRotation{};	// 前フレームの補間済み回転
	bool hasSmoothedBoneRotation = false; // 補間用回転が初期化済みか
};