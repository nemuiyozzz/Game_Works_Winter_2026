#pragma once

#include <vector>
#include <DxLib.h>

/// @brief 3Dモデルのハンドル情報を保持する純粋なデータコンポーネント
struct ModelComponent
{
	// モデルのハンドルID
	int modelHandle = -1;
	bool isVisible = true; // 描画表示フラグ

	// 距離カリング用のフレームごとのキャッシュ情報
	struct FrameInfo
	{
		int frameIndex;         // DxLibのフレーム番号
		VECTOR localCenterPos;  // ローカル空間での中心座標
		float localRadius = 0.0f; // ローカル空間でのバウンディング半径
	};

	// モデルが持つ有効なメッシュフレームのリスト
	std::vector<FrameInfo> frameInfos;
};

/// @brief モデル読み込み直後に呼ぶ、フレーム情報の自動キャッシュ関数
inline void BuildModelFrameInfos(ModelComponent& model)
{
	model.frameInfos.clear();

	if (model.modelHandle == -1) { return; }

	int totalFrameNum = MV1GetFrameNum(model.modelHandle);

	for (int i = 0; i < totalFrameNum; ++i)
	{
		if (MV1GetFrameTriangleNum(model.modelHandle, i) > 0)
		{
			VECTOR minPos = MV1GetFrameMinVertexLocalPosition(model.modelHandle, i);
			VECTOR maxPos = MV1GetFrameMaxVertexLocalPosition(model.modelHandle, i);
			MATRIX frameMat = MV1GetFrameLocalWorldMatrix(model.modelHandle, i);

			ModelComponent::FrameInfo info;

			info.frameIndex = i;
			VECTOR frameLocalCenter = VScale(VAdd(minPos, maxPos), 0.5f);
			info.localCenterPos = VTransform(frameLocalCenter, frameMat);
			info.localRadius = VSize(VSub(maxPos, frameLocalCenter));
			model.frameInfos.push_back(info);
		}
	}
}