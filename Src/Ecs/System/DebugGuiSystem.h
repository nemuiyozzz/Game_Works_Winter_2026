#pragma once

#include <vector>
#include <memory>

#include "ISystem.h"
#include "../Entity.h"
#include "../Component/DebugGuiComponent.h"

class EcsRegistry;
class ColliderBase;

/// @brief 選択したエンティティのImGuiパラメータを2ウィンドウで表示・編集するシステム
class DebugGuiSystem : public ISystem
{
public:

	/// @brief コンストラクタ
	DebugGuiSystem(void);

	/// @brief デストラクタ
	~DebugGuiSystem(void) override = default;

	/// @brief 更新処理
	/// @param registry ECSレジストリ
	void Update(EcsRegistry& registry) override;

private:

	// 現在選択されているエンティティID
	Entity selectedEntity_;

	/// @brief エンティティ選択リストを描画する
	/// @param registry ECSレジストリ
	/// @param entities 表示対象のエンティティ一覧
	void DrawHierarchyGui(EcsRegistry& registry, const std::vector<Entity>& entities);

	/// @brief 選択中エンティティの詳細パラメータを描画する
	/// @param registry ECSレジストリ
	/// @param entity 選択中のエンティティ
	void DrawInspectorGui(EcsRegistry& registry, Entity entity);

	/// @brief TransformComponentのGUI項目を描画する
	/// @param registry ECSレジストリ
	/// @param entity 対象エンティティ
	void DrawTransformGui(EcsRegistry& registry, Entity entity);

	/// @brief プレイヤー移動系コンポーネントのGUI項目を描画する
	/// @param registry ECSレジストリ
	/// @param entity 対象エンティティ
	void DrawPlayerMovementGui(EcsRegistry& registry, Entity entity);

	/// @brief CollisionComponentのGUI項目を描画する
	/// @param registry ECSレジストリ
	/// @param entity 対象エンティティ
	void DrawCollisionGui(EcsRegistry& registry, Entity entity);

	/// @brief 親子関係（HierarchyComponent）の編集GUIを描画する
	void DrawHierarchyAttachGui(EcsRegistry& registry, Entity entity);

	/// @brief エンティティとその子孫を再帰的に複製する
	Entity DuplicateEntityRecursive(EcsRegistry& registry, Entity sourceEntity);

	/// @brief エンティティとその子孫を再帰的に削除する
	void DeleteEntityRecursive(EcsRegistry& registry, Entity targetEntity);

	/// @brief コライダー1スロット分のGUIを描画する（削除が押されたらtrue）
	bool DrawColliderSlotGui(
		EcsRegistry& registry,
		Entity entity,
		std::shared_ptr<ColliderBase>& collider);

	/// @brief コライダーのターゲットタグ（ホワイトリスト）GUIを描画する
	void DrawColliderTargetTagsGui(std::shared_ptr<ColliderBase>& collider);

	/// @brief コライダーの形状別パラメータGUIを描画する
	void DrawColliderShapeParamsGui(std::shared_ptr<ColliderBase>& collider);

	/// @brief Collision2DComponentのGUI項目を描画する
	/// @param registry ECSレジストリ
	/// @param entity 対象エンティティ
	void DrawCollision2DGui(EcsRegistry& registry, Entity entity);

	/// @brief CameraComponentのGUI項目を描画する
	/// @param registry ECSレジストリ
	/// @param entity 対象エンティティ
	void DrawCameraGui(EcsRegistry& registry, Entity entity);

	/// @brief StatusComponentのGUI項目を描画する
	/// @param registry ECSレジストリ
	/// @param entity 対象エンティティ
	void DrawStatusGui(EcsRegistry& registry, Entity entity);

	/// @brief 各種バイナリ・CSVへの保存ボタンを描画する
	/// @param registry ECSレジストリ
	/// @param entity 対象エンティティ
	/// @param debugGui デバッグGUIコンポーネントの設定データ
	void DrawSaveButtonGui(
		EcsRegistry& registry, Entity entity, const DebugGuiComponent& debugGui);

	void DrawSavePlayerGui(EcsRegistry& registry, Entity entity, const DebugGuiComponent& debugGui);

	void DrawSaveEnemyGui(EcsRegistry& registry, Entity entity, const DebugGuiComponent& debugGui);

	void DrawSaveCameraGui(EcsRegistry& registry, Entity entity, const DebugGuiComponent& debugGui);

	void DrawSaveStageGui(EcsRegistry& registry, const DebugGuiComponent& debugGui);
	
	void DrawSaveWeaponGui(EcsRegistry& registry, Entity entity, const DebugGuiComponent& debugGui);

	/// @brief EnemySpawnerComponentのGUI項目を描画する
	/// @param registry ECSレジストリ
	/// @param entity 対象エンティティ
	void DrawEnemySpawnerGui(EcsRegistry& registry, Entity entity);
};