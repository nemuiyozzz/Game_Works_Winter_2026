#include "../../Pch.h"
#include "StageManager.h"
#include "StageBase.h"
#include "../../Common/Fader.h"
#include "../../Common/Loading.h"
#include "../../Ecs/Component/TransformComponent.h"
#include "../../Ecs/Component/VelocityComponent.h"
#include "../../Ecs/Component/CameraComponent.h"
#include "../../Ecs/Component/EnemyComponent.h"
#include "../../Ecs/Component/DamageAreaComponent.h"
#include "../../Ecs/Component/CollisionComponent.h"
#include "../../Ecs/Component/EffectComponent.h"
#include "../../Ecs/Component/HierarchyComponent.h"
#include "../../Ecs/Component/PlayerStateComponent.h"
#include "../../Ecs/Component/StatusComponent.h"
#include "../../Ecs/Component/AnimationComponent.h"
#include "../../Ecs/Component/ModelComponent.h"
#include "../../Ecs/Component/ActorMasterComponent.h"
#include "../../Ecs/Component/WeaponInventoryComponent.h"
#include "../../Ecs/System/PlayerState/PlayerActions.h"
#include "../../Ecs/System/PlayerState/PlayerIdleState.h"
#include "../../Engine/Physics/Collider/ColliderBase.h"
#include "../../Engine/Utility/UtilityMath.h"
#include <EffekseerForDXLib.h>

namespace
{
	constexpr int LOAD_COMPLETE_THRESHOLD = 100;
}

StageManager::StageManager(EcsRegistry& registry, Entity playerEntity)
	: ecsRegistry_(registry)
	, playerEntity_(playerEntity)
	, currentStage_(nullptr)
	, nextStage_(nullptr)
	, oldStage_(nullptr)
	, isStageChangeing_(false)
{
	fader_ = std::make_unique<Fader>();
	loading_ = std::make_unique<Loading>();
}

StageManager::~StageManager(void)
{
	Release();
}

void StageManager::Initialize(void)
{
	fader_->Initialize();
	loading_->Initialize();
}

void StageManager::Update(void)
{
	if (isStageChangeing_)
	{
		fader_->Update();

		const bool isFaderOutFinished =
			(fader_->GetState() == Fader::FADE_STATE::FADE_OUT && fader_->GetEnd());

		if (isFaderOutFinished && nextStage_ != nullptr && !hasStartedAsyncLoad_)
		{
			hasStartedAsyncLoad_ = true;
			auto targetStage = nextStage_;
			loading_->StartAsyncLoad([targetStage]()
				{
					targetStage->Load();
				});
		}

		loading_->Update();

		const bool isLoadFinished =
			hasStartedAsyncLoad_ &&
			(loading_->GetProgress() >= LOAD_COMPLETE_THRESHOLD && !loading_->GetLoading());

		if (isLoadFinished && isFaderOutFinished && nextStage_ != nullptr)
		{
			if (currentStage_ != nullptr)
			{
				oldStage_ = currentStage_;
				oldStage_->Release();
				oldStage_ = nullptr;
			}

			CleanupBeforeStageTransition();

			nextStage_->EndLoad();
			nextStage_->Initialize();
			currentStage_ = nextStage_;
			nextStage_ = nullptr;

			ResetPlayerTransform();

			fader_->SetFade(Fader::FADE_STATE::FADE_IN);
		}

		if (nextStage_ == nullptr &&
			fader_->GetState() == Fader::FADE_STATE::FADE_IN &&
			fader_->GetEnd())
		{
			fader_->SetFade(Fader::FADE_STATE::NONE);
			isStageChangeing_ = false;
		}

		return;
	}

	if (currentStage_ != nullptr)
	{
		currentStage_->Update();
	}
}

void StageManager::DrawStage(void)
{
	if (currentStage_ != nullptr)
	{
		currentStage_->Draw();
	}
}

void StageManager::DrawOverlay(void)
{
	fader_->Draw();

	if (IsLoadingScreenActive())
	{
		loading_->Draw();
	}
}

bool StageManager::IsLoadingScreenActive(void) const
{
	return isStageChangeing_ &&
		fader_->GetState() == Fader::FADE_STATE::FADE_OUT &&
		fader_->GetEnd();
}

void StageManager::Release(void)
{
	if (loading_->GetLoading())
	{
		loading_->EndAsyncLoad();
	}

	if (currentStage_ != nullptr)
	{
		currentStage_->Release();
		currentStage_ = nullptr;
	}

	nextStage_ = nullptr;
	oldStage_ = nullptr;
}

void StageManager::ChangeStage(std::shared_ptr<StageBase> nextStage)
{
	if (isStageChangeing_ || nextStage == nullptr)
	{
		return;
	}

	nextStage_ = nextStage;
	isStageChangeing_ = true;
	hasStartedAsyncLoad_ = false;

	fader_->SetFade(Fader::FADE_STATE::FADE_OUT);
}

void StageManager::SetupFirstStage(std::shared_ptr<StageBase> firstStage)
{
	if (firstStage == nullptr) { return; }

	currentStage_ = firstStage;
	currentStage_->Load();
	currentStage_->EndLoad();
	currentStage_->Initialize();

	ResetPlayerTransform();
}

void StageManager::ResetPlayerTransform(void)
{
	if (playerEntity_ == NULL_ENTITY || currentStage_ == nullptr)
	{
		return;
	}

	if (ecsRegistry_.HasComponent<TransformComponent>(playerEntity_))
	{
		TransformComponent& playerTransform =
			ecsRegistry_.GetComponent<TransformComponent>(playerEntity_);

		VECTOR spawnPosition = currentStage_->GetPlayerSpawnPosition();
		playerTransform.position = spawnPosition;
		playerTransform.localPosition = spawnPosition;
		playerTransform.previousPosition = spawnPosition;
	}

	if (ecsRegistry_.HasComponent<VelocityComponent>(playerEntity_))
	{
		VelocityComponent& playerVelocity =
			ecsRegistry_.GetComponent<VelocityComponent>(playerEntity_);

		playerVelocity.velocity = UtilityMath::VECTOR_ZERO;
		playerVelocity.acceleration = UtilityMath::VECTOR_ZERO;
	}

	auto cameras = ecsRegistry_.GetEntitiesWith<CameraComponent>();
	for (Entity camEntity : cameras)
	{
		ecsRegistry_.GetComponent<CameraComponent>(camEntity).hasSmoothedState = false;
	}
}

void StageManager::CleanupBeforeStageTransition(void)
{
	std::vector<Entity> entitiesToDestroy;

	// 1. 残存する敵（およびその子エンティティ）を破棄対象に追加
	auto enemies = ecsRegistry_.GetEntitiesWith<EnemyComponent>();
	for (Entity enemy : enemies)
	{
		if (ecsRegistry_.HasComponent<HierarchyComponent>(enemy))
		{
			const auto& hierarchy = ecsRegistry_.GetComponent<HierarchyComponent>(enemy);
			for (Entity child : hierarchy.children)
			{
				entitiesToDestroy.push_back(child);
			}
		}
		entitiesToDestroy.push_back(enemy);
	}

	// 2. 残存するダメージエリアを破棄対象に追加
	auto damageAreas = ecsRegistry_.GetEntitiesWith<DamageAreaComponent>();
	for (Entity area : damageAreas)
	{
		entitiesToDestroy.push_back(area);
	}

	// 3. 残存するドロップ報酬オーブを破棄対象に追加
	auto colEntities = ecsRegistry_.GetEntitiesWith<CollisionComponent>();
	for (Entity colEnt : colEntities)
	{
		const auto& colComp = ecsRegistry_.GetComponent<CollisionComponent>(colEnt);
		for (const auto& col : colComp.colliders)
		{
			if (col != nullptr && col->GetCollisionTag() == ColliderBase::TAG::REWARD)
			{
				entitiesToDestroy.push_back(colEnt);
				break;
			}
		}
	}

	for (Entity target : entitiesToDestroy)
	{
		if (ecsRegistry_.HasComponent<EffectComponent>(target))
		{
			auto& effect = ecsRegistry_.GetComponent<EffectComponent>(target);
			if (effect.playHandle != -1)
			{
				StopEffekseer3DEffect(effect.playHandle);
				effect.playHandle = -1;
			}
			effect.isLoop = false;
			effect.isPlayRequested = false;
		}
		ecsRegistry_.DestroyEntity(target);
	}

	// 4. プレイヤーの一時状態・アニメーション・当たり判定履歴を初期化
	if (playerEntity_ == NULL_ENTITY)
	{
		return;
	}

	if (ecsRegistry_.HasComponent<CollisionComponent>(playerEntity_))
	{
		ecsRegistry_.GetComponent<CollisionComponent>(playerEntity_).hitEntities.clear();
	}

	if (ecsRegistry_.HasComponent<EffectComponent>(playerEntity_))
	{
		auto& pEffect = ecsRegistry_.GetComponent<EffectComponent>(playerEntity_);
		if (pEffect.playHandle != -1)
		{
			StopEffekseer3DEffect(pEffect.playHandle);
			pEffect.playHandle = -1;
		}
		pEffect.isLoop = false;
		pEffect.isPlayRequested = false;
	}

	if (ecsRegistry_.HasComponent<StatusComponent>(playerEntity_))
	{
		auto& status = ecsRegistry_.GetComponent<StatusComponent>(playerEntity_);

		// レベル・経験値・成長ステータスを初期値（ActorMasterComponent）へ戻す
		status.level = 1;
		status.currentExperience = 0;
		auto masters = ecsRegistry_.GetEntitiesWith<ActorMasterComponent>();
		if (!masters.empty())
		{
			const auto& master = ecsRegistry_.GetComponent<ActorMasterComponent>(masters.front());
			if (master.isPlayerLoaded)
			{
				status.maxHp = master.playerData.maxHp;
				status.attackPower = master.playerData.attackPower;
				status.defensePower = master.playerData.defensePower;
				status.nextLevelExperience = master.playerData.nextLevelExperience;
				status.growthHp = master.playerData.growthHp;
				status.growthAttack = master.playerData.growthAttack;
				status.growthDefense = master.playerData.growthDefense;
			}
		}

		status.currentHp = status.maxHp;
		status.invincibleTimer = 0.0f;
		status.delayedHpRatio = 1.0f;
		status.hpDelayTimer = 0.0f;
	}

	if (ecsRegistry_.HasComponent<WeaponInventoryComponent>(playerEntity_))
	{
		auto& inventory = ecsRegistry_.GetComponent<WeaponInventoryComponent>(playerEntity_);
		for (auto& slot : inventory.rightSlots)
		{
			if (slot.weaponEntity != NULL_ENTITY)
			{
				ecsRegistry_.DestroyEntity(slot.weaponEntity);
				slot.weaponEntity = NULL_ENTITY;
			}
			slot.weaponId = -1;
		}
		for (auto& slot : inventory.leftSlots)
		{
			if (slot.weaponEntity != NULL_ENTITY)
			{
				ecsRegistry_.DestroyEntity(slot.weaponEntity);
				slot.weaponEntity = NULL_ENTITY;
			}
			slot.weaponId = -1;
		}

#ifdef _DEBUG
		inventory.rightSlots[0].weaponId = 0; // MODEL_AXE
		inventory.rightSlots[1].weaponId = 1; // MODEL_HAMMER
		inventory.rightSlots[2].weaponId = 2; // MODEL_PICKAXE
		inventory.leftSlots[0].weaponId = 3;  // MODEL_CLAYMORE
		inventory.leftSlots[1].weaponId = 4;  // MODEL_SWORD
		inventory.leftSlots[2].weaponId = 5;  // MODEL_LONG_SWORD
#else
		inventory.rightSlots[0].weaponId = 4; // MODEL_SWORD
		inventory.leftSlots[0].weaponId = 4;  // MODEL_SWORD
#endif // _DEBUG
		inventory.activeRightIndex = 0;
		inventory.activeLeftIndex = 0;
	}

	if (ecsRegistry_.HasComponent<PlayerStateComponent>(playerEntity_))
	{
		auto& state = ecsRegistry_.GetComponent<PlayerStateComponent>(playerEntity_);
		state.stateTimer = 0.0f;
		state.comboStep = 0;
		state.isNextComboBuffered = false;
		state.maxStamina = 100.0f;
		state.stamina = state.maxStamina;
		state.staminaRecoveryDelayTimer = 0.0f;
		state.isTouchingBlessing = false;
		state.wasTouchingBlessing = false;
		state.isBlessingSealed = false;
		state.isBlessingMenuOpen = false;
		state.isFullMapOpen = false;
		state.touchingRewardEntity = NULL_ENTITY;
		state.isRewardMenuOpen = false;
		state.isInventoryOpen = false;
		state.isTitleConfirmOpen = false;
		state.skillCooldownTimer = 0.0f;
		state.isClawAiming = false;
		state.isClawWireActive = false;
		state.artsGauge = state.maxArtsGauge;
		state.spiritSpringCooldown = 0.0f;
		state.isSprinting = false;
		state.flaskCount = state.maxFlaskCount;
		state.flaskCooldownTimer = 0.0f;
		state.isInDamageArea = false;
		state.resultState = PlayerStateComponent::RESULT_STATE::NONE;
		state.resultElapsedTime = 0.0f;
		state.isResultTransitionStarted = false;
		state.isTouchingRoundtable = false;
		state.isSortieRequested = false;
		state.isTouchingTutorialDoor = false;
		state.isTutorialRequested = false;
		state.isReturnToLobbyRequested = false;

		// プレイヤーのアニメーション状態を完全リセット（死亡姿勢や前モーションの残存を防止）
		if (ecsRegistry_.HasComponent<AnimationComponent>(playerEntity_))
		{
			auto& animComp = ecsRegistry_.GetComponent<AnimationComponent>(playerEntity_);
			const int modelHandle = ecsRegistry_.HasComponent<ModelComponent>(playerEntity_)
				? ecsRegistry_.GetComponent<ModelComponent>(playerEntity_).modelHandle
				: -1;

			if (modelHandle != -1)
			{
				for (auto& anim : animComp.animations)
				{
					if (anim.attachNumber != -1)
					{
						MV1DetachAnim(modelHandle, anim.attachNumber);
						anim.attachNumber = -1;
					}
					anim.currentStep = 0.0f;
				}
				const int frameNum = MV1GetFrameNum(modelHandle);
				for (int i = 0; i < 2 && i < frameNum; ++i)
				{
					MV1ResetFrameUserLocalMatrix(modelHandle, i);
				}
			}

			animComp.playType = -1;
			animComp.previousType = -1;
			animComp.isLoop = false;
			animComp.isPaused = false;
			animComp.blendTime = 0.0f;
			animComp.blendTimer = 0.0f;
		}

		PlayerActions actionFacade(ecsRegistry_, playerEntity_);
		state.currentState = std::make_shared<PlayerIdleState>();
		state.currentState->EnterState(actionFacade);
	}
}