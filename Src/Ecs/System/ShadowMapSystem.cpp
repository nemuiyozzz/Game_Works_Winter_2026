#include "../../Pch.h"
#include "ShadowMapSystem.h"
#include "../Component/TransformComponent.h"
#include "../Component/ModelComponent.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include <cmath>

ShadowMapSystem::ShadowMapSystem(void)
	: shadowMapHandle_(-1)
	, depthVSHandle_(-1)
	, depthSkinVSHandle_(-1)
	, depthPSHandle_(-1)
	, vertexLightCBHandle_(-1)
	, pixelShadowCBHandle_(-1)
	, prevDrawScreen_(-1)
	, prevCamPos_{}
	, prevCamTarget_{}
	, prevCamUp_{}
	, prevCamNear_(1.0f)
	, prevCamFar_(10000.0f)
	, prevCamFov_(1.0f)
	, lightViewProj_{}
	, orthoWidth_(350.0f)
	, lightDistance_(450.0f)
	, nearClip_(150.0f)
	, farClip_(750.0f)
	, shadowBias_(0.0008f)
	, shadowStrength_(0.55f)
	, isDebugPreviewEnabled_(true)
	, debugStaticCount_(0)
	, debugSkinnedCount_(0)
	, debugSkinnedVertexType_(-1)
{
}

ShadowMapSystem::~ShadowMapSystem(void)
{
	Release();
}

void ShadowMapSystem::Initialize(void)
{
	// 32bit 1ch 浮動小数点テクスチャを作成（精度が高いので縞が出にくい）
	SetCreateDrawValidGraphChannelNum(1);
	SetCreateGraphChannelBitDepth(32);
	SetDrawValidFloatTypeGraphCreateFlag(TRUE);
	shadowMapHandle_ = MakeScreen(SHADOW_MAP_SIZE, SHADOW_MAP_SIZE, FALSE);

	// 必ず通常設定に戻す（DXLibの標準チャンネルビット深度は 8）
	SetDrawValidFloatTypeGraphCreateFlag(FALSE);
	SetCreateGraphChannelBitDepth(8);
	SetCreateDrawValidGraphChannelNum(4);

	depthVSHandle_ = ResourceManager::GetInstance().GetHandleId(L"VS_SHADOW_DEPTH");
	depthSkinVSHandle_ = ResourceManager::GetInstance().GetHandleId(L"VS_SHADOW_DEPTH_SKIN");
	depthPSHandle_ = ResourceManager::GetInstance().GetHandleId(L"PS_SHADOW_DEPTH");

	vertexLightCBHandle_ = CreateShaderConstantBuffer(sizeof(MATRIX));
	pixelShadowCBHandle_ = CreateShaderConstantBuffer(sizeof(CB_PixelShadow));
}

void ShadowMapSystem::Release(void)
{
	// D3D11 側にバインドされたまま解放しないよう先にアンバインドする
	SetUseTextureToShader(2, -1);
	SetShaderConstantBuffer(-1, DX_SHADERTYPE_VERTEX, 7);
	SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, 5);

	if (shadowMapHandle_ != -1)
	{
		DeleteGraph(shadowMapHandle_);
		shadowMapHandle_ = -1;
	}
	// シェーダーハンドルは ResourceManager が管理しているため DeleteShader は呼ばない
	depthVSHandle_ = -1;
	depthSkinVSHandle_ = -1;
	depthPSHandle_ = -1;
	if (vertexLightCBHandle_ != -1)
	{
		DeleteShaderConstantBuffer(vertexLightCBHandle_);
		vertexLightCBHandle_ = -1;
	}
	if (pixelShadowCBHandle_ != -1)
	{
		DeleteShaderConstantBuffer(pixelShadowCBHandle_);
		pixelShadowCBHandle_ = -1;
	}
}

void ShadowMapSystem::UpdateLightMatrix(const VECTOR& focusPos, const VECTOR& lightDir)
{
	if (vertexLightCBHandle_ == -1 || pixelShadowCBHandle_ == -1)
	{
		return;
	}

	const VECTOR dir = VNorm(lightDir);
	const VECTOR lightPos = VSub(focusPos, VScale(dir, lightDistance_));
	const VECTOR up = (std::fabsf(dir.y) > 0.99f) ? VGet(0.0f, 0.0f, 1.0f) : VGet(0.0f, 1.0f, 0.0f);

	// 1. ライトの View 行列
	MATRIX view{};
	CreateLookAtMatrix(&view, &lightPos, &focusPos, &up);

	// 2. 平行投影（Ortho）行列（正方形のシャドウマップなので aspect = 1.0f）
	MATRIX proj{};
	CreateOrthoMatrix(&proj, orthoWidth_, nearClip_, farClip_, 1.0f);

	// 3. DXLib は行ベクトルなので view * proj の順
	lightViewProj_ = MMult(view, proj);

	// 4. HLSL は列優先で読むため、C++ で転置せずに渡すと mul(pos, LightViewProj) がそのまま一致する
	// （DXLib標準の g_base.localWorldMatrix / projectionMatrix と同じ流儀）

	// VS b7 更新
	MATRIX* vsBuf = static_cast<MATRIX*>(GetBufferShaderConstantBuffer(vertexLightCBHandle_));
	*vsBuf = lightViewProj_;
	UpdateShaderConstantBuffer(vertexLightCBHandle_);

	// PS b5 更新
	CB_PixelShadow* psBuf = static_cast<CB_PixelShadow*>(GetBufferShaderConstantBuffer(pixelShadowCBHandle_));
	psBuf->lightViewProj = lightViewProj_;
	psBuf->shadowBias = shadowBias_;
	psBuf->shadowStrength = shadowStrength_;
	psBuf->shadowMapSize = static_cast<float>(SHADOW_MAP_SIZE);
	psBuf->padding = 0.0f;
	UpdateShaderConstantBuffer(pixelShadowCBHandle_);
}

void ShadowMapSystem::BeginDepthPass(void)
{
	// D3D11 では同じテクスチャを SRV(t2) と RTV(DrawScreen) に同時バインドできないため先に解除
	SetUseTextureToShader(2, -1);
	SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, 5);

	prevDrawScreen_ = GetDrawScreen();
	// SetDrawScreen でカメラ設定がリセットされるため退避しておく
	prevCamPos_ = GetCameraPosition();
	prevCamTarget_ = GetCameraTarget();
	prevCamUp_ = GetCameraUpVector();
	prevCamNear_ = GetCameraNear();
	prevCamFar_ = GetCameraFar();
	prevCamFov_ = GetCameraFov();

	SetDrawScreen(shadowMapHandle_);
	// 遠い値（1.0）でクリア
	SetBackgroundColor(255, 255, 255);
	ClearDrawScreen();

	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(TRUE);
	// 片面ポリゴンの地面や屋根がカリングで消えないよう両面描画にする
	SetUseBackCulling(FALSE);

	SetUseVertexShader(depthVSHandle_);
	SetUsePixelShader(depthPSHandle_);
	SetShaderConstantBuffer(vertexLightCBHandle_, DX_SHADERTYPE_VERTEX, 7);
}

void ShadowMapSystem::EndDepthPass(void)
{
	SetShaderConstantBuffer(-1, DX_SHADERTYPE_VERTEX, 7);
	SetUseVertexShader(-1);
	SetUsePixelShader(-1);
	MV1SetUseOrigShader(FALSE);

	SetDrawScreen(prevDrawScreen_);
	SetBackgroundColor(0, 0, 0);

	// 退避していたメインカメラを復元する
	SetCameraNearFar(prevCamNear_, prevCamFar_);
	SetupCamera_Perspective(prevCamFov_);
	SetCameraPositionAndTargetAndUpVec(prevCamPos_, prevCamTarget_, prevCamUp_);
}

void ShadowMapSystem::RenderDepthPass(EcsRegistry& registry)
{
	if (shadowMapHandle_ == -1 || depthVSHandle_ == -1 || depthPSHandle_ == -1)
	{
		return;
	}

	BeginDepthPass();
	MV1SetUseOrigShader(TRUE);

	debugStaticCount_ = 0;
	debugSkinnedCount_ = 0;
	debugSkinnedVertexType_ = -1;
	int currentVS = -1;
	auto entities = registry.GetEntitiesWith<TransformComponent, ModelComponent>();
	for (Entity entity : entities)
	{
		const auto& model = registry.GetComponent<ModelComponent>(entity);
		if (!model.isVisible || model.modelHandle == -1)
		{
			continue;
		}
		if (CheckHandleASyncLoad(model.modelHandle) != FALSE)
		{
			continue;
		}

		// ボーン（スキニング）を含むモデルかどうかを判定して VS を切り替える
		bool isSkinned = false;
		const int tlistNum = MV1GetTriangleListNum(model.modelHandle);
		for (int i = 0; i < tlistNum; ++i)
		{
			const int vtype = MV1GetTriangleListVertexType(model.modelHandle, i);
			if (vtype == DX_MV1_VERTEX_TYPE_4FRAME ||
				vtype == DX_MV1_VERTEX_TYPE_8FRAME ||
				vtype == DX_MV1_VERTEX_TYPE_NMAP_4FRAME ||
				vtype == DX_MV1_VERTEX_TYPE_NMAP_8FRAME)
			{
				isSkinned = true;
				debugSkinnedVertexType_ = vtype;
				break;
			}
		}

		if (isSkinned)
		{
			++debugSkinnedCount_;
		}
		else
		{
			++debugStaticCount_;
		}

		const int targetVS = (isSkinned && depthSkinVSHandle_ != -1) ? depthSkinVSHandle_ : depthVSHandle_;
		if (currentVS != targetVS)
		{
			SetUseVertexShader(targetVS);
			currentVS = targetVS;
		}

		const auto& transform = registry.GetComponent<TransformComponent>(entity);
		MV1SetMatrix(model.modelHandle, transform.combinedMatrix);
		MV1DrawModel(model.modelHandle);
	}

	EndDepthPass();
}

void ShadowMapSystem::DrawDebugPreview(void) const
{
	if (isDebugPreviewEnabled_ && shadowMapHandle_ != -1)
	{
		SetUseTextureToShader(2, -1);
		SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, 5);
		DrawExtendGraph(16, 40, 272, 296, shadowMapHandle_, FALSE);
		DrawFormatString(16, 302, 0xffffff, L"Shadow static:%d skin:%d vtype:%d",
			debugStaticCount_, debugSkinnedCount_, debugSkinnedVertexType_);
	}
}