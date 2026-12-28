#pragma once

#include <DxLib.h>
#include "ISystem.h"
#include "../EcsRegistry.h"
#include "../Entity.h"
#include "../Component/StatusComponent.h"
#include "../../Engine/System/ExternalLoader/WeaponDataLoader.h"
#include "../../Engine/Graphics/Shader/ShaderRenderer.h"

struct PlayerStateComponent;

/// @brief プレイヤーのHUDを2D描画するシステムクラス
class HudDrawSystem : public ISystem
{
public:

	/// @brief コンストラクタ 
	HudDrawSystem(void) = default;

	/// @brief デストラクタ 
	~HudDrawSystem(void) override = default;

	/// @brief HUDの描画を更新する
	/// @param registry ECSデータベース
	void Update(EcsRegistry& registry) override;

private:

	// 雨シェーダ関連
	std::unique_ptr<ShaderRenderer> rainRenderer_; // 雨シェーダー描画用
	float rainIntensity_ = 0.0f;                   // 雨エフェクトの不透明度
	float rainTime_ = 0.0f;                        // シェーダーへ渡す経過時間

	/// @brief 現在HPの割合（0.0〜1.0）を計算する
	float CalcHpRatio(const StatusComponent& status) const;

	/// @brief 遅延ダメージ追従割合を更新する
	void UpdateDelayedHp(StatusComponent& status, float hpRatio, float deltaTime) const;

	/// @brief プレイヤーの最大値（HP/スタミナ）に応じた動的バー幅を算出する
	int CalcDynamicBarWidth(
		float maxValue, float baseValue, int baseWidth,
		float pixelsPerUnit, int minWidth, int maxWidth) const;

	/// @brief UIパネル用の背景画像を描画する（未ロード時は単色フォールバック）
	void DrawUiPanelBackground(
		int x, int y, int width, int height,
		int alpha = 215, unsigned int fallbackColor = 0x1a1a1a) const;

	/// @brief 左右端の装飾幅を維持したまま横幅を伸縮して描画する（3スライス描画）
	void DrawThreeSliceGraph(
		int x, int y, int totalWidth, int height,
		int graphHandle, int texWidth, int texHeight, int capWidth) const;

	/// @brief チャージ進行度（0.0〜1.0）に応じてアイコンが下から徐々に明るく輝き、完了時に発光する描画
	void DrawGlowingChargeIcon(
		int centerX, int centerY,
		int iconHandle, double scale,
		float chargeRatio, bool isReady,
		int fallbackRadius, unsigned int glowColor) const;

	/// @brief IMAGES_HUD_FONTの分割ハンドル配列（ASCII＋日本語 256セル）を取得する
	const int* GetHudFontGlyphHandles(void) const;

	/// @brief 文字に対応するIMAGES_HUD_FONT内のセル番号を返す（未登録時は-1）
	int GetHudFontGlyphIndex(wchar_t ch) const;

	/// @brief 切り分けフォント1文字あたりの送り幅を返す
	float GetSpriteGlyphAdvance(wchar_t ch, float scale) const;

	/// @brief 切り分けフォント文字列の描画横幅を算出する
	int GetSpriteTextWidth(const wchar_t* text, float scale) const;

	/// @brief 切り分けフォント（IMAGES_HUD_FONT）を用いてASCII/日本語文字列を描画する
	void DrawSpriteText(int x, int y, const wchar_t* text, float scale, unsigned int color) const;

	/// @brief 切り分けフォントを用いて影付きテキストを描画する
	void DrawShadowText(int x, int y, const wchar_t* text, unsigned int color) const;

	/// @brief 武器IDから武器マスターデータを検索する
	const WeaponDataLoader::WeaponBinaryData* FindWeaponMasterById(
		EcsRegistry& registry, int weaponId) const;

	/// @brief 武器IDに対応する武器アイコン画像ハンドルを取得する
	int GetWeaponIconHandle(int weaponId) const;

	/// @brief 武器IDに対応する日本語表示名を返す
	const wchar_t* GetWeaponDisplayName(int weaponId) const;

	/// @brief 武器種別の日本語表示名を返す
	const wchar_t* GetWeaponTypeDisplayName(int weaponType) const;

	/// @brief プレイヤー自身のHP・スタミナ・スキル/アーツHUDを描画する
	void DrawPlayerHud(
		EcsRegistry& registry, float deltaTime,
		int frameHandle, const int gaugeHandles[3]) const;

	/// @brief 攻撃を受けた雑魚敵の頭上にHPバーを描画する
	void DrawNormalEnemyHpBars(EcsRegistry& registry, float deltaTime) const;

	/// @brief ロックオン中の敵の胴体位置にロックオンマーカーを描画する
	void DrawLockOnMarker(EcsRegistry& registry) const;

	/// @brief 交戦中の中ボス・ボスのHPバーを画面下部に描画する
	void DrawMiniBossHpBar(
		EcsRegistry& registry, float deltaTime,
		int frameHandle, const int gaugeHandles[3]) const;

	/// @brief 祝福（レベルアップメニュー・操作ガイド）UIを描画する
	void DrawBlessingUi(EcsRegistry& registry) const;

	/// @brief ワールド座標(X, Z)を全体マップ上のスクリーン座標に変換する
	void WorldToMapPos(
		const VECTOR& worldPos,
		int mapCenterX, int mapCenterY, int mapHalfSize, float worldHalfExtent,
		int& outX, int& outY) const;

	/// @brief 全体マップ（Mキーで開閉）を描画する
	void DrawFullMap(EcsRegistry& registry) const;

	/// @brief 中ボス撃破報酬「潜在する力（3択武器選択）」UIを描画する
	void DrawRewardUi(EcsRegistry& registry) const;

	/// @brief ロビーの円卓・扉接触時のプロンプト（出撃／チュートリアル）を描画する
	void DrawSortieUi(EcsRegistry& registry) const;

	/// @brief チュートリアル中の操作説明ガイドUIを描画する
	void DrawTutorialUi(EcsRegistry& registry) const;

	/// @brief Tab装備インベントリ（右手3＋左手3スロット）UIを描画する
	void DrawInventoryUi(EcsRegistry& registry) const;

	/// @brief Escキーによるタイトル画面戻り確認UIを描画する
	void DrawTitleConfirmUi(EcsRegistry& registry) const;

	/// @brief 画面左下の聖杯瓶（エスト瓶）スロットを描画する
	void DrawFlaskSlot(const PlayerStateComponent& state) const;

	/// @brief 左寄せ縦長メニューの共通背景・タイトル・区切り線を描画する
	/// @brief サイドメニューの共通背景パネルとタイトルを描画する
	/// @param title パネル上部に表示するタイトル文字列
	/// @param drawDivider タイトル下の区切り横線を描画するか
	void DrawSideMenuPanel(const wchar_t* title, bool drawDivider = true) const;

	/// @brief ダメージエリア滞在時の雨ポストエフェクトを描画する
	void DrawDamageAreaRainEffect(EcsRegistry& registry, float deltaTime);

	/// @brief ゲーム内リザルト（勝利・敗北）のフェードイン／アウトUIを描画する
	void DrawResultUi(EcsRegistry& registry) const;
};

