#pragma once

#include <memory>
#include <string>
#include <functional>
#include <unordered_map>

#include "Entity.h"
#include "Component/EnemyComponent.h"
#include "../Engine/Physics/Collider/ColliderBase.h"
#include "../Engine/System/ExternalLoader/ActorDataLoader.h"

class EcsRegistry;

/// @brief アクターの生成レシピを管理・実行するファサードクラス
class ActorFactory
{
public:

	// エンティティ生成関数の型定義
	using RecipeFunc = std::function<Entity(EcsRegistry&)>;

	/// @brief 標準のアクターレシピを一括登録する
	static void RegisterDefaultRecipes(void);

	/// @brief 新しいアクターの生成レシピを外部から追加登録する
	/// @param actorName アクターの識別名
	/// @param recipe 生成処理を行う関数またはラムダ式
	static void RegisterRecipe(const std::wstring& actorName, RecipeFunc recipe);

	/// @brief 登録されたレシピ名をもとにアクターを生成する
	/// @param registry 登録先のECSレジストリ
	/// @param actorName 生成したいアクターの識別名
	/// @return 生成されたエンティティID
	static Entity CreateActor(EcsRegistry& registry, const std::wstring& actorName);

	/// @brief カメラエンティティを生成する
	/// @param registry 登録先のECSレジストリ
	/// @param targetEntity 追従対象となるエンティティID
	/// @return 生成されたカメラのエンティティID
	static Entity CreateCamera(EcsRegistry& registry, Entity targetEntity);

private:

	// 登録された生成レシピのマップ
	static std::unordered_map<std::wstring, RecipeFunc> recipes_;

	/// @brief インスタンス化禁止
	ActorFactory(void) = delete;
	~ActorFactory(void) = delete;

	/// @brief プレイヤーエンティティを生成する内部レシピ
	/// @param registry 登録先のECSレジストリ
	/// @return 生成されたプレイヤーのエンティティID
	static Entity BuildPlayer(EcsRegistry& registry);

	/// @brief 剣エンティティを生成する内部レシピ
	/// @param registry 登録先のECSレジストリ
	/// @return 生成された剣のエンティティID
	static Entity BuildSword(EcsRegistry& registry);

	/// @brief エネミーエンティティを生成する内部レシピ
	/// @param registry 登録先のECSレジストリ
	/// @return 生成されたエネミーのエンティティID
	static Entity BuildEnemy(EcsRegistry& registry);

	/// @brief 中ボスエンティティを生成する内部レシピ
	/// @param registry 登録先のECSレジストリ
	/// @return 生成された中ボスのエンティティID
	static Entity BuildMiniBoss(EcsRegistry& registry);

	/// @brief ボス（大ボス）エンティティを生成する内部レシピ
	/// @param registry 登録先のECSレジストリ
	/// @return 生成されたボスのエンティティID
	static Entity BuildBoss(EcsRegistry& registry);

	/// @brief エネミー系エンティティの共通生成処理
	static Entity BuildEnemyByType(
		EcsRegistry& registry,
		const wchar_t* modelKey,
		EnemyComponent::ENEMY_TYPE enemyType,
		const char* guiPrefix);

	/// @brief スカイボックスエンティティを生成する内部レシピ
	/// @param registry 登録先のECSレジストリ
	/// @return 生成されたスカイボックスのエンティティID
	static Entity BuildSkyBox(EcsRegistry& registry);

	/// @brief バイナリスロットデータから対応するコライダーインスタンスを生成する
	static std::shared_ptr<ColliderBase> CreateColliderFromSlot(
		const ActorDataLoader::ColliderSlotBinaryData& slot,
		ColliderBase::TAG selfTag,
		int modelHandle);
};