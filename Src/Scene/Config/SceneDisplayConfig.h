#pragma once

#include "../SceneBase.h"
#include <memory>

class SoundSystem;

/// @brief 画面モード（ウィンドウ／フルスクリーン）をその場で切り替え・保存するオーバーレイ設定シーン
class SceneDisplayConfig : public SceneBase
{
public:

	/// @brief コンストラクタ
	/// @param soundSystem UI操作SEを再生するSoundSystem（未指定ならnullptr）
	explicit SceneDisplayConfig(std::shared_ptr<SoundSystem> soundSystem = nullptr);

	/// @brief デストラクタ
	~SceneDisplayConfig(void) override = default;

	/// @brief シーン初期化処理（カーソル・入力エッジ状態をリセットする）
	void Initialize(void) override;

	/// @brief 入力処理・画面モード切替・シーン終了判定を行う
	void Update(void) override;

	/// @brief 画面設定UI（背景パネル・項目・操作ガイド）を描画する
	void Draw(void) override;

private:

	// UI操作SE再生用のサウンドシステム参照
	std::shared_ptr<SoundSystem> soundSystem_;

	// 選択中の項目（0:画面モード, 1:初期値に戻す, 2:保存して戻る）
	int cursorIndex_;

	// 長押し誤動作を防ぐための前フレーム入力マスク
	int prevInputMask_;

	/// @brief 現在のキーボード・ゲームパッド入力をビットマスク化する
	/// @return 現在の入力ビットマスク
	int BuildInputMask(void) const;

	/// @brief 画面モードを設定へ反映し、ChangeWindowModeで即時切り替える
	/// @param isFullscreen フルスクリーンにするなら true、ウィンドウモードなら false
	void ApplyWindowMode(bool isFullscreen);
};
