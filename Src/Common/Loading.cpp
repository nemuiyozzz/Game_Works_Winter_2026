#include "../Pch.h"
#include "Loading.h"

#include "../Application.h"
#include "../Engine/System/Resource/ResourceManager.h"
#include "../Engine/System/Time/TimeManager.h"

Loading::Loading(void)
	: isLoading_(false)
	, progress_(MINIMUM_PROGRESS)
	, animTimer_(0.0f)
{
}

Loading::~Loading(void)
{
}

void Loading::Initialize(void)
{
	isLoading_ = false;
	progress_ = MINIMUM_PROGRESS;
	animTimer_ = 0.0f;
}

void Loading::StartAsyncLoad(std::function<void()> loadFunction)
{
	if (isLoading_)
	{
		return;
	}

	Initialize();
	isLoading_ = true;

	SetUseASyncLoadFlag(true);

	if (loadFunction)
	{
		loadFunction();
	}
}

void Loading::Update(void)
{
	if (!isLoading_)
	{
		return;
	}

	animTimer_ += TimeManager::GetInstance().GetDeltaTime();

	const int LOAD_COUNT = GetASyncLoadNum();  // 残りの非同期ロード数
	const float WAIT_PROGRESS = 99.9f;         // ロード完了待ちの進捗率

	if (progress_ < MAXIMUM_PROGRESS)
	{
		progress_ += PROGRESS_SPEED;
	}

	if (progress_ >= MAXIMUM_PROGRESS)
	{
		// 進行度が100%になり、かつDXライブラリの非同期ロードが完全に0件になったら終了
		if (LOAD_COUNT == 0)
		{
			EndAsyncLoad();
		}
		else
		{
			progress_ = WAIT_PROGRESS;
		}
	}
}

void Loading::Draw(void)
{
	// 暗黒・夜空背景
	DrawBox(
		0, 0,
		Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y,
		GetColor(5, 7, 13), TRUE);

	// 左下：霊鷹（鳥）の分割アニメーション描画
	Resource birdRes = ResourceManager::GetInstance().Load(L"IMAGES_LOADING_BIRD");
	int birdHandles[BIRD_FRAME_COUNT]{ -1, -1, -1, -1, -1, -1 };
	birdRes.CopyHandle(birdHandles);

	const int frameIdx = static_cast<int>(animTimer_ * BIRD_ANIM_FPS) % BIRD_FRAME_COUNT;
	if (birdHandles[frameIdx] != -1)
	{
		constexpr int BIRD_POS_X = 160;
		const int birdPosY = Application::SCREEN_SIZE_Y - 135;
		DrawRotaGraph(BIRD_POS_X, birdPosY, 0.95, 0.0, birdHandles[frameIdx], TRUE);
	}

	// 右下：ロードゲージ描画（上段：枠、下段：蒼い霊気バー）
	Resource gaugeRes = ResourceManager::GetInstance().Load(L"IMAGES_LOADING_GAUGE");
	int gaugeHandles[2]{ -1, -1 };
	gaugeRes.CopyHandle(gaugeHandles);

	constexpr int GAUGE_TEX_W = 420;
	constexpr int GAUGE_TEX_H = 28;
	const int gaugeX = Application::SCREEN_SIZE_X - GAUGE_TEX_W - 56;
	const int gaugeY = Application::SCREEN_SIZE_Y - GAUGE_TEX_H - 48;
	const float ratio = progress_ / MAXIMUM_PROGRESS;

	if (gaugeHandles[0] != -1)
	{
		DrawGraph(gaugeX, gaugeY, gaugeHandles[0], TRUE);
	}
	if (gaugeHandles[1] != -1)
	{
		const int fillWidth = static_cast<int>(static_cast<float>(GAUGE_TEX_W) * ratio);
		if (fillWidth > 0)
		{
			DrawRectGraph(
				gaugeX, gaugeY,
				0, 0, fillWidth, GAUGE_TEX_H,
				gaugeHandles[1], TRUE, FALSE);
		}
	}
	else if (gaugeHandles[0] == -1)
	{
		DrawString(Application::SCREEN_HALF_X - 40, Application::SCREEN_HALF_Y, L"ロード中...", GetColor(255, 255, 255));
	}
}

void Loading::EndAsyncLoad(void)
{
	isLoading_ = false;
	progress_ = MAXIMUM_PROGRESS;

	SetUseASyncLoadFlag(false);
}

int Loading::GetProgress(void) const
{
	return static_cast<int>(progress_);
}

void Loading::SetProgress(float progress)
{
	if (progress < MINIMUM_PROGRESS)
	{
		progress = MINIMUM_PROGRESS;
	}
	if (progress > MAXIMUM_PROGRESS)
	{
		progress = MAXIMUM_PROGRESS;
	}
	progress_ = progress;
}