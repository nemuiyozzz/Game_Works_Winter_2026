#pragma once

#include "../SceneBase.h"
#include "../../Ecs/System/Collision2DSystem.h"
#include "../../Common/Vector2.h"
#include <memory>
#include <vector>

class SoundSystem;

/// @brief キーボード／マウスおよびゲームパッドのキー設定を変更・保存するオーバーレイシーン
class SceneKeyConfig : public SceneBase
{
public:

	/// @brief コンストラクタ
	/// @param soundSystem UI操作SEを再生するSoundSystem（未指定ならnullptr）
	explicit SceneKeyConfig(std::shared_ptr<SoundSystem> soundSystem = nullptr);

	/// @brief デストラクタ
	~SceneKeyConfig(void) override = default;

	/// @brief シーン初期化処理（タブ・カーソル・入力エッジ状態をリセットする）
	void Initialize(void) override;

	/// @brief 入力処理・タブ切替・リバインド待ち処理・シーン終了判定を行う
	void Update(void) override;

	/// @brief キーコンフィグUI（タブ・一覧・入力待ち表示）を描画する
	void Draw(void) override;

private:

	// UI操作SE再生用のサウンドシステム参照
	std::shared_ptr<SoundSystem> soundSystem_;

	// 選択中のタブ（false:キーボード／マウス, true:ゲームパッド）
	bool isGamepadTab_;

	// 選択中の項目（0〜6:各アクション, 7:初期値に戻す, 8:保存して戻る）
	int cursorIndex_;

	// リバインド用の入力待ち状態か
	bool isWaitingInput_;

	// 入力待ち開始直後のキー離し待ちフラグ（誤爆防止）
	bool waitReleaseBeforeRebind_;

	// 前フレームの入力マスク
	int prevInputMask_;

	// 前フレームのタブ切替キー押下状態
	bool prevTabLeftPressed_;
	bool prevTabRightPressed_;

	// 2D当たり判定によるマウス選択管理
	Collision2DSystem collision2DSystem_;
	Entity cursorEntity_;
	std::vector<Entity> buttonEntities_;
	Vector2F prevMousePos_;
	bool prevLeftMousePressed_;

	/// @brief 2D当たり判定用のカーソル・各項目ボタンを生成する
	void SetupUiColliders(void);

	/// @brief 入力待ち状態に応じて全ボタンの2D当たり判定ON/OFFを切り替える
	/// @param isActive 当たり判定を有効にするなら true、無効にするなら false
	void SetUiButtonsActive(bool isActive);

	/// @brief 現在のマウス座標と2D当たり判定を更新し、ホバー項目インデックスを返す
	/// @return ホバー中の項目インデックス（未ホバーなら -1）
	int UpdateMouseHoverByCollider(void);

	/// @brief 現在のキーボード・ゲームパッド入力をビットマスク化する
	/// @return 現在の入力ビットマスク
	int BuildInputMask(void) const;

	/// @brief いずれかのキー・マウスボタン・主要Padボタンが押下中か調べる
	/// @return 何か1つでも押されていれば true
	bool IsAnyRebindInputPressed(void) const;
};
