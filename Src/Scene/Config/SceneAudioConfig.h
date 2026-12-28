#pragma once

#include "../SceneBase.h"
#include <memory>

class SoundSystem;

/// @brief BGM・SEの音量を調整・保存するオーバーレイ設定シーン
class SceneAudioConfig : public SceneBase
{
public:

	/// @brief コンストラクタ
	/// @param soundSystem 音量を即時反映するSoundSystem（未指定ならnullptr）
	explicit SceneAudioConfig(std::shared_ptr<SoundSystem> soundSystem = nullptr);

	/// @brief デストラクタ
	~SceneAudioConfig(void) override = default;

	/// @brief シーン初期化処理（カーソル・入力エッジ状態をリセットする）
	void Initialize(void) override;

	/// @brief 入力処理・音量変更・シーン終了判定を行う
	void Update(void) override;

	/// @brief 音量設定UI（半透明背景・バー・操作ガイド）を描画する
	void Draw(void) override;

private:

	// 即時反映用のサウンドシステム参照
	std::shared_ptr<SoundSystem> soundSystem_;

	// 選択中の項目（0:BGM音量, 1:SE音量, 2:初期値に戻す, 3:保存して戻る）
	int cursorIndex_;

	// 長押し誤動作を防ぐための前フレーム入力マスク
	int prevInputMask_;

	/// @brief 現在のキーボード・ゲームパッド入力をビットマスク化する
	/// @return 現在の入力ビットマスク
	int BuildInputMask(void) const;

	/// @brief 指定項目の音量を増減し、SoundSystemへ即時反映する
	/// @param itemIndex 項目インデックス（0:BGM, 1:SE）
	/// @param delta 増減量（例：-5 または +5）
	void ChangeVolume(int itemIndex, int delta);

	/// @brief 音量のスライダーバーを描画する
	/// @param x バー左上のX座標
	/// @param y バー左上のY座標
	/// @param width バー全体の幅
	/// @param height バーの高さ
	/// @param volume 現在の音量（0〜100）
	/// @param isSelected 選択中項目なら true
	void DrawVolumeBar(int x, int y, int width, int height, int volume, bool isSelected) const;
};
