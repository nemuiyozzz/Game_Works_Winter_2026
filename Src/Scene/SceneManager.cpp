#include "../Pch.h"
#include "SceneManager.h"
#include "SceneBase.h"
#include "../Application.h"
#include "../Engine/System/Input/KeyConfInputManager.h"
#include "../Common/Fader.h"
#include "../Common/Loading.h"
#include "../Scene/MainScene/SceneTitle.h"

SceneManager* SceneManager::instance_ = nullptr;

void SceneManager::CreateInstance(void)
{
    if (instance_ == nullptr)
    {
        instance_ = new SceneManager();
    }
}

SceneManager& SceneManager::GetInstance(void)
{
    return *instance_;
}

void SceneManager::DestroyInstance(void)
{
    if (instance_)
    {
        delete instance_;
        instance_ = nullptr;
    }
}

SceneManager::SceneManager(void)
    : isSceneChanging_(false)
    , isFirstFrame_(true)
    , sceneMutex_()
    , firstFadeImageHandle_(-1)
    , oldScene_(nullptr)
    , nextScene_(nullptr)
    , fader_(nullptr)
    , loading_(nullptr)
    , hasStartedAsyncLoad_(false)
{
    fader_ = std::make_unique<Fader>();
    loading_ = std::make_unique<Loading>();
    scenes_ = std::list<std::shared_ptr<SceneBase>>();
}

SceneManager::~SceneManager(void)
{
}

void SceneManager::Initialize(void)
{
    SetMouseDispFlag(true);

    loading_->Initialize();
}

void SceneManager::Init3D(void)
{
    constexpr COLOR_F BACKGROUND_COLOR = { 0.0f, 0.0f, 0.0f }; // 閭梧勹濶ｲ
    const float AMBIENT_VALUE = 0.8f;                          // 迺ｰ蠅・・縺ｮ蠑ｷ縺・
    const float LIGHT_MID_VALUE = 0.5f;                        // 髀｡髱｢蜈峨・迺ｰ蠅・・縺ｮ繝吶・繧ｹ蛟､
    const int FOG_COLOR = 5;                                   // 繝輔か繧ｰ縺ｮ濶ｲ
    const float FOG_START_DISTANCE = 350.0f;                   // 繝輔か繧ｰ髢句ｧ玖ｷ晞屬
    const float FOG_END_DISTANCE = 950.0f;                     // 繝輔か繧ｰ邨ゆｺ・ｷ晞屬

    // 閭梧勹濶ｲ繧定ｨｭ螳壹☆繧・
    SetBackgroundColor(static_cast<int>(BACKGROUND_COLOR.r)
        , static_cast<int>(BACKGROUND_COLOR.g)
        , static_cast<int>(BACKGROUND_COLOR.b));

    // Z繝舌ャ繝輔ぃ繧呈怏蜉ｹ縺ｫ縺吶ｋ
    SetUseZBuffer3D(true);
    SetWriteZBuffer3D(true);

    // 繝舌ャ繧ｯ繧ｫ繝ｪ繝ｳ繧ｰ繧呈怏蜉ｹ縺ｫ縺吶ｋ
    SetUseBackCulling(true);

    // 繝ｩ繧､繝・ぅ繝ｳ繧ｰ繧呈怏蜉ｹ縺ｫ縺吶ｋ
    SetUseLighting(true);
    SetLightEnable(true);

    SetGlobalAmbientLight(GetColorF(AMBIENT_VALUE, AMBIENT_VALUE, AMBIENT_VALUE, 1.0f));

    ChangeLightTypeDir(VGet(0.0f, -1.0f, 1.0f));
    SetLightDifColor(GetColorF(1.0f, 1.0f, 1.0f, 1.0f));
    SetLightSpcColor(GetColorF(LIGHT_MID_VALUE, LIGHT_MID_VALUE, LIGHT_MID_VALUE, 1.0f));
    SetLightAmbColor(GetColorF(LIGHT_MID_VALUE, LIGHT_MID_VALUE, LIGHT_MID_VALUE, 1.0f));

    // 繝輔か繧ｰ繧定ｨｭ螳壹☆繧具ｼ・ambertPS縺ｮ繝輔か繧ｰ濶ｲ繝ｻ霍晞屬縺ｨ邨ｱ荳・・
    SetFogEnable(true);
    SetFogColor(158, 184, 209);
    SetFogStartEnd(FOG_START_DISTANCE, FOG_END_DISTANCE);
}

void SceneManager::ChangeScene(std::shared_ptr<SceneBase> _scene)
{
    nextScene_ = _scene;
    isSceneChanging_ = true;
    hasStartedAsyncLoad_ = false;

    fader_->SetFade(Fader::FADE_STATE::FADE_OUT);
}

void SceneManager::PushScene(std::shared_ptr<SceneBase> _scene)
{
    scenes_.push_back(_scene);

    _scene->Load();
    _scene->EndLoad();
    _scene->Initialize();
}

void SceneManager::PopScene(void)
{
    if (scenes_.size() > 1)
    {
        scenes_.back()->Release();
        scenes_.pop_back();
    }
}

void SceneManager::JumpScene(std::shared_ptr<SceneBase> _scene)
{
    scenes_.clear();

    isSceneChanging_ = true;
    hasStartedAsyncLoad_ = true;
    scenes_.push_back(_scene);

    loading_->StartAsyncLoad([_scene]()
        {
            _scene->Load();
        });
}

void SceneManager::Update(void)
{
    if (isFirstFrame_)
    {
        isFirstFrame_ = false;

        Init3D();
        fader_->LoadFadeImage();

        ChangeScene(std::make_shared<SceneTitle>());
    }

    if (Application::GetInstance().GetGameEnd())
    {
        return;
    }

    if (isSceneChanging_)
    {
        fader_->Update();

        const bool isFadeOutFinished =
            (fader_->GetState() == Fader::FADE_STATE::FADE_OUT && fader_->GetEnd());

        if (isFadeOutFinished && nextScene_ != nullptr && !hasStartedAsyncLoad_)
        {
            hasStartedAsyncLoad_ = true;
            auto targetScene = nextScene_;
            loading_->StartAsyncLoad([targetScene]()
                {
                    targetScene->Load();
                });
        }

        loading_->Update();

        constexpr float LOAD_COMPLETE_THRESHOLD = 100.0f;

        const bool isLoadFinished =
            hasStartedAsyncLoad_ &&
            (loading_->GetProgress() >= LOAD_COMPLETE_THRESHOLD && !loading_->GetLoading());

        if (isLoadFinished && isFadeOutFinished && nextScene_ != nullptr)
        {
            for (auto& sceneElement : scenes_)
            {
                if (sceneElement != nullptr)
                {
                    sceneElement->Release();
                }
            }
            scenes_.clear();
            oldScene_ = nullptr;

            SetMouseDispFlag(true);
            nextScene_->EndLoad();
            nextScene_->Initialize();
            scenes_.push_back(nextScene_);

            nextScene_ = nullptr;
            fader_->SetFade(Fader::FADE_STATE::FADE_IN);
        }

        if (nextScene_ == nullptr && fader_->GetState() == Fader::FADE_STATE::FADE_IN)
        {
            if (fader_->GetEnd())
            {
                fader_->SetFade(Fader::FADE_STATE::NONE);
                isSceneChanging_ = false;
            }
        }
        else
        {
            return;
        }
    }

    if (oldScene_)
    {
        oldScene_->Release();
        oldScene_ = nullptr;
    }

    if (scenes_.empty())
    {
        return;
    }

    auto& currentScene = scenes_.back();

    if (currentScene)
    {
        currentScene->Update();
    }
}

void SceneManager::Draw(void)
{
    if (!scenes_.empty())
    {
        for (auto& sceneElement : scenes_)
        {
            if (sceneElement)
            {
                sceneElement->Draw();
            }
        }
    }

    // 繝輔ぉ繝ｼ繝峨ｒ蜈医↓謠冗判縺吶ｋ
    fader_->Draw();

    // 繝輔ぉ繝ｼ繝峨い繧ｦ繝医′邨ゅｏ縺｣縺ｦ縺九ｉ繝ｭ繝ｼ繝臥判髱｢繧剃ｸ翫↓驥阪・繧・
    if (isSceneChanging_ && fader_->GetState() == Fader::FADE_STATE::FADE_OUT && fader_->GetEnd())
    {
        loading_->Draw();
    }
}

void SceneManager::Release(void)
{
    if (loading_->GetLoading())
    {
        loading_->EndAsyncLoad();
    }

    for (auto& sceneElement : scenes_)
    {
        sceneElement->Release();
    }
    scenes_.clear();
}
