#pragma once

#include <memory>
#include "../SceneBase.h"
#include "../Stage/StageManager.h"
#include "../../Ecs/EcsWorld.h"
#include "../../Ecs/Entity.h"
#include "../../Ecs/Component/WeaponMasterComponent.h"
#include "../../Ecs/Component/ActorMasterComponent.h"

/// @brief ゲーム本編のシーンクラス
class SceneGame : public SceneBase
{
public:

	/// @brief コンストラクタ
	SceneGame(void);

	/// @brief デストラクタ
	~SceneGame(void) override;

	/// @brief リソースの読み込み処理
	void Load(void) override;

	/// @brief 初期化処理
	void Initialize(void) override;

	/// @brief 更新処理
	void Update(void) override;

	/// @brief 描画処理
	void Draw(void) override;

	/// @brief 解放処理
	void Release(void) override;

private:

	// ECS・ステージ管理関連
	EcsWorld ecsWorld_;                          // ECS統括ファサード
	std::unique_ptr<StageManager> stageManager_; // ステージ管理

	// 主要エンティティID関連
	Entity playerEntity_; // プレイヤーエンティティID
	Entity cameraEntity_; // カメラエンティティID
	Entity skyBoxEntity_; // スカイボックスエンティティID

	// ロード済みマスターデータ（Initialize時にEcsRegistryへ登録）
	WeaponMasterComponent preloadedWeaponMaster_;
	ActorMasterComponent preloadedActorMaster_;

	int defeatedEnemyCount_;
	float dayElapsedTime_;        // 1日サイクル用の経過時間（秒）
	bool isBossDeathEffectPlayed_; // ボス死亡エフェクト再生済みフラグ

	/// @brief 1日の経過に合わせてスカイドームとフォグ色を更新する
	void UpdateSkyDayCycle(float deltaTime);

	/// @brief ゲーム内リザルト演出の進行とタイトル自動復帰を更新する（リザルト中ならtrue）
	bool UpdateInGameResultFlow(EcsRegistry& registry, float deltaTime);

	/// @brief 全エネミーの死亡アニメーション開始（スタン解除優先）と終了後の消滅を管理する
	void UpdateEnemyDeathSequences(EcsRegistry& registry);
};