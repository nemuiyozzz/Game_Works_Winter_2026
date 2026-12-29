#include "Pch.h"
#include "Application.h"
#include "Engine/System/Input/KeyConfInputManager.h"
#include "Engine/System/Config/ConfigManager.h"
#include "Engine/System/Fps/FpsController.h"
#include "Engine/System/Resource/ResourceManager.h"
#include "Engine/System/Time/TimeManager.h"
#include "Engine/System/ImGui/ImGuiWrapper.h"
#include "Scene/SceneManager.h"
#include "../Libs/ImGui/imgui.h"

Application* Application::instance_ = nullptr;

const std::wstring Application::PATH_DATA = L"Data/";
const std::wstring Application::PATH_IMAGE = L"Data/Image/";
const std::wstring Application::PATH_MODEL = L"Data/Model/";
const std::wstring Application::PATH_ANIM = L"Data/Animation/";
const std::wstring Application::PATH_EFFECT = L"Data/Effect/";
const std::wstring Application::PATH_SOUND = L"Data/Sound/";
const std::wstring Application::PATH_CSV = L"Data/Csv/";
const std::wstring Application::PATH_BINARY = L"Data/Binary/";
const std::wstring Application::PATH_SHADER = L"Data/Shader/";
const std::wstring Application::PATH_KEY_CONFIG = L"Data/Config/keyConfig.dat";
const std::wstring Application::PATH_SENSITIVITY = L"Data/Config/sensitivity.dat";

void Application::CreateInstance(void)
{
	if (instance_ == nullptr)
	{
		instance_ = new Application();
	}
}

Application& Application::GetInstance(void)
{
	return *instance_;
}

void Application::DestroyInstance(void)
{
	SceneManager::GetInstance().DestroyInstance();
	ResourceManager::GetInstance().DestroyInstance();
	KeyConfInputManager::GetInstance().DestroyInstance();
	ConfigManager::GetInstance().DestroyInstance();
	TimeManager::GetInstance().DestroyInstance();
	ImGuiWrapper::GetInstance().DestroyInstance();

#ifdef _DEBUG
	if (gameScreenSrv_ != nullptr)
	{
		gameScreenSrv_->Release();
		gameScreenSrv_ = nullptr;
	}
	if (gameScreenHandle_ != -1)
	{
		DeleteGraph(gameScreenHandle_);
		gameScreenHandle_ = -1;
	}
#endif

	SetUseASyncLoadFlag(false);

	Effkseer_End();

	if (DxLib_End() == -1)
	{
		isReleaseFail_ = true;
	}

	delete instance_;
}

Application::Application(void)
	: isInitFail_(false)
	, isReleaseFail_(false)
	, isGameEnd_(false)
#ifdef _DEBUG
	, gameScreenHandle_(-1)
	, gameScreenSrv_(nullptr)
#endif
{
}

void Application::Initialize(void)
{
	SetWindowText(L"MOUNIG");

	SetGraphMode(SCREEN_SIZE_X, SCREEN_SIZE_Y, 32);

	ConfigManager::CreateInstance();
	ConfigManager::GetInstance().Load();

#ifdef _DEBUG
	ChangeWindowMode(true);
#else
	ChangeWindowMode(ConfigManager::GetInstance().GetIsFullscreen() ? FALSE : TRUE);
#endif 
	
	SetUseDirect3DVersion(DX_DIRECT3D_11);
	isInitFail_ = false;
	SetAlwaysRunFlag(true);
	SetMultiThreadFlag(true);
	SetDoubleStartValidFlag(true);

	fpsController_ = std::make_unique<FpsController>(FRAME_RATE);

	SetChangeScreenModeGraphicsSystemResetFlag(false);

	if (DxLib_Init() == -1)
	{
		isInitFail_ = true;
	}

#ifdef _DEBUG
	gameScreenHandle_ = MakeScreen(SCREEN_SIZE_X, SCREEN_SIZE_Y, FALSE);

	if (gameScreenHandle_ != -1)
	{
		ID3D11Device* device = (ID3D11Device*)GetUseDirect3D11Device();
		ID3D11Texture2D* tex = (ID3D11Texture2D*)GetGraphID3D11Texture2D(gameScreenHandle_);

		if (device != nullptr && tex != nullptr)
		{
			device->CreateShaderResourceView(tex, nullptr, &gameScreenSrv_);
		}
	}
#endif

	SetDrawScreen(DX_SCREEN_BACK);

	if (!InitEffekseer())
	{
		isInitFail_ = true;
		return;
	}

	DATEDATA date;

	GetDateTime(&date);

	SRand(date.Year + date.Mon + date.Hour + date.Min + date.Sec);

	SetUseDirectInputFlag(true);

	KeyConfInputManager::CreateInstance();
	ImGuiWrapper::CreateInstance();
	ImGuiWrapper::GetInstance().Initialize();
	ResourceManager::CreateInstance();
	ResourceManager::GetInstance().Initialize();
	SceneManager::CreateInstance();
	SceneManager::GetInstance().Initialize();
	TimeManager::CreateInstance();
	TimeManager::GetInstance().Initialize();
}

void Application::Run(void)
{
	while (ProcessMessage() == 0)
	{
		if (isGameEnd_)
		{
			break;
		}

#ifdef _DEBUG
		SetDrawScreen(gameScreenHandle_);
#else
		SetDrawScreen(DX_SCREEN_BACK);
#endif 


		ClearDrawScreen();

		TimeManager::GetInstance().Update();
		KeyConfInputManager::GetInstance().Update();
		ImGuiWrapper::GetInstance().Update();

#ifdef _DEBUG
		ImGui::DockSpaceOverViewport();
#endif 

		SceneManager::GetInstance().Update();

		SceneManager::GetInstance().Draw();

		//fpsController_->Draw();

		RenderVertex();

#ifdef _DEBUG
		SetDrawScreen(DX_SCREEN_BACK);
		ClearDrawScreen();

		if (ImGui::Begin("Game"))
		{
			ImVec2 avail = ImGui::GetContentRegionAvail();

			if (avail.x > 0.0f && avail.y > 0.0f)
			{
				const float aspect = static_cast<float>(SCREEN_SIZE_X) /
					static_cast<float>(SCREEN_SIZE_Y);

				ImVec2 imgSize = avail;

				if (avail.x / avail.y > aspect)
				{
					imgSize.x = avail.y * aspect;
				}
				else
				{
					imgSize.y = avail.x / aspect;
				}

				ImVec2 cursor = ImGui::GetCursorPos();
				ImGui::SetCursorPos(ImVec2(cursor.x + (avail.x - imgSize.x) * 0.5f,
					cursor.y + (avail.y - imgSize.y) * 0.5f));

				if (gameScreenSrv_ != nullptr)
				{
					ImGui::Image((ImTextureID)gameScreenSrv_, imgSize);
					const ImVec2 imgMin = ImGui::GetItemRectMin();
					const ImVec2 imgMax = ImGui::GetItemRectMax();
					KeyConfInputManager::GetInstance().SetGameViewRect(
						imgMin.x, imgMin.y, imgMax.x - imgMin.x, imgMax.y - imgMin.y);
				}
			}

			
		}

		ImGui::End();
#endif 


		ImGuiWrapper::GetInstance().Draw();

		ScreenFlip();

		fpsController_->Wait();
	}
}

void Application::GameEnd(void)
{
	isGameEnd_ = true;
}

bool Application::InitEffekseer(void)
{
	if (Effekseer_Init(8000) == -1)
	{
		DxLib_End();
	}

	Effekseer_SetGraphicsDeviceLostCallbackFunctions();

	return true;
}