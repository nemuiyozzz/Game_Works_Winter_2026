#include "../../Pch.h"
#include "HudDrawSystem.h"
#include "../Component/PlayerInputComponent.h"
#include "../Component/StatusComponent.h"
#include "../Component/PlayerStateComponent.h"
#include "../Component/EnemyComponent.h"
#include "../Component/TransformComponent.h"
#include "../Component/CameraComponent.h"
#include "../Component/CollisionComponent.h"
#include "../Component/DamageAreaComponent.h"
#include "../Component/RewardDropComponent.h"
#include "../Component/WeaponInventoryComponent.h"
#include "../Component/WeaponMasterComponent.h"
#include "../../Engine/Physics/Collider/ColliderBox.h"
#include "../../Application.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/System/Time/TimeManager.h"
#include "../../Engine/System/Input/KeyConfInputManager.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include "../../Engine/Graphics/Shader/ShaderParameters.h"

namespace
{
	// プレイヤーHUD描画用の定数
	constexpr int LEVEL_ORB_X = 28;       // 左上レベルオーブのX座標
	constexpr int LEVEL_ORB_Y = 20;       // 左上レベルオーブのY座標
	constexpr int LEVEL_ORB_SIZE = 84;    // レベルオーブ画像サイズ
	constexpr int BAR_BASE_X = 112;       // バーの左上基準X座標（オーブの右側）
	constexpr int HP_BAR_Y = 38;          // HPバーのY座標
	constexpr int STAMINA_BAR_Y = 62;     // スタミナバーのY座標
	constexpr int GAUGE_TEX_WIDTH = 520;  // ゲージ画像の全体幅
	constexpr int GAUGE_TEX_HEIGHT = 18;  // ゲージ画像の高さ
	constexpr int INNER_MARGIN_X = 2;     // 四角形フレーム左右の枠線の太さ
	constexpr int INNER_MARGIN_Y = 2;     // フレーム上下の枠線の太さ
	constexpr int INNER_MAX_WIDTH = GAUGE_TEX_WIDTH - (INNER_MARGIN_X * 2);
	constexpr int BAR_BG_ALPHA = 200;               // ゲージ背景画像の透過度
	constexpr float HP_BAR_BASE_STAT = 100.0f;      // HPバー基準最大値
	constexpr int HP_BAR_BASE_WIDTH = 260;          // HPバー基本幅
	constexpr float HP_BAR_PIXELS_PER_UNIT = 1.8f;  // HP増加1あたりの幅加算量
	constexpr int HP_BAR_MIN_WIDTH = 200;           // HPバー最小幅
	constexpr int HP_BAR_MAX_WIDTH = 680;           // HPバー最大幅
	constexpr float STAMINA_BAR_BASE_STAT = 100.0f; // スタミナバー基準最大値
	constexpr int STAMINA_BAR_BASE_WIDTH = 220;     // スタミナバー基本幅
	constexpr float STAMINA_BAR_PIXELS_PER_UNIT = 2.4f;
	constexpr int STAMINA_BAR_MIN_WIDTH = 180;      // スタミナバー最小幅
	constexpr int STAMINA_BAR_MAX_WIDTH = 640;      // スタミナバー最大幅

	// 画面下部中央のスキル・アーツアイコン配置定数
	constexpr int SKILL_ICON_OFFSET_X = -70; // 画面中央からのスキルアイコンXオフセット
	constexpr int ARTS_ICON_OFFSET_X = 70;   // 画面中央からのアーツアイコンXオフセット
	constexpr int BOTTOM_ICON_CENTER_Y = Application::SCREEN_SIZE_Y - 82; // アイコン中心Y座標
	constexpr double BOTTOM_ICON_SCALE = 0.96;      // スキル・アーツ共通アイコン描画倍率
	constexpr int BOTTOM_ICON_FALLBACK_RADIUS = 46; // 代替円描画時の共通半径
	constexpr int BOTTOM_KEY_HINT_OFFSET_Y = 44;    // アイコン中心からキーヒントまでのYオフセット
	constexpr float KEY_HINT_TEXT_SCALE = 0.68f;    // キーヒント共通文字倍率

	// 雑魚敵 頭上HPバー用の定数
	constexpr float ENEMY_HEAD_OFFSET_Y = 15.0f;  // 敵の足元から頭上バーまでのYオフセット
	constexpr int ENEMY_BAR_WIDTH = 96;           // 頭上バーの横幅
	constexpr int ENEMY_BAR_HEIGHT = 7;           // 頭上バーの高さ
	constexpr int ENEMY_BAR_BORDER = 1;           // 頭上バーの外枠の太さ

	// 中ボス 画面下部HPバー用の定数（スキル・アーツアイコンのすぐ上）
	constexpr int BOSS_BAR_WIDTH = 960;
	constexpr int BOSS_BAR_HEIGHT = 18;
	constexpr int BOSS_BAR_X = (Application::SCREEN_SIZE_X - BOSS_BAR_WIDTH) / 2;
	constexpr int BOSS_BAR_Y = Application::SCREEN_SIZE_Y - 172;
	constexpr int BOSS_NAME_OFFSET_X = INNER_MARGIN_X;
	constexpr int BOSS_NAME_OFFSET_Y = -24;
	constexpr const wchar_t* MINI_BOSS_DISPLAY_NAME = L"中ボス";
	constexpr const wchar_t* BOSS_DISPLAY_NAME = L"城主の騎士（ボス）";

	// ダメージ追従ゲージのアニメーション定数
	constexpr float HP_DELAY_WAIT_TIME = 0.35f; // 減り始めるまでのタメ時間（秒）
	constexpr float HP_DELAY_SPEED = 0.65f;     // 追従減少速度（割合/秒）

	// 色の定義 (DxLibのカラーコード)
	constexpr unsigned int COLOR_BG = 0x1a1a1a;          // 背景色（暗いグレー）
	constexpr unsigned int COLOR_BORDER = 0x0d0d0d;      // 頭上バー外枠色
	constexpr unsigned int COLOR_HP = 0xc8242c;          // HP色（深紅）
	constexpr unsigned int COLOR_DELAYED_HP = 0xe88a96;  // 遅延ダメージ色（薄ピンク）
	constexpr unsigned int COLOR_STAMINA = 0x33cc44;     // スタミナ色（緑）
	constexpr unsigned int COLOR_TEXT = 0xefefef;        // 文字色
	constexpr unsigned int COLOR_TEXT_SHADOW = 0x000000; // 影色
	constexpr unsigned int COLOR_GOLD = 0xe6c86e;        // 強調・祝福ゴールド色
	constexpr unsigned int COLOR_SKILL = 0x44bbff;       // スキル（クロー）ゲージ色
	constexpr unsigned int COLOR_ARTS = 0xffaa22;        // アーツゲージ色
	constexpr unsigned int COLOR_DISABLED = 0x777777;         // 選択不可（経験値不足）色
	constexpr unsigned int COLOR_FLASK_EMPTY_TEXT = 0x888888; // 聖杯瓶残数0時の文字色
	constexpr unsigned int COLOR_MENU_FRAME = 0x8a7950;       // メニュー枠線色

	// 左下装備・聖杯瓶スロット配置・描画定数
	constexpr int EQUIP_SLOT_WIDTH = 64;             // スロット横幅
	constexpr int EQUIP_SLOT_HEIGHT = 74;            // スロット高さ
	constexpr int EQUIP_SLOT_BASE_X = 34;            // 左端基準X座標
	constexpr int EQUIP_SLOT_MARGIN_BOTTOM = 28;     // 画面下端からの余白
	constexpr int EQUIP_SLOT_BASE_Y =
		Application::SCREEN_SIZE_Y - EQUIP_SLOT_HEIGHT - EQUIP_SLOT_MARGIN_BOTTOM;
	constexpr int EQUIP_SLOT_GAP = 10;               // スロット間の隙間
	constexpr int EQUIP_SLOT_DISPLAY_COUNT = 2;      // 左右の武器スロット表示数
	constexpr int SLOT_BG_ALPHA = 170;               // スロット背景の透過度
	constexpr int SLOT_ICON_PADDING_X = 4;           // アイコン左右余白
	constexpr int SLOT_ICON_PADDING_TOP = 8;         // アイコン上余白
	constexpr int SLOT_ICON_PADDING_BOTTOM = 4;      // アイコン下余白
	constexpr int SLOT_KEY_LABEL_OFFSET_X = 6;       // キーガイド文字Xオフセット
	constexpr int SLOT_KEY_LABEL_OFFSET_Y = 4;       // キーガイド文字Yオフセット
	constexpr int FLASK_SLOT_EXTRA_GAP = 10;         // 武器スロットと聖杯瓶スロットの追加間隔
	constexpr int FLASK_EMPTY_BRIGHTNESS = 90;       // 残数0時の描画輝度
	constexpr int DEFAULT_DRAW_BRIGHTNESS = 255;     // 標準の描画輝度
	constexpr int FLASK_COUNT_OFFSET_X = 22;         // 残数テキストの右端からのオフセット
	constexpr int FLASK_COUNT_OFFSET_Y = 28;         // 残数テキストの下端からのオフセット
	constexpr float FLASK_COUNT_TEXT_SCALE = 0.85f;  // 残数テキストの描画倍率
	constexpr const wchar_t* FLASK_KEY_LABEL = L"1"; // 聖杯瓶使用キー表示文字列

	// スプライトフォント文字送り幅関連定数
	constexpr wchar_t ASCII_BOUNDARY_CODE = 0x80;    // ASCIIと全角文字の境界コード
	constexpr float GLYPH_ADVANCE_FULLWIDTH = 30.0f; // 全角文字の送り幅
	constexpr float GLYPH_ADVANCE_NARROW = 11.0f;    // 細い文字・記号の送り幅
	constexpr float GLYPH_ADVANCE_MEDIUM = 15.0f;    // 中幅文字・記号の送り幅
	constexpr float GLYPH_ADVANCE_WIDE = 24.0f;      // 幅広文字の送り幅
	constexpr float GLYPH_ADVANCE_DEFAULT = 18.0f;   // 標準ASCII文字の送り幅

	// 祝福ガイド・レベルアップ通知関連定数
	constexpr int PROMPT_WIDTH = 420;
	constexpr int PROMPT_HEIGHT = 40;
	constexpr int PROMPT_X = (Application::SCREEN_SIZE_X - PROMPT_WIDTH) / 2;
	constexpr int PROMPT_Y = Application::SCREEN_SIZE_Y - 230;
	constexpr int NOTICE_X = (Application::SCREEN_SIZE_X / 2) - 60;
	constexpr int NOTICE_Y = 120;

	// 左寄せ縦長メニュー共通レイアウト定数
	constexpr int SIDE_MENU_X = 32;
	constexpr int SIDE_MENU_Y = 24;
	constexpr int SIDE_MENU_W = 520;
	constexpr int SIDE_MENU_H = Application::SCREEN_SIZE_Y - (SIDE_MENU_Y * 2);
	constexpr int SIDE_MENU_PADDING_X = 28;
	constexpr int SIDE_MENU_LINE_MARGIN_X = 20;
	constexpr int SIDE_MENU_TITLE_Y = SIDE_MENU_Y + 24;
	constexpr int SIDE_MENU_DIVIDER_Y = SIDE_MENU_Y + 56;
	constexpr int SIDE_MENU_CONTENT_Y = SIDE_MENU_Y + 84;
	constexpr int SIDE_MENU_GUIDE_Y1 = SIDE_MENU_Y + SIDE_MENU_H - 64;
	constexpr int SIDE_MENU_GUIDE_Y2 = SIDE_MENU_Y + SIDE_MENU_H - 34;
	constexpr int SIDE_MENU_DIM_ALPHA = 90;
	constexpr int SIDE_MENU_BG_ALPHA = 220;
	constexpr unsigned int SIDE_MENU_BG_FALLBACK = 0x151e2e;
	constexpr unsigned int PANEL_FRAME_COLOR = 0x6f86a8;
	constexpr int SIDE_MENU_BUTTON_W = SIDE_MENU_W - (SIDE_MENU_PADDING_X * 2);
	constexpr int SIDE_MENU_BUTTON_H = 40;
	constexpr int SIDE_MENU_BUTTON_ALPHA = 200;
	constexpr int SIDE_MENU_SELECTED_ALPHA = 235;
	constexpr unsigned int SIDE_MENU_BUTTON_BG = 0x18202c;
	constexpr unsigned int SIDE_MENU_SELECTED_BG = 0x1e2838;

	// 雨ポストエフェクト用の定数
	constexpr float RAIN_FADE_SPEED = 2.0f;     // 不透明度のフェード速度（秒あたり）
	constexpr float RAIN_MIN_INTENSITY = 0.0f;  // 雨エフェクト最小不透明度
	constexpr float RAIN_MAX_INTENSITY = 1.0f;  // 雨エフェクト最大不透明度
	constexpr float RAIN_DEFAULT_SCALE = 1.0f;  // 画面全体への描画スケール

	// ゲーム内リザルトフェードUI用の定数
	constexpr float RESULT_UI_DELAY = 0.0f;        // 敗北直後に即表示開始
	constexpr float RESULT_FADE_IN_END = 0.25f;    // 0.25秒でUIをくっきり表示
	constexpr float RESULT_HOLD_END = 5.25f;       // 表示完了から5秒後に暗転開始
	constexpr float RESULT_FADE_OUT_END = 8.0f;    // 暗転完了時刻（秒）
	constexpr float VICTORY_UI_DELAY = 1.6f;       // 勝利時：ボス死亡アニメ途中に表示開始
	constexpr float VICTORY_FADE_IN_END = 2.4f;    // 勝利時：0.8秒かけてゆっくりフェードイン
	constexpr float VICTORY_HOLD_END = 6.8f;       // 勝利時：余韻を残した後に暗転開始
	constexpr float VICTORY_FADE_OUT_END = 9.0f;   // 勝利時：暗転完了時刻（秒）
	constexpr int RESULT_BACKDROP_ALPHA = 0;      // UI表示中の背景暗幕は出さない
	constexpr int RESULT_FULL_ALPHA = 255;          // 最大不透明度
	constexpr int RESULT_FALLBACK_HALF_H = 72;      // 画像未ロード時バナーの半高さ
	constexpr int RESULT_SUBTITLE_OFFSET_Y = 128;   // サブタイトルの画面中央からのYオフセット
	constexpr float RESULT_SUBTITLE_SCALE = 0.9f;   // サブタイトルの文字スケール
	constexpr unsigned int COLOR_VICTORY_TEXT = 0xf2d27a; // 勝利時の文字色
	constexpr unsigned int COLOR_DEFEAT_TEXT = 0xcc222a;  // 敗北時の文字色
}

float HudDrawSystem::CalcHpRatio(const StatusComponent& status) const
{
	float ratio = (status.maxHp > 0)
		? static_cast<float>(status.currentHp) / static_cast<float>(status.maxHp)
		: 0.0f;
	return (std::max)(0.0f, (std::min)(1.0f, ratio));
}

void HudDrawSystem::UpdateDelayedHp(StatusComponent& status, float hpRatio, float deltaTime) const
{
	if (hpRatio < status.delayedHpRatio)
	{
		if (status.hpDelayTimer < HP_DELAY_WAIT_TIME)
		{
			status.hpDelayTimer += deltaTime;
		}
		else
		{
			status.delayedHpRatio = (std::max)(hpRatio, status.delayedHpRatio - (HP_DELAY_SPEED * deltaTime));
		}
	}
	else
	{
		status.delayedHpRatio = hpRatio;
		status.hpDelayTimer = 0.0f;
	}
}

void HudDrawSystem::DrawUiPanelBackground(
	int x, int y, int width, int height,
	int alpha, unsigned int fallbackColor) const
{
	const int bgHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_UI_PANEL_BG");
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	if (bgHandle != -1)
	{
		DrawExtendGraph(x, y, x + width, y + height, bgHandle, FALSE);
	}
	else
	{
		DrawBox(x, y, x + width, y + height, fallbackColor, TRUE);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void HudDrawSystem::DrawThreeSliceGraph(
	int x, int y, int totalWidth, int height,
	int graphHandle, int texWidth, int texHeight, int capWidth) const
{
	if (graphHandle == -1 || totalWidth <= 0 || height <= 0)
	{
		return;
	}

	const int srcCenterWidth = texWidth - (capWidth * 2);
	const int dstCenterWidth = (std::max)(0, totalWidth - (capWidth * 2));

	// 左端
	DrawRectExtendGraph(
		x, y, x + capWidth, y + height,
		0, 0, capWidth, texHeight,
		graphHandle, TRUE);

	// 中央（伸縮）
	if (dstCenterWidth > 0 && srcCenterWidth > 0)
	{
		DrawRectExtendGraph(
			x + capWidth, y, x + capWidth + dstCenterWidth, y + height,
			capWidth, 0, srcCenterWidth, texHeight,
			graphHandle, TRUE);
	}

	// 右端
	DrawRectExtendGraph(
		x + capWidth + dstCenterWidth, y, x + totalWidth, y + height,
		texWidth - capWidth, 0, capWidth, texHeight,
		graphHandle, TRUE);
}

int HudDrawSystem::CalcDynamicBarWidth(
	float maxValue, float baseValue, int baseWidth,
	float pixelsPerUnit, int minWidth, int maxWidth) const
{
	const int rawWidth = baseWidth + static_cast<int>((maxValue - baseValue) * pixelsPerUnit);
	return (std::max)(minWidth, (std::min)(maxWidth, rawWidth));
}

const WeaponDataLoader::WeaponBinaryData* HudDrawSystem::FindWeaponMasterById(
	EcsRegistry& registry, int weaponId) const
{
	if (weaponId < 0)
	{
		return nullptr;
	}
	auto masters = registry.GetEntitiesWith<WeaponMasterComponent>();
	if (masters.empty())
	{
		return nullptr;
	}
	const auto& data = registry.GetComponent<WeaponMasterComponent>(masters.front()).data;
	auto it = data.idToIndexMap.find(weaponId);
	if (it == data.idToIndexMap.end())
	{
		return nullptr;
	}
	return &data.weapons[it->second];
}

void HudDrawSystem::DrawGlowingChargeIcon(
	int centerX, int centerY,
	int iconHandle, double scale,
	float chargeRatio, bool isReady,
	int fallbackRadius, unsigned int glowColor) const
{
	const float clamped = (std::max)(0.0f, (std::min)(1.0f, chargeRatio));
	const float pulse = 0.5f + 0.5f * std::sin(TimeManager::GetInstance().GetGameTime() * 4.0f);

	if (iconHandle != -1)
	{
		// ベースとして未チャージ部分（暗め）を全体描画
		SetDrawBright(65, 65, 78);
		DrawRotaGraph(centerX, centerY, scale, 0.0, iconHandle, TRUE);
		SetDrawBright(255, 255, 255);

		// チャージ済み領域を下端から上へ向かって明るく＋加算発光で上書き
		if (clamped > 0.0f)
		{
			int texW = 0;
			int texH = 0;
			GetGraphSize(iconHandle, &texW, &texH);
			const int drawW = static_cast<int>(static_cast<double>(texW) * scale);
			const int drawH = static_cast<int>(static_cast<double>(texH) * scale);
			const int left = centerX - (drawW / 2) - 4;
			const int right = centerX + (drawW / 2) + 4;
			const int top = centerY - (drawH / 2);
			const int bottom = top + drawH;
			const int fillTop = bottom - static_cast<int>(static_cast<float>(drawH) * clamped);

			SetDrawArea(left, fillTop, right, bottom + 4);
			DrawRotaGraph(centerX, centerY, scale, 0.0, iconHandle, TRUE);

			const int addAlpha = isReady
				? static_cast<int>(80.0f + 55.0f * pulse)
				: static_cast<int>(45.0f + 55.0f * clamped);
			SetDrawBlendMode(DX_BLENDMODE_ADD, addAlpha);
			DrawRotaGraph(centerX, centerY, scale, 0.0, iconHandle, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

			SetDrawArea(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y);
		}
	}
	else
	{
		DrawCircle(centerX, centerY, fallbackRadius, isReady ? glowColor : COLOR_DISABLED, FALSE, 2);
	}
}

const int* HudDrawSystem::GetHudFontGlyphHandles(void) const
{
	static int glyphHandles[304]{};
	static bool isInitialized = false;
	if (!isInitialized)
	{
		std::fill(std::begin(glyphHandles), std::end(glyphHandles), -1);
		Resource fontRes = ResourceManager::GetInstance().Load(L"IMAGES_HUD_FONT");
		if (fontRes.GetHandleId() != -1)
		{
			fontRes.CopyHandle(glyphHandles);
			isInitialized = true;
		}
	}
	return glyphHandles;
}

int HudDrawSystem::GetHudFontGlyphIndex(wchar_t ch) const
{
	static std::unordered_map<wchar_t, int> glyphIndexMap;
	static bool isMapInitialized = false;
	if (!isMapInitialized)
	{
		for (int code = 32; code < 127; ++code)
		{
			glyphIndexMap[static_cast<wchar_t>(code)] = code - 32;
		}

		// HudFont.png の 96番目以降に対応する日本語グリフテーブル
		static constexpr const wchar_t* JP_GLYPH_TABLE =
			L"…←↑→↓▲◆○、。「」いえかがきしじすたつてでなにのはへべまめりるれを"
			L"アイウォキクグケスセソタットドナハバビピプヘベボマミモャヤルレロン・ー"
			L"上下不中主伐倍備入全剣力動十可右呑周命器回囲在地城士夜大字安定尽左帯御必戻所手択持撃攻敵明替最朝未機武決消游潜特率画祝福移空能致装要触討調費足選閉防面騎（）：？出チュリ"
			L"シテム音量設ブ切同枠オディフサズ暗ワ変更初期値保存反転感度操作表示有効無割当待ェさ適応起再";
		int index = 96;
		for (const wchar_t* p = JP_GLYPH_TABLE; *p != L'\0'; ++p)
		{
			glyphIndexMap[*p] = index++;
		}
		isMapInitialized = true;
	}

	auto it = glyphIndexMap.find(ch);
	return (it != glyphIndexMap.end()) ? it->second : -1;
}

float HudDrawSystem::GetSpriteGlyphAdvance(wchar_t ch, float scale) const
{
	if (ch >= ASCII_BOUNDARY_CODE)
	{
		return GLYPH_ADVANCE_FULLWIDTH * scale;
	}

	switch (ch)
	{
	case L' ':
	case L'.':
	case L',':
	case L':':
	case L';':
	case L'\'':
	case L'!':
	case L'|':
	case L'i':
	case L'l':
	case L'I':
		return GLYPH_ADVANCE_NARROW * scale;

	case L'[':
	case L']':
	case L'(':
	case L')':
	case L'/':
	case L'-':
	case L'1':
		return GLYPH_ADVANCE_MEDIUM * scale;

	case L'W':
	case L'M':
	case L'm':
	case L'w':
	case L'@':
		return GLYPH_ADVANCE_WIDE * scale;

	default:
		return GLYPH_ADVANCE_DEFAULT * scale;
	}
}

int HudDrawSystem::GetSpriteTextWidth(const wchar_t* text, float scale) const
{
	if (text == nullptr)
	{
		return 0;
	}
	float total = 0.0f;
	for (const wchar_t* p = text; *p != L'\0'; ++p)
	{
		total += GetSpriteGlyphAdvance(*p, scale);
	}
	return static_cast<int>(total);
}

void HudDrawSystem::DrawSpriteText(int x, int y, const wchar_t* text, float scale, unsigned int color) const
{
	if (text == nullptr)
	{
		return;
	}
	const int* handles = GetHudFontGlyphHandles();
	const int r = static_cast<int>((color >> 16) & 0xff);
	const int g = static_cast<int>((color >> 8) & 0xff);
	const int b = static_cast<int>(color & 0xff);

	SetDrawBright(r, g, b);
	float cursorX = static_cast<float>(x);
	const float centerY = static_cast<float>(y) + (32.0f * scale);

	for (const wchar_t* p = text; *p != L'\0'; ++p)
	{
		const wchar_t ch = *p;
		const float adv = GetSpriteGlyphAdvance(ch, scale);
		const int glyphIdx = GetHudFontGlyphIndex(ch);
		if (glyphIdx >= 0 && glyphIdx < 304 && ch != L' ')
		{
			const int handle = handles[glyphIdx];
			if (handle != -1)
			{
				DrawRotaGraphF(cursorX + (adv * 0.5f), centerY, static_cast<double>(scale), 0.0, handle, TRUE);
			}
		}
		cursorX += adv;
	}
	SetDrawBright(255, 255, 255);
}

int HudDrawSystem::GetWeaponIconHandle(int weaponId) const
{
	if (weaponId < 0 || weaponId > 5)
	{
		return -1;
	}
	const std::wstring key = L"IMAGE_WEAPON_ICON_" + std::to_wstring(weaponId);
	return ResourceManager::GetInstance().GetHandleId(key);
}

const wchar_t* HudDrawSystem::GetWeaponDisplayName(int weaponId) const
{
	switch (weaponId)
	{
	case 0: return L"バトルアックス";
	case 1: return L"ウォーハンマー";
	case 2: return L"ヘビーピッケル";
	case 3: return L"クレイモア";
	case 4: return L"ナイトソード";
	case 5: return L"ロングソード";
	default: return L"未装備";
	}
}

const wchar_t* HudDrawSystem::GetWeaponTypeDisplayName(int weaponType) const
{
	switch (static_cast<WEAPON_TYPE>(weaponType))
	{
	case WEAPON_TYPE::COLOSSAL_WEAPON:  return L"特大武器";
	case WEAPON_TYPE::GREATSWORD:       return L"大剣";
	default:                            return L"武器";
	}
}

void HudDrawSystem::DrawPlayerHud(
	EcsRegistry& registry, float deltaTime,
	int frameHandle, const int gaugeHandles[3]) const
{
	std::vector<Entity> players =
		registry.GetEntitiesWith<PlayerInputComponent, StatusComponent, PlayerStateComponent>();
	if (players.empty())
	{
		return;
	}

	Entity playerEntity = players[0];
	StatusComponent& status = registry.GetComponent<StatusComponent>(playerEntity);
	const PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);

	float hpRatio = CalcHpRatio(status);
	UpdateDelayedHp(status, hpRatio, deltaTime);

	float staminaRatio = (state.maxStamina > 0.0f)
		? (state.stamina / state.maxStamina)
		: 0.0f;
	staminaRatio = (std::max)(0.0f, (std::min)(1.0f, staminaRatio));

	// 左上レベルオーブ＋レベル数値
	const int levelOrbHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_LEVEL_ORB");

	if (levelOrbHandle != -1)
	{
		DrawGraph(LEVEL_ORB_X, LEVEL_ORB_Y, levelOrbHandle, TRUE);
	}
	else
	{
		DrawCircle(
			LEVEL_ORB_X + (LEVEL_ORB_SIZE / 2),
			LEVEL_ORB_Y + (LEVEL_ORB_SIZE / 2),
			36, COLOR_SKILL, FALSE, 2);
	}

	const int orbCenterX = LEVEL_ORB_X + (LEVEL_ORB_SIZE / 2);
	const int orbCenterY = LEVEL_ORB_Y + (LEVEL_ORB_SIZE / 2);
	wchar_t lvBuf[16]{};
	swprintf_s(lvBuf, L"%d", status.level);
	const float lvScale = 0.90f;
	const int lvW = GetSpriteTextWidth(lvBuf, lvScale);

	DrawSpriteText(orbCenterX - (lvW / 2), orbCenterY - static_cast<int>(32.0f * lvScale), lvBuf, lvScale, COLOR_TEXT);

	// 右上の経験値
	constexpr int EXP_BOX_W = 220;
	constexpr int EXP_BOX_H = 32;
	constexpr int EXP_BOX_X = Application::SCREEN_SIZE_X - EXP_BOX_W - 24;
	constexpr int EXP_BOX_Y = 26;
	const int expFrameHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_EXP_FRAME");

	if (expFrameHandle != -1)
	{
		DrawGraph(EXP_BOX_X, EXP_BOX_Y, expFrameHandle, TRUE);
	}
	else
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 175);
		DrawBox(EXP_BOX_X, EXP_BOX_Y, EXP_BOX_X + EXP_BOX_W, EXP_BOX_Y + EXP_BOX_H, COLOR_BG, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	wchar_t expText[32]{};
	swprintf_s(expText, L"%d", status.currentExperience);
	const float expScale = 0.78f;
	const int expTextWidth = GetSpriteTextWidth(expText, expScale);
	const int expTextX = EXP_BOX_X + EXP_BOX_W - 24 - expTextWidth;

	DrawSpriteText(expTextX, EXP_BOX_Y - 8, expText, expScale, COLOR_TEXT);
	DrawSpriteText(
		EXP_BOX_X + EXP_BOX_W - 108, EXP_BOX_Y + EXP_BOX_H - 2,
		L"[M] MAP", KEY_HINT_TEXT_SCALE, COLOR_TEXT);

	// 左下の武器スロット枠
	int equippedIds[EQUIP_SLOT_DISPLAY_COUNT] = { -1, -1 };

	if (registry.HasComponent<WeaponInventoryComponent>(playerEntity))
	{
		const auto& inv = registry.GetComponent<WeaponInventoryComponent>(playerEntity);
		equippedIds[0] = inv.leftSlots[inv.activeLeftIndex].weaponId;
		equippedIds[1] = inv.rightSlots[inv.activeRightIndex].weaponId;
	}

	for (int i = 0; i < EQUIP_SLOT_DISPLAY_COUNT; ++i)
	{
		const int sx = EQUIP_SLOT_BASE_X + (i * (EQUIP_SLOT_WIDTH + EQUIP_SLOT_GAP));

		DrawUiPanelBackground(sx, EQUIP_SLOT_BASE_Y, EQUIP_SLOT_WIDTH, EQUIP_SLOT_HEIGHT, SLOT_BG_ALPHA, COLOR_BG);
		DrawBox(sx, EQUIP_SLOT_BASE_Y, sx + EQUIP_SLOT_WIDTH, EQUIP_SLOT_BASE_Y + EQUIP_SLOT_HEIGHT, COLOR_MENU_FRAME, FALSE);

		const int iconHandle = GetWeaponIconHandle(equippedIds[i]);

		if (iconHandle != -1)
		{
			DrawExtendGraph(sx + SLOT_ICON_PADDING_X, EQUIP_SLOT_BASE_Y + SLOT_ICON_PADDING_TOP, sx + EQUIP_SLOT_WIDTH - SLOT_ICON_PADDING_X, EQUIP_SLOT_BASE_Y + EQUIP_SLOT_HEIGHT - SLOT_ICON_PADDING_BOTTOM, iconHandle, TRUE);
		}

		const wchar_t* slotLabel = (i == 0) ? L"L" : L"R";
		DrawFormatString(sx + SLOT_KEY_LABEL_OFFSET_X, EQUIP_SLOT_BASE_Y + SLOT_KEY_LABEL_OFFSET_Y, COLOR_GOLD, L"%ls", slotLabel);
	}

	// 回復瓶スロット描画
	DrawFlaskSlot(state);

	// HPバーの描画（最大HPに応じて横幅が変動）
	const int hpBarWidth = CalcDynamicBarWidth(static_cast<float>(status.maxHp), HP_BAR_BASE_STAT, HP_BAR_BASE_WIDTH, HP_BAR_PIXELS_PER_UNIT, HP_BAR_MIN_WIDTH, HP_BAR_MAX_WIDTH);
	const int hpInnerWidth = (std::max)(1, hpBarWidth - (INNER_MARGIN_X * 2));

	DrawUiPanelBackground(BAR_BASE_X + INNER_MARGIN_X, HP_BAR_Y + INNER_MARGIN_Y, hpInnerWidth, GAUGE_TEX_HEIGHT - (INNER_MARGIN_Y * 2), BAR_BG_ALPHA, COLOR_BG);

	if (gaugeHandles[0] != -1 && gaugeHandles[1] != -1)
	{
		const int delayedSrcW = static_cast<int>(GAUGE_TEX_WIDTH * status.delayedHpRatio);
		const int delayedDstW = static_cast<int>(hpBarWidth * status.delayedHpRatio);
		if (delayedSrcW > 0 && delayedDstW > 0)
		{
			DrawRectExtendGraph(
				BAR_BASE_X, HP_BAR_Y,
				BAR_BASE_X + delayedDstW, HP_BAR_Y + GAUGE_TEX_HEIGHT,
				0, 0, delayedSrcW, GAUGE_TEX_HEIGHT,
				gaugeHandles[1], TRUE);
		}

		const int currentSrcW = static_cast<int>(GAUGE_TEX_WIDTH * hpRatio);
		const int currentDstW = static_cast<int>(hpBarWidth * hpRatio);
		if (currentSrcW > 0 && currentDstW > 0)
		{
			DrawRectExtendGraph(
				BAR_BASE_X, HP_BAR_Y,
				BAR_BASE_X + currentDstW, HP_BAR_Y + GAUGE_TEX_HEIGHT,
				0, 0, currentSrcW, GAUGE_TEX_HEIGHT,
				gaugeHandles[0], TRUE);
		}
	}
	else
	{
		const int currentHpWidth = static_cast<int>(hpInnerWidth * hpRatio);
		if (currentHpWidth > 0)
		{
			DrawBox(
				BAR_BASE_X + INNER_MARGIN_X, HP_BAR_Y + INNER_MARGIN_Y,
				BAR_BASE_X + INNER_MARGIN_X + currentHpWidth, HP_BAR_Y + GAUGE_TEX_HEIGHT - INNER_MARGIN_Y,
				COLOR_HP, TRUE);
		}
	}

	if (frameHandle != -1)
	{
		DrawExtendGraph(
			BAR_BASE_X, HP_BAR_Y,
			BAR_BASE_X + hpBarWidth, HP_BAR_Y + GAUGE_TEX_HEIGHT,
			frameHandle, TRUE);
	}

	// スタミナバーの描画
	const int staminaBarWidth = CalcDynamicBarWidth(state.maxStamina, STAMINA_BAR_BASE_STAT, STAMINA_BAR_BASE_WIDTH, STAMINA_BAR_PIXELS_PER_UNIT, STAMINA_BAR_MIN_WIDTH, STAMINA_BAR_MAX_WIDTH);
	const int staminaInnerWidth = (std::max)(1, staminaBarWidth - (INNER_MARGIN_X * 2));

	DrawUiPanelBackground(BAR_BASE_X + INNER_MARGIN_X, STAMINA_BAR_Y + INNER_MARGIN_Y, staminaInnerWidth, GAUGE_TEX_HEIGHT - (INNER_MARGIN_Y * 2), BAR_BG_ALPHA, COLOR_BG);

	if (gaugeHandles[2] != -1)
	{
		const int currentSrcW = static_cast<int>(GAUGE_TEX_WIDTH * staminaRatio);
		const int currentDstW = static_cast<int>(staminaBarWidth * staminaRatio);
		if (currentSrcW > 0 && currentDstW > 0)
		{
			DrawRectExtendGraph(
				BAR_BASE_X, STAMINA_BAR_Y,
				BAR_BASE_X + currentDstW, STAMINA_BAR_Y + GAUGE_TEX_HEIGHT,
				0, 0, currentSrcW, GAUGE_TEX_HEIGHT,
				gaugeHandles[2], TRUE);
		}
	}
	else
	{
		const int currentStaminaWidth = static_cast<int>(staminaInnerWidth * staminaRatio);
		if (currentStaminaWidth > 0)
		{
			DrawBox(
				BAR_BASE_X + INNER_MARGIN_X, STAMINA_BAR_Y + INNER_MARGIN_Y,
				BAR_BASE_X + INNER_MARGIN_X + currentStaminaWidth, STAMINA_BAR_Y + GAUGE_TEX_HEIGHT - INNER_MARGIN_Y,
				COLOR_STAMINA, TRUE);
		}
	}

	if (frameHandle != -1)
	{
		DrawExtendGraph(
			BAR_BASE_X, STAMINA_BAR_Y,
			BAR_BASE_X + staminaBarWidth, STAMINA_BAR_Y + GAUGE_TEX_HEIGHT,
			frameHandle, TRUE);
	}

	// 画面下部中央：スキル・アーツアイコン表示
	const int screenCenterX = Application::SCREEN_SIZE_X / 2;
	const bool isUsingGamepad =
		(KeyConfInputManager::GetInstance().GetActiveInputDevice() ==
			KeyConfInputManager::ACTIVE_INPUT_DEVICE::GAMEPAD);

	// スキルアイコン
	const int skillCenterX = screenCenterX + SKILL_ICON_OFFSET_X;
	const int skillCenterY = BOTTOM_ICON_CENTER_Y;
	const int skillIconHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_SKILL_ICON");
	const bool isSkillReady = (state.skillCooldownTimer <= 0.0f);
	const float skillRatio = (state.skillMaxCooldown > 0.0f)
		? (1.0f - (state.skillCooldownTimer / state.skillMaxCooldown))
		: 1.0f;

	DrawGlowingChargeIcon(
		skillCenterX, skillCenterY,
		skillIconHandle, BOTTOM_ICON_SCALE,
		skillRatio, isSkillReady,
		BOTTOM_ICON_FALLBACK_RADIUS, COLOR_SKILL);

	const wchar_t* skillKeyText = isUsingGamepad ? L"LT+Y" : L"E";
	const int skillKeyW = GetSpriteTextWidth(skillKeyText, KEY_HINT_TEXT_SCALE);
	DrawSpriteText(
		skillCenterX - (skillKeyW / 2), skillCenterY + BOTTOM_KEY_HINT_OFFSET_Y,
		skillKeyText, KEY_HINT_TEXT_SCALE, isSkillReady ? COLOR_SKILL : COLOR_TEXT);

	// アーツアイコン
	const int artsCenterX = screenCenterX + ARTS_ICON_OFFSET_X;
	const int artsCenterY = BOTTOM_ICON_CENTER_Y;
	const int artsIconHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_ARTS_ICON");
	const float artsRatio = (state.maxArtsGauge > 0.0f)
		? (state.artsGauge / state.maxArtsGauge)
		: 0.0f;
	const bool isArtsReady = (state.artsGauge >= state.maxArtsGauge);

	DrawGlowingChargeIcon(
		artsCenterX, artsCenterY,
		artsIconHandle, BOTTOM_ICON_SCALE,
		artsRatio, isArtsReady,
		BOTTOM_ICON_FALLBACK_RADIUS, COLOR_ARTS);

	const wchar_t* artsKeyText = isUsingGamepad ? L"RT+Y" : L"R";
	const int artsKeyW = GetSpriteTextWidth(artsKeyText, KEY_HINT_TEXT_SCALE);
	DrawSpriteText(
		artsCenterX - (artsKeyW / 2), artsCenterY + BOTTOM_KEY_HINT_OFFSET_Y,
		artsKeyText, KEY_HINT_TEXT_SCALE, isArtsReady ? COLOR_GOLD : COLOR_TEXT);
}

void HudDrawSystem::DrawNormalEnemyHpBars(EcsRegistry& registry, float deltaTime) const
{
	std::vector<Entity> enemies =
		registry.GetEntitiesWith<EnemyComponent, StatusComponent, TransformComponent>();

	for (Entity enemyEntity : enemies)
	{
		EnemyComponent& enemyComp = registry.GetComponent<EnemyComponent>(enemyEntity);
		if (enemyComp.enemyType != EnemyComponent::ENEMY_TYPE::NORMAL)
		{
			continue;
		}

		if (enemyComp.hpBarDisplayTimer > 0.0f)
		{
			enemyComp.hpBarDisplayTimer = (std::max)(0.0f, enemyComp.hpBarDisplayTimer - deltaTime);
		}

		StatusComponent& status = registry.GetComponent<StatusComponent>(enemyEntity);
		float hpRatio = CalcHpRatio(status);
		UpdateDelayedHp(status, hpRatio, deltaTime);

		const bool shouldShowHpBar =
			(enemyComp.hpBarDisplayTimer > 0.0f) || (status.currentHp < status.maxHp);
		if (status.currentHp <= 0 || !shouldShowHpBar)
		{
			continue;
		}

		const TransformComponent& transform = registry.GetComponent<TransformComponent>(enemyEntity);
		VECTOR headWorldPos = VAdd(transform.position, VGet(0.0f, ENEMY_HEAD_OFFSET_Y, 0.0f));
		VECTOR screenPos = ConvWorldPosToScreenPos(headWorldPos);

		// カメラの前方（0 < z < 1）に投影されている場合のみ描画
		if (screenPos.z <= 0.0f || screenPos.z >= 1.0f)
		{
			continue;
		}

		const int barX = static_cast<int>(screenPos.x) - (ENEMY_BAR_WIDTH / 2);
		const int barY = static_cast<int>(screenPos.y);

		// 画面外ならスキップ
		if (barX + ENEMY_BAR_WIDTH < 0 || barX > Application::SCREEN_SIZE_X ||
			barY + ENEMY_BAR_HEIGHT < 0 || barY > Application::SCREEN_SIZE_Y)
		{
			continue;
		}

		// 外枠と半透明背景
		DrawBox(
			barX - ENEMY_BAR_BORDER, barY - ENEMY_BAR_BORDER,
			barX + ENEMY_BAR_WIDTH + ENEMY_BAR_BORDER, barY + ENEMY_BAR_HEIGHT + ENEMY_BAR_BORDER,
			COLOR_BORDER, TRUE);

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 190);
		DrawBox(barX, barY, barX + ENEMY_BAR_WIDTH, barY + ENEMY_BAR_HEIGHT, COLOR_BG, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

		// 遅延ダメージバー（薄ピンク）
		int delayedWidth = static_cast<int>(ENEMY_BAR_WIDTH * status.delayedHpRatio);
		if (delayedWidth > 0)
		{
			DrawBox(barX, barY, barX + delayedWidth, barY + ENEMY_BAR_HEIGHT, COLOR_DELAYED_HP, TRUE);
		}

		// 現在HPバー（深紅）
		int currentWidth = static_cast<int>(ENEMY_BAR_WIDTH * hpRatio);
		if (currentWidth > 0)
		{
			DrawBox(barX, barY, barX + currentWidth, barY + ENEMY_BAR_HEIGHT, COLOR_HP, TRUE);
		}
	}
}

void HudDrawSystem::DrawMiniBossHpBar(
	EcsRegistry& registry, float deltaTime,
	int frameHandle, const int gaugeHandles[3]) const
{
	auto players = registry.GetEntitiesWith<PlayerInputComponent, TransformComponent>();
	const bool hasPlayerPos = !players.empty();
	const VECTOR playerPos = hasPlayerPos
		? registry.GetComponent<TransformComponent>(players.front()).position
		: VGet(0.0f, 0.0f, 0.0f);
	constexpr float BOSS_HP_BAR_HIDE_DIST_SQ = 450.0f * 450.0f;

	std::vector<Entity> enemies =
		registry.GetEntitiesWith<EnemyComponent, StatusComponent>();

	for (Entity enemyEntity : enemies)
	{
		EnemyComponent& enemyComp = registry.GetComponent<EnemyComponent>(enemyEntity);
		if (enemyComp.enemyType != EnemyComponent::ENEMY_TYPE::MINI_BOSS &&
			enemyComp.enemyType != EnemyComponent::ENEMY_TYPE::BOSS)
		{
			continue;
		}

		if (enemyComp.hpBarDisplayTimer > 0.0f)
		{
			enemyComp.hpBarDisplayTimer = (std::max)(0.0f, enemyComp.hpBarDisplayTimer - deltaTime);
		}

		StatusComponent& status = registry.GetComponent<StatusComponent>(enemyEntity);
		float hpRatio = CalcHpRatio(status);
		UpdateDelayedHp(status, hpRatio, deltaTime);

		bool isWithinDisplayRange = true;
		if (hasPlayerPos && registry.HasComponent<TransformComponent>(enemyEntity))
		{
			const VECTOR& bossPos = registry.GetComponent<TransformComponent>(enemyEntity).position;
			const float dx = bossPos.x - playerPos.x;
			const float dy = bossPos.y - playerPos.y;
			const float dz = bossPos.z - playerPos.z;
			isWithinDisplayRange = ((dx * dx) + (dy * dy) + (dz * dz) <= BOSS_HP_BAR_HIDE_DIST_SQ);
		}

		const bool isEngaged = isWithinDisplayRange &&
			(enemyComp.isPlayerDetected || (enemyComp.hpBarDisplayTimer > 0.0f));

		if (status.currentHp <= 0 || !isEngaged)
		{
			continue;
		}

		// ボス名（影付き）
		const wchar_t* displayName =
			(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS)
				? BOSS_DISPLAY_NAME
				: MINI_BOSS_DISPLAY_NAME;
		const int nameX = BOSS_BAR_X + BOSS_NAME_OFFSET_X;
		const int nameY = BOSS_BAR_Y + BOSS_NAME_OFFSET_Y;
		DrawString(nameX + 1, nameY + 1, displayName, COLOR_TEXT_SHADOW);
		DrawString(nameX, nameY, displayName, COLOR_TEXT);

		// 背景
		DrawUiPanelBackground(BOSS_BAR_X + INNER_MARGIN_X, BOSS_BAR_Y + INNER_MARGIN_Y, BOSS_BAR_WIDTH - (INNER_MARGIN_X * 2), BOSS_BAR_HEIGHT - (INNER_MARGIN_Y * 2), BAR_BG_ALPHA, COLOR_BG);

		// ゲージ中身（3スライス描画 + SetDrawAreaで割合クリッピング）
		if (gaugeHandles[0] != -1 && gaugeHandles[1] != -1)
		{
			int delayedWidth = static_cast<int>(BOSS_BAR_WIDTH * status.delayedHpRatio);
			if (delayedWidth > 0)
			{
				SetDrawArea(BOSS_BAR_X, BOSS_BAR_Y, BOSS_BAR_X + delayedWidth, BOSS_BAR_Y + BOSS_BAR_HEIGHT);
				DrawThreeSliceGraph(
					BOSS_BAR_X, BOSS_BAR_Y, BOSS_BAR_WIDTH, BOSS_BAR_HEIGHT,
					gaugeHandles[1], GAUGE_TEX_WIDTH, GAUGE_TEX_HEIGHT, INNER_MARGIN_X);
			}

			int currentWidth = static_cast<int>(BOSS_BAR_WIDTH * hpRatio);
			if (currentWidth > 0)
			{
				SetDrawArea(BOSS_BAR_X, BOSS_BAR_Y, BOSS_BAR_X + currentWidth, BOSS_BAR_Y + BOSS_BAR_HEIGHT);
				DrawThreeSliceGraph(
					BOSS_BAR_X, BOSS_BAR_Y, BOSS_BAR_WIDTH, BOSS_BAR_HEIGHT,
					gaugeHandles[0], GAUGE_TEX_WIDTH, GAUGE_TEX_HEIGHT, INNER_MARGIN_X);
			}

			SetDrawArea(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y);
		}
		else
		{
			const int innerBossMaxWidth = BOSS_BAR_WIDTH - (INNER_MARGIN_X * 2);
			int delayedWidth = static_cast<int>(innerBossMaxWidth * status.delayedHpRatio);
			if (delayedWidth > 0)
			{
				DrawBox(
					BOSS_BAR_X + INNER_MARGIN_X, BOSS_BAR_Y + INNER_MARGIN_Y,
					BOSS_BAR_X + INNER_MARGIN_X + delayedWidth, BOSS_BAR_Y + BOSS_BAR_HEIGHT - INNER_MARGIN_Y,
					COLOR_DELAYED_HP, TRUE);
			}

			int currentWidth = static_cast<int>(innerBossMaxWidth * hpRatio);
			if (currentWidth > 0)
			{
				DrawBox(
					BOSS_BAR_X + INNER_MARGIN_X, BOSS_BAR_Y + INNER_MARGIN_Y,
					BOSS_BAR_X + INNER_MARGIN_X + currentWidth, BOSS_BAR_Y + BOSS_BAR_HEIGHT - INNER_MARGIN_Y,
					COLOR_HP, TRUE);
			}
		}

		// 枠（3スライス描画）
		DrawThreeSliceGraph(
			BOSS_BAR_X, BOSS_BAR_Y, BOSS_BAR_WIDTH, BOSS_BAR_HEIGHT,
			frameHandle, GAUGE_TEX_WIDTH, GAUGE_TEX_HEIGHT, INNER_MARGIN_X);

		// 同時に複数の中ボスがいる場合でも1体分のみ表示
		break;
	}
}

void HudDrawSystem::DrawShadowText(int x, int y, const wchar_t* text, unsigned int color) const
{
	DrawSpriteText(x, y - 10, text, 0.78f, color);
}

void HudDrawSystem::DrawBlessingUi(EcsRegistry& registry) const
{
	std::vector<Entity> players =
		registry.GetEntitiesWith<PlayerInputComponent, StatusComponent, PlayerStateComponent>();
	if (players.empty())
	{
		return;
	}

	const Entity playerEntity = players[0];
	const StatusComponent& status = registry.GetComponent<StatusComponent>(playerEntity);
	const PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);
	const bool isUsingGamepad = KeyConfInputManager::GetInstance().IsUsingGamepad();

	if (state.levelUpNoticeTimer > 0.0f)
	{
		DrawShadowText(NOTICE_X, NOTICE_Y, L"LEVEL UP!", COLOR_GOLD);
	}

	// 祝福接触中のガイド表示（封印されていない時のみ表示）
	if (state.isTouchingBlessing && !state.isBlessingSealed && !state.isBlessingMenuOpen)
	{
		constexpr int PROMPT_TEXT_OFFSET_X = 52;
		constexpr int PROMPT_TEXT_OFFSET_Y = 12;

		const wchar_t* promptText = isUsingGamepad
			? L"[Y] 祝福に触れる（レベルアップ）"
			: L"[F] 祝福に触れる（レベルアップ）";
		DrawShadowText(PROMPT_X + PROMPT_TEXT_OFFSET_X, PROMPT_Y + PROMPT_TEXT_OFFSET_Y, promptText, COLOR_TEXT);
	}

	if (!state.isBlessingMenuOpen)
	{
		return;
	}

	// レベルアップメニューパネル
	DrawSideMenuPanel(L"祝福  -  LEVEL UP");

	const bool canLevelUp = (status.currentExperience >= status.nextLevelExperience);
	const int contentX = SIDE_MENU_X + SIDE_MENU_PADDING_X;
	constexpr int STAT_LINE_STEP = 34;

	DrawFormatString(contentX, SIDE_MENU_CONTENT_Y, COLOR_TEXT, L"レベル :  Lv.%d  ->  Lv.%d", status.level, status.level + 1);
	DrawFormatString(contentX, SIDE_MENU_CONTENT_Y + STAT_LINE_STEP, COLOR_TEXT, L"最大HP :  %d  ->  %d", status.maxHp, status.maxHp + status.growthHp);
	DrawFormatString(contentX, SIDE_MENU_CONTENT_Y + (STAT_LINE_STEP * 2), COLOR_TEXT, L"攻撃力 :  %d  ->  %d", status.attackPower, status.attackPower + status.growthAttack);
	DrawFormatString(contentX, SIDE_MENU_CONTENT_Y + (STAT_LINE_STEP * 3), COLOR_TEXT, L"防御力 :  %d  ->  %d", status.defensePower, status.defensePower + status.growthDefense);

	const unsigned int expColor = canLevelUp ? COLOR_GOLD : COLOR_DISABLED;
	constexpr int EXP_LINE_OFFSET_Y = 152;
	DrawFormatString(contentX, SIDE_MENU_CONTENT_Y + EXP_LINE_OFFSET_Y, expColor, L"所持EXP : %d  /  必要EXP : %d", status.currentExperience, status.nextLevelExperience);

	constexpr int BLESSING_DIVIDER_Y = SIDE_MENU_CONTENT_Y + 196;
	DrawLine(SIDE_MENU_X + SIDE_MENU_LINE_MARGIN_X, BLESSING_DIVIDER_Y, SIDE_MENU_X + SIDE_MENU_W - SIDE_MENU_LINE_MARGIN_X, BLESSING_DIVIDER_Y, PANEL_FRAME_COLOR);

	const int levelButtonY = BLESSING_DIVIDER_Y + 26;
	const int closeButtonY = levelButtonY + SIDE_MENU_BUTTON_H + 14;
	const bool isLevelSelected = (state.blessingMenuIndex == 0);
	const bool isCloseSelected = (state.blessingMenuIndex == 1);

	DrawUiPanelBackground(contentX, levelButtonY, SIDE_MENU_BUTTON_W, SIDE_MENU_BUTTON_H, isLevelSelected ? SIDE_MENU_SELECTED_ALPHA : SIDE_MENU_BUTTON_ALPHA, isLevelSelected ? SIDE_MENU_SELECTED_BG : SIDE_MENU_BUTTON_BG);
	DrawBox(contentX, levelButtonY, contentX + SIDE_MENU_BUTTON_W, levelButtonY + SIDE_MENU_BUTTON_H, isLevelSelected ? COLOR_GOLD : PANEL_FRAME_COLOR, FALSE);
	DrawShadowText(contentX + 16, levelButtonY + 11, canLevelUp ? L"レベルアップする" : L"レベルアップする（EXP不足）", canLevelUp ? (isLevelSelected ? COLOR_GOLD : COLOR_TEXT) : COLOR_DISABLED);

	DrawUiPanelBackground(contentX, closeButtonY, SIDE_MENU_BUTTON_W, SIDE_MENU_BUTTON_H, isCloseSelected ? SIDE_MENU_SELECTED_ALPHA : SIDE_MENU_BUTTON_ALPHA, isCloseSelected ? SIDE_MENU_SELECTED_BG : SIDE_MENU_BUTTON_BG);
	DrawBox(contentX, closeButtonY, contentX + SIDE_MENU_BUTTON_W, closeButtonY + SIDE_MENU_BUTTON_H, isCloseSelected ? COLOR_GOLD : PANEL_FRAME_COLOR, FALSE);
	DrawShadowText(contentX + 16, closeButtonY + 11, L"閉じる", isCloseSelected ? COLOR_GOLD : COLOR_TEXT);

	const wchar_t* guideText = isUsingGamepad
		? L"[十字キー] 選択   [A] 決定   [B] 閉じる"
		: L"[W/S] 選択   [F/Enter] 決定   [Esc] 閉じる";
	DrawShadowText(contentX, SIDE_MENU_GUIDE_Y2, guideText, COLOR_TEXT);
}

void HudDrawSystem::WorldToMapPos(
	const VECTOR& worldPos,
	int mapCenterX, int mapCenterY, int mapHalfSize, float worldHalfExtent,
	int& outX, int& outY) const
{
	const float normX = (std::max)(-1.0f, (std::min)(1.0f, worldPos.x / worldHalfExtent));
	const float normZ = (std::max)(-1.0f, (std::min)(1.0f, worldPos.z / worldHalfExtent));
	outX = mapCenterX + static_cast<int>(normX * static_cast<float>(mapHalfSize));
	outY = mapCenterY - static_cast<int>(normZ * static_cast<float>(mapHalfSize));
}

void HudDrawSystem::DrawFullMap(EcsRegistry& registry) const
{
	auto players = registry.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent, TransformComponent>();
	if (players.empty())
	{
		return;
	}

	const Entity playerEntity = players.front();
	const PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);
	if (!state.isFullMapOpen)
	{
		return;
	}

	const int minScreenDim = (std::min)(Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y);
	const int mapSize = minScreenDim - 110;
	const int mapHalfSize = mapSize / 2;
	const int mapCenterX = Application::SCREEN_SIZE_X / 2;
	const int mapCenterY = Application::SCREEN_SIZE_Y / 2;
	const int mapLeft = mapCenterX - mapHalfSize;
	const int mapTop = mapCenterY - mapHalfSize;
	const int mapRight = mapCenterX + mapHalfSize;
	const int mapBottom = mapCenterY + mapHalfSize;
	constexpr float WORLD_HALF_EXTENT = 3200.0f;

	ResourceManager& resourceManager = ResourceManager::GetInstance();
	const int fieldBgHandle = resourceManager.GetHandleId(L"IMAGE_MAP_FIELD");
	const int castleHandle = resourceManager.GetHandleId(L"IMAGE_MAP_CASTLE");
	const int villageHandle = resourceManager.GetHandleId(L"IMAGE_MAP_VILLAGE");
	const int playerHandle = resourceManager.GetHandleId(L"IMAGE_MAP_PLAYER");
	const int blessingHandle = resourceManager.GetHandleId(L"IMAGE_MAP_BLESSING");
	const int springHandle = resourceManager.GetHandleId(L"IMAGE_MAP_SPIRIT_SPRING");

	// 背景暗幕とマップ本体背景（画像があれば画像、なければ単色背景＋グリッド）
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 165);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, COLOR_TEXT_SHADOW, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	if (fieldBgHandle != -1)
	{
		DrawExtendGraph(mapLeft, mapTop, mapRight, mapBottom, fieldBgHandle, FALSE);
	}
	else
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 225);
		DrawBox(mapLeft, mapTop, mapRight, mapBottom, 0x10151e, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

		constexpr int GRID_DIVISIONS = 4;
		for (int i = 1; i < GRID_DIVISIONS; ++i)
		{
			const int gx = mapLeft + (mapSize * i) / GRID_DIVISIONS;
			const int gy = mapTop + (mapSize * i) / GRID_DIVISIONS;
			DrawLine(gx, mapTop, gx, mapBottom, 0x222c3a);
			DrawLine(mapLeft, gy, mapRight, gy, 0x222c3a);
		}
	}

	// 中央の城・各地の村アイコンの描画
	constexpr VECTOR CASTLE_POS = { 0.0f, 0.0f, 0.0f };
	constexpr VECTOR VILLAGE_POSITIONS[] = {
		{  1000.0f, 0.0f, -1000.0f },
		{ -1000.0f, 0.0f,  1000.0f },
		{ -1200.0f, 0.0f, -1000.0f },
	};
	constexpr double CASTLE_ICON_SCALE = 0.50;
	constexpr double VILLAGE_ICON_SCALE = 0.50;
	constexpr double MARKER_ICON_SCALE = 0.24;
	constexpr double PLAYER_ICON_SCALE = 0.36;
	constexpr double LEGEND_ICON_SCALE = 0.16;

	if (castleHandle != -1)
	{
		int cx = 0;
		int cy = 0;
		WorldToMapPos(CASTLE_POS, mapCenterX, mapCenterY, mapHalfSize, WORLD_HALF_EXTENT, cx, cy);
		DrawRotaGraph(cx, cy, CASTLE_ICON_SCALE, 0.0, castleHandle, TRUE);
	}

	if (villageHandle != -1)
	{
		for (const VECTOR& villagePos : VILLAGE_POSITIONS)
		{
			int vx = 0;
			int vy = 0;
			WorldToMapPos(villagePos, mapCenterX, mapCenterY, mapHalfSize, WORLD_HALF_EXTENT, vx, vy);
			DrawRotaGraph(vx, vy, VILLAGE_ICON_SCALE, 0.0, villageHandle, TRUE);
		}
	}

	// 祝福・霊脈のアイコン描画（未ロード時は図形でフォールバック）
	auto colEntities = registry.GetEntitiesWith<TransformComponent, CollisionComponent>();
	for (Entity colEntity : colEntities)
	{
		const CollisionComponent& colComp = registry.GetComponent<CollisionComponent>(colEntity);
		for (const auto& collider : colComp.colliders)
		{
			if (collider == nullptr)
			{
				continue;
			}
			if (fieldBgHandle == -1 &&
				collider->GetShapeType() == ColliderBase::SHAPE::BOX &&
				(collider->GetCollisionTag() == ColliderBase::TAG::STAGE ||
					collider->GetCollisionTag() == ColliderBase::TAG::BUILDING ||
					collider->GetCollisionTag() == ColliderBase::TAG::WALL))
			{
				const auto* boxCol = static_cast<const ColliderBox*>(collider.get());
				const VECTOR center = boxCol->GetWorldCenter();
				const VECTOR half = VScale(boxCol->GetSize(), 0.5f);
				int bx = 0;
				int by = 0;
				WorldToMapPos(center, mapCenterX, mapCenterY, mapHalfSize, WORLD_HALF_EXTENT, bx, by);
				const int halfW = (std::max)(2, static_cast<int>((half.x / WORLD_HALF_EXTENT) * mapHalfSize));
				const int halfH = (std::max)(2, static_cast<int>((half.z / WORLD_HALF_EXTENT) * mapHalfSize));
				DrawBox(bx - halfW, by - halfH, bx + halfW, by + halfH, 0x3b4656, TRUE);
			}
			else if (collider->GetCollisionTag() == ColliderBase::TAG::BLESSING)
			{
				const VECTOR pos = registry.GetComponent<TransformComponent>(colEntity).position;
				int cx = 0;
				int cy = 0;
				WorldToMapPos(pos, mapCenterX, mapCenterY, mapHalfSize, WORLD_HALF_EXTENT, cx, cy);
				if (blessingHandle != -1)
				{
					DrawRotaGraph(cx, cy, MARKER_ICON_SCALE, 0.0, blessingHandle, TRUE);
				}
				else
				{
					DrawTriangle(cx, cy - 8, cx + 8, cy, cx, cy + 8, COLOR_GOLD, TRUE);
					DrawTriangle(cx, cy - 8, cx - 8, cy, cx, cy + 8, COLOR_GOLD, TRUE);
				}
			}
			else if (collider->GetCollisionTag() == ColliderBase::TAG::SPIRIT_SPRING)
			{
				const VECTOR pos = registry.GetComponent<TransformComponent>(colEntity).position;
				int sx = 0;
				int sy = 0;
				WorldToMapPos(pos, mapCenterX, mapCenterY, mapHalfSize, WORLD_HALF_EXTENT, sx, sy);
				if (springHandle != -1)
				{
					DrawRotaGraph(sx, sy, MARKER_ICON_SCALE, 0.0, springHandle, TRUE);
				}
				else
				{
					DrawCircle(sx, sy, 6, COLOR_SKILL, FALSE, 2);
					DrawCircle(sx, sy, 2, COLOR_TEXT, TRUE);
				}
			}
		}
	}

	// 収縮安全地帯（DamageAreaComponent::DAMAGE_OUTSIDE）の円描画
	auto areas = registry.GetEntitiesWith<TransformComponent, DamageAreaComponent>();
	for (Entity areaEntity : areas)
	{
		const auto& area = registry.GetComponent<DamageAreaComponent>(areaEntity);
		if (area.areaMode != DamageAreaComponent::AREA_MODE::DAMAGE_OUTSIDE)
		{
			continue;
		}
		const VECTOR areaPos = registry.GetComponent<TransformComponent>(areaEntity).position;
		int zx = 0;
		int zy = 0;
		WorldToMapPos(areaPos, mapCenterX, mapCenterY, mapHalfSize, WORLD_HALF_EXTENT, zx, zy);
		const int zonePixelRadius = static_cast<int>((area.radius / WORLD_HALF_EXTENT) * mapHalfSize);
		DrawCircle(zx, zy, zonePixelRadius, COLOR_SKILL, FALSE, 2);
	}

	// プレイヤー現在位置＆向きアイコン
	const TransformComponent& playerTransform =
		registry.GetComponent<TransformComponent>(playerEntity);
	int px = 0;
	int py = 0;
	WorldToMapPos(
		playerTransform.position, mapCenterX, mapCenterY, mapHalfSize, WORLD_HALF_EXTENT, px, py);
	const float forwardAngle = playerTransform.rotationEuler.y - DX_PI_F;

	if (playerHandle != -1)
	{
		DrawRotaGraph(px, py, PLAYER_ICON_SCALE, static_cast<double>(forwardAngle), playerHandle, TRUE);
	}
	else
	{
		const float dirX = std::sinf(forwardAngle);
		const float dirY = -std::cosf(forwardAngle);
		const float perpX = -dirY;
		const float perpY = dirX;
		const int tipX = px + static_cast<int>(dirX * 12.0f);
		const int tipY = py + static_cast<int>(dirY * 12.0f);
		const int leftX = px - static_cast<int>(dirX * 6.0f + perpX * 7.0f);
		const int leftY = py - static_cast<int>(dirY * 6.0f + perpY * 7.0f);
		const int rightX = px - static_cast<int>(dirX * 6.0f - perpX * 7.0f);
		const int rightY = py - static_cast<int>(dirY * 6.0f - perpY * 7.0f);
		DrawTriangle(tipX, tipY, leftX, leftY, rightX, rightY, COLOR_TEXT, TRUE);
	}
	DrawCircle(px, py, 16, COLOR_SKILL, FALSE, 1);

	// 外枠・方角・タイトル・凡例
	DrawBox(mapLeft, mapTop, mapRight, mapBottom, COLOR_MENU_FRAME, FALSE);
	DrawBox(mapLeft - 2, mapTop - 2, mapRight + 2, mapBottom + 2, 0x3b4656, FALSE);
	DrawShadowText(mapCenterX - 4, mapTop + 8, L"N", COLOR_GOLD);
	DrawShadowText(mapCenterX - 4, mapBottom - 24, L"S", COLOR_TEXT);
	DrawShadowText(mapLeft + 10, mapCenterY - 8, L"W", COLOR_TEXT);
	DrawShadowText(mapRight - 22, mapCenterY - 8, L"E", COLOR_TEXT);
	DrawShadowText(mapLeft, mapTop - 26, L"WORLD MAP  [M] 閉じる", COLOR_GOLD);

	// 凡例（アイコン付き）
	const int legX = mapRight + 20;
	const int legY = mapTop + 20;
	if (legX + 160 < Application::SCREEN_SIZE_X)
	{
		constexpr int LEGEND_STEP_Y = 30;
		constexpr int LEGEND_TEXT_OFFSET_X = 18;
		constexpr int LEGEND_TEXT_OFFSET_Y = -8;
		const int iconX = legX + 10;

		if (playerHandle != -1)
		{
			DrawRotaGraph(iconX, legY, LEGEND_ICON_SCALE, 0.0, playerHandle, TRUE);
		}
		DrawShadowText(iconX + LEGEND_TEXT_OFFSET_X, legY + LEGEND_TEXT_OFFSET_Y, L"プレイヤー", COLOR_TEXT);

		if (castleHandle != -1)
		{
			DrawRotaGraph(iconX, legY + LEGEND_STEP_Y, LEGEND_ICON_SCALE, 0.0, castleHandle, TRUE);
		}
		DrawShadowText(iconX + LEGEND_TEXT_OFFSET_X, legY + LEGEND_STEP_Y + LEGEND_TEXT_OFFSET_Y, L"中央の城", COLOR_TEXT);

		if (villageHandle != -1)
		{
			DrawRotaGraph(iconX, legY + LEGEND_STEP_Y * 2, LEGEND_ICON_SCALE, 0.0, villageHandle, TRUE);
		}
		DrawShadowText(iconX + LEGEND_TEXT_OFFSET_X, legY + LEGEND_STEP_Y * 2 + LEGEND_TEXT_OFFSET_Y, L"村", COLOR_TEXT);

		if (blessingHandle != -1)
		{
			DrawRotaGraph(iconX, legY + LEGEND_STEP_Y * 3, LEGEND_ICON_SCALE, 0.0, blessingHandle, TRUE);
		}
		DrawShadowText(iconX + LEGEND_TEXT_OFFSET_X, legY + LEGEND_STEP_Y * 3 + LEGEND_TEXT_OFFSET_Y, L"祝福", COLOR_GOLD);

		if (springHandle != -1)
		{
			DrawRotaGraph(iconX, legY + LEGEND_STEP_Y * 4, LEGEND_ICON_SCALE, 0.0, springHandle, TRUE);
		}
		DrawShadowText(iconX + LEGEND_TEXT_OFFSET_X, legY + LEGEND_STEP_Y * 4 + LEGEND_TEXT_OFFSET_Y, L"霊脈", COLOR_SKILL);

		DrawCircle(iconX, legY + LEGEND_STEP_Y * 5, 7, COLOR_SKILL, FALSE, 2);
		DrawShadowText(iconX + LEGEND_TEXT_OFFSET_X, legY + LEGEND_STEP_Y * 5 + LEGEND_TEXT_OFFSET_Y, L"安全地帯", COLOR_SKILL);
	}
}

void HudDrawSystem::DrawRewardUi(EcsRegistry& registry) const
{
	auto players = registry.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent>();
	if (players.empty())
	{
		return;
	}
	const PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(players.front());
	const bool isUsingGamepad = KeyConfInputManager::GetInstance().IsUsingGamepad();

	if (state.touchingRewardEntity != NULL_ENTITY &&
		!state.isRewardMenuOpen &&
		!state.isBlessingMenuOpen &&
		!state.isInventoryOpen)
	{
		constexpr int REWARD_PROMPT_OFFSET_X = 36;
		constexpr int REWARD_PROMPT_OFFSET_Y = 12;

		const wchar_t* promptText = isUsingGamepad
			? L"[Y] 潜在する力を調べる（武器入手）"
			: L"[F] 潜在する力を調べる（武器入手）";
		DrawShadowText(PROMPT_X + REWARD_PROMPT_OFFSET_X, PROMPT_Y + REWARD_PROMPT_OFFSET_Y, promptText, COLOR_GOLD);
		return;
	}

	if (!state.isRewardMenuOpen ||
		state.touchingRewardEntity == NULL_ENTITY ||
		!registry.HasComponent<RewardDropComponent>(state.touchingRewardEntity))
	{
		return;
	}

	const auto& reward = registry.GetComponent<RewardDropComponent>(state.touchingRewardEntity);

	DrawSideMenuPanel(L"潜在する力  -  REWARD");

	constexpr int REWARD_CARD_H = 82;
	constexpr int REWARD_CARD_GAP = 14;
	constexpr int REWARD_ICON_SIZE = 66;
	const int contentX = SIDE_MENU_X + SIDE_MENU_PADDING_X;

	for (int i = 0; i < RewardDropComponent::CHOICE_COUNT; ++i)
	{
		const int iy = SIDE_MENU_CONTENT_Y + i * (REWARD_CARD_H + REWARD_CARD_GAP);
		const bool isSelected = (i == state.rewardMenuIndex);
		const int weaponId = reward.candidateWeaponIds[i];

		DrawUiPanelBackground(contentX, iy, SIDE_MENU_BUTTON_W, REWARD_CARD_H, isSelected ? SIDE_MENU_SELECTED_ALPHA : SIDE_MENU_BUTTON_ALPHA, isSelected ? SIDE_MENU_SELECTED_BG : SIDE_MENU_BUTTON_BG);
		DrawBox(contentX, iy, contentX + SIDE_MENU_BUTTON_W, iy + REWARD_CARD_H, isSelected ? COLOR_GOLD : PANEL_FRAME_COLOR, FALSE);

		const int iconHandle = GetWeaponIconHandle(weaponId);

		if (iconHandle != -1)
		{
			DrawExtendGraph(contentX + 10, iy + 8, contentX + 10 + REWARD_ICON_SIZE, iy + 8 + REWARD_ICON_SIZE, iconHandle, TRUE);
		}

		DrawShadowText(contentX + 94, iy + 30, GetWeaponDisplayName(weaponId), isSelected ? COLOR_GOLD : COLOR_TEXT);
	}

	const int selectedWeaponId = reward.candidateWeaponIds[state.rewardMenuIndex];
	const auto* weaponData = FindWeaponMasterById(registry, selectedWeaponId);
	constexpr int DETAIL_Y = SIDE_MENU_CONTENT_Y + (RewardDropComponent::CHOICE_COUNT * (REWARD_CARD_H + REWARD_CARD_GAP)) + 20;

	DrawLine(SIDE_MENU_X + SIDE_MENU_LINE_MARGIN_X, DETAIL_Y - 16, SIDE_MENU_X + SIDE_MENU_W - SIDE_MENU_LINE_MARGIN_X, DETAIL_Y - 16, PANEL_FRAME_COLOR);

	const int detailIcon = GetWeaponIconHandle(selectedWeaponId);

	if (detailIcon != -1)
	{
		constexpr int DETAIL_ICON_BOX = 84;
		DrawUiPanelBackground(contentX, DETAIL_Y + 4, DETAIL_ICON_BOX, DETAIL_ICON_BOX, SIDE_MENU_BUTTON_ALPHA, SIDE_MENU_BUTTON_BG);
		DrawBox(contentX, DETAIL_Y + 4, contentX + DETAIL_ICON_BOX, DETAIL_Y + 4 + DETAIL_ICON_BOX, PANEL_FRAME_COLOR, FALSE);
		DrawExtendGraph(contentX + 6, DETAIL_Y + 10, contentX + 78, DETAIL_Y + 82, detailIcon, TRUE);
	}

	const int detailTextX = (detailIcon != -1) ? (contentX + 102) : contentX;
	DrawShadowText(detailTextX, DETAIL_Y + 10, GetWeaponDisplayName(selectedWeaponId), COLOR_GOLD);

	if (weaponData != nullptr)
	{
		DrawShadowText(detailTextX, DETAIL_Y + 40, GetWeaponTypeDisplayName(weaponData->weaponType), COLOR_TEXT);

		wchar_t statBuf[64]{};
		swprintf_s(statBuf, L"攻撃倍率     : x%.2f", weaponData->attackMultiplier);
		DrawShadowText(contentX, DETAIL_Y + 112, statBuf, COLOR_TEXT);
		swprintf_s(statBuf, L"消費スタミナ : %.0f", weaponData->staminaCost);
		DrawShadowText(contentX, DETAIL_Y + 144, statBuf, COLOR_TEXT);
	}

	const wchar_t* guide = isUsingGamepad
		? L"[十字上下] 選択  [A] 入手  [B] 閉じる"
		: L"[W/S] 選択  [F/Enter] 入手  [Esc] 閉じる";
	DrawShadowText(contentX, SIDE_MENU_GUIDE_Y2, guide, COLOR_TEXT);
}

void HudDrawSystem::DrawSortieUi(EcsRegistry& registry) const
{
	auto players = registry.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent>();
	if (players.empty())
	{
		return;
	}

	const PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(players.front());
	if (!state.isLobbyMode || state.isSortieRequested || state.isTutorialRequested ||
		state.isTitleConfirmOpen || state.isInventoryOpen)
	{
		return;
	}

	const bool isUsingGamepad = KeyConfInputManager::GetInstance().IsUsingGamepad();
	const wchar_t* promptText = nullptr;
	if (state.isTouchingRoundtable)
	{
		promptText = isUsingGamepad ? L"[Y] 出撃" : L"[F] 出撃";
	}
	else if (state.isTouchingTutorialDoor)
	{
		promptText = isUsingGamepad ? L"[Y] チュートリアル" : L"[F] チュートリアル";
	}
	else
	{
		return;
	}

	constexpr float SORTIE_TEXT_SCALE = 1.0f;
	const int textW = GetSpriteTextWidth(promptText, SORTIE_TEXT_SCALE);
	DrawSpriteText(Application::SCREEN_HALF_X - (textW / 2), PROMPT_Y + 8, promptText, SORTIE_TEXT_SCALE, COLOR_GOLD);
}

void HudDrawSystem::DrawTutorialUi(EcsRegistry& registry) const
{
	auto players = registry.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent>();
	if (players.empty())
	{
		return;
	}

	const PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(players.front());
	if (!state.isTutorialMode || state.isTitleConfirmOpen || state.isReturnToLobbyRequested)
	{
		return;
	}

	const bool isUsingGamepad = KeyConfInputManager::GetInstance().IsUsingGamepad();
	const wchar_t* resourceKey = nullptr;
	using STEP = PlayerStateComponent::TUTORIAL_STEP;

	switch (state.tutorialStep)
	{
	case STEP::MOVE:
		resourceKey = isUsingGamepad ? L"IMAGE_TUTORIAL_STEP_0_PAD" : L"IMAGE_TUTORIAL_STEP_0_KB";
		break;
	case STEP::EVADE:
		resourceKey = isUsingGamepad ? L"IMAGE_TUTORIAL_STEP_1_PAD" : L"IMAGE_TUTORIAL_STEP_1_KB";
		break;
	case STEP::ATTACK:
		resourceKey = isUsingGamepad ? L"IMAGE_TUTORIAL_STEP_2_PAD" : L"IMAGE_TUTORIAL_STEP_2_KB";
		break;
	case STEP::SKILL:
		resourceKey = isUsingGamepad ? L"IMAGE_TUTORIAL_STEP_3_PAD" : L"IMAGE_TUTORIAL_STEP_3_KB";
		break;
	case STEP::ARTS:
		resourceKey = isUsingGamepad ? L"IMAGE_TUTORIAL_STEP_4_PAD" : L"IMAGE_TUTORIAL_STEP_4_KB";
		break;
	case STEP::DEFEAT_ENEMY:
		resourceKey = isUsingGamepad ? L"IMAGE_TUTORIAL_STEP_5_PAD" : L"IMAGE_TUTORIAL_STEP_5_KB";
		break;
	case STEP::DAMAGE_AREA_DEATH:
		resourceKey = isUsingGamepad ? L"IMAGE_TUTORIAL_STEP_6_PAD" : L"IMAGE_TUTORIAL_STEP_6_KB";
		break;
	default:
		return;
	}

	const int handle = ResourceManager::GetInstance().GetHandleId(resourceKey);
	if (handle == -1)
	{
		return;
	}

	constexpr int PANEL_W = 640;
	constexpr int PANEL_H = 120;
	const int panelX = Application::SCREEN_HALF_X - (PANEL_W / 2);
	constexpr int panelY = 24;

	DrawExtendGraph(panelX, panelY, panelX + PANEL_W, panelY + PANEL_H, handle, TRUE);
}

void HudDrawSystem::DrawInventoryUi(EcsRegistry& registry) const
{
	auto players = registry.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent, WeaponInventoryComponent>();
	if (players.empty())
	{
		return;
	}
	const Entity playerEntity = players.front();
	const PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(playerEntity);
	if (!state.isInventoryOpen)
	{
		return;
	}

	const WeaponInventoryComponent& inventory =
		registry.GetComponent<WeaponInventoryComponent>(playerEntity);
	const bool isUsingGamepad = KeyConfInputManager::GetInstance().IsUsingGamepad();
	const bool isSystemTab =
		(state.currentMenuTab == PlayerStateComponent::MENU_TAB::SYSTEM);

	// 横ラインはタブアイコンと被るため統合メニューでは描画しない
	DrawSideMenuPanel(isSystemTab ? L"システム  -  SYSTEM" : L"装備  -  EQUIPMENT", false);

	// 上部アイコンタブバー（剣と盾＝装備、歯車＝システム）
	constexpr int TAB_ICON_SIZE = 34;
	constexpr int TAB_ICON_Y = SIDE_MENU_Y + 52;
	constexpr int TAB_KEY_Y = SIDE_MENU_Y + 58;
	const int tabStartX = SIDE_MENU_X + SIDE_MENU_PADDING_X;
	const int equipIconX = tabStartX + 62;
	const int systemIconX = equipIconX + TAB_ICON_SIZE + 18;
	const int rightKeyX = systemIconX + TAB_ICON_SIZE + 14;

	DrawShadowText(tabStartX, TAB_KEY_Y, isUsingGamepad ? L"[LB]" : L"[F1]", COLOR_TEXT);

	auto drawTabIcon = [&](int x, int y, const wchar_t* key, bool isSelected)
	{
		DrawUiPanelBackground(x, y, TAB_ICON_SIZE, TAB_ICON_SIZE, isSelected ? 220 : 120, SIDE_MENU_BUTTON_BG);
		const int handle = ResourceManager::GetInstance().GetHandleId(key);
		if (handle != -1)
		{
			if (isSelected)
			{
				SetDrawBright(242, 214, 138); // 選択中：金色
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
			}
			else
			{
				SetDrawBright(150, 155, 170); // 非選択：暗め
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, 165);
			}
			DrawExtendGraph(x + 3, y + 3, x + TAB_ICON_SIZE - 3, y + TAB_ICON_SIZE - 3, handle, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			SetDrawBright(255, 255, 255);
		}
		DrawBox(x, y, x + TAB_ICON_SIZE, y + TAB_ICON_SIZE, isSelected ? COLOR_GOLD : PANEL_FRAME_COLOR, FALSE);
	};

	drawTabIcon(equipIconX, TAB_ICON_Y, L"IMAGE_MENU_TAB_EQUIP", !isSystemTab);
	drawTabIcon(systemIconX, TAB_ICON_Y, L"IMAGE_MENU_TAB_SYSTEM", isSystemTab);
	DrawShadowText(rightKeyX, TAB_KEY_Y, isUsingGamepad ? L"[RB]" : L"[F2]", COLOR_TEXT);

	if (isSystemTab)
	{
		constexpr int ITEM_X = SIDE_MENU_X + SIDE_MENU_PADDING_X;
		constexpr int ITEM_W = SIDE_MENU_W - (SIDE_MENU_PADDING_X * 2);
		constexpr int ITEM_H = 54;
		constexpr int ITEM_GAP = 16;
		constexpr int ITEM_START_Y = SIDE_MENU_Y + 116;

		static constexpr const wchar_t* SYSTEM_ITEMS[] = {
			L"音量設定",
			L"画面設定",
			L"キー設定",
			L"タイトルへ戻る"
		};

		for (int i = 0; i < 4; ++i)
		{
			const int iy = ITEM_START_Y + i * (ITEM_H + ITEM_GAP);
			const bool isSelected = (state.systemMenuIndex == i);

			DrawUiPanelBackground(ITEM_X, iy, ITEM_W, ITEM_H, SIDE_MENU_BUTTON_ALPHA, SIDE_MENU_BUTTON_BG);
			const unsigned int borderColor = isSelected ? COLOR_GOLD : PANEL_FRAME_COLOR;
			DrawBox(ITEM_X, iy, ITEM_X + ITEM_W, iy + ITEM_H, borderColor, FALSE);
			if (isSelected)
			{
				DrawBox(ITEM_X - 1, iy - 1, ITEM_X + ITEM_W + 1, iy + ITEM_H + 1, borderColor, FALSE);
			}

			const unsigned int textColor = isSelected ? COLOR_GOLD : COLOR_TEXT;
			DrawShadowText(ITEM_X + 24, iy + 16, SYSTEM_ITEMS[i], textColor);
		}

		const wchar_t* sysGuide1 = isUsingGamepad
			? L"[十字] 選択  [A] 決定"
			: L"[WASD] 選択  [F/Enter] 決定";
		const wchar_t* sysGuide2 = isUsingGamepad
			? L"[B/START] 閉じる"
			: L"[Q/Esc] 閉じる";
		DrawShadowText(ITEM_X, SIDE_MENU_GUIDE_Y1, sysGuide1, COLOR_TEXT);
		DrawShadowText(ITEM_X, SIDE_MENU_GUIDE_Y2, sysGuide2, COLOR_TEXT);
		return;
	}

	constexpr int SLOT_SIZE = 104;
	constexpr int SLOT_GAP = 18;
	constexpr int ROW_GAP = 34;
	constexpr int GRID_X = SIDE_MENU_X + 94;
	constexpr int GRID_Y = SIDE_MENU_Y + 96;

	for (int row = 0; row < 2; ++row)
	{
		const int sy = GRID_Y + row * (SLOT_SIZE + ROW_GAP);
		DrawShadowText(SIDE_MENU_X + SIDE_MENU_PADDING_X, sy + 42, (row == 0) ? L"右手" : L"左手", COLOR_TEXT);

		for (int col = 0; col < WeaponInventoryComponent::SLOT_COUNT_PER_HAND; ++col)
		{
			const int sx = GRID_X + col * (SLOT_SIZE + SLOT_GAP);
			const int weaponId = (row == 0)
				? inventory.rightSlots[col].weaponId
				: inventory.leftSlots[col].weaponId;
			const bool isActiveSlot = (row == 0)
				? (col == inventory.activeRightIndex)
				: (col == inventory.activeLeftIndex);
			const bool isCursor = (row == state.inventoryCursorRow && col == state.inventoryCursorCol);
			const bool isSwapSource = (row == state.inventorySelectedRow && col == state.inventorySelectedCol);

			DrawUiPanelBackground(sx, sy, SLOT_SIZE, SLOT_SIZE, SIDE_MENU_BUTTON_ALPHA, SIDE_MENU_BUTTON_BG);
			const int iconHandle = GetWeaponIconHandle(weaponId);

			if (iconHandle != -1)
			{
				DrawExtendGraph(sx + 6, sy + 6, sx + SLOT_SIZE - 6, sy + SLOT_SIZE - 6, iconHandle, TRUE);
			}

			unsigned int borderColor = PANEL_FRAME_COLOR;
			if (isSwapSource)
			{
				borderColor = COLOR_SKILL;
			}
			else if (isCursor)
			{
				borderColor = COLOR_GOLD;
			}

			DrawBox(sx, sy, sx + SLOT_SIZE, sy + SLOT_SIZE, borderColor, FALSE);

			if (isCursor || isSwapSource)
			{
				DrawBox(sx - 1, sy - 1, sx + SLOT_SIZE + 1, sy + SLOT_SIZE + 1, borderColor, FALSE);
			}

			if (isActiveSlot)
			{
				DrawShadowText(sx + 6, sy + 4, L"E", COLOR_GOLD);
			}
		}
	}

	// グリッド下部の詳細表示
	const int cursorWeaponId = (state.inventoryCursorRow == 0)
		? inventory.rightSlots[state.inventoryCursorCol].weaponId
		: inventory.leftSlots[state.inventoryCursorCol].weaponId;
	const auto* cursorWeapon = FindWeaponMasterById(registry, cursorWeaponId);

	constexpr int INFO_X = SIDE_MENU_X + SIDE_MENU_PADDING_X;
	constexpr int INFO_Y = GRID_Y + 2 * (SLOT_SIZE + ROW_GAP) + 28;
	DrawLine(SIDE_MENU_X + SIDE_MENU_LINE_MARGIN_X, INFO_Y - 16, SIDE_MENU_X + SIDE_MENU_W - SIDE_MENU_LINE_MARGIN_X, INFO_Y - 16, PANEL_FRAME_COLOR);

	const int detailIcon = GetWeaponIconHandle(cursorWeaponId);

	if (detailIcon != -1)
	{
		DrawUiPanelBackground(INFO_X, INFO_Y + 4, 84, 84, SIDE_MENU_BUTTON_ALPHA, SIDE_MENU_BUTTON_BG);
		DrawBox(INFO_X, INFO_Y + 4, INFO_X + 84, INFO_Y + 88, PANEL_FRAME_COLOR, FALSE);
		DrawExtendGraph(INFO_X + 6, INFO_Y + 10, INFO_X + 78, INFO_Y + 82, detailIcon, TRUE);
	}

	const int textOffsetX = (detailIcon != -1) ? (INFO_X + 102) : INFO_X;
	DrawShadowText(textOffsetX, INFO_Y + 10, GetWeaponDisplayName(cursorWeaponId), COLOR_GOLD);

	if (cursorWeapon != nullptr)
	{
		DrawShadowText(textOffsetX, INFO_Y + 40, GetWeaponTypeDisplayName(cursorWeapon->weaponType), COLOR_TEXT);
		wchar_t buf[64]{};
		swprintf_s(buf, L"攻撃倍率     : x%.2f", cursorWeapon->attackMultiplier);
		DrawShadowText(INFO_X, INFO_Y + 112, buf, COLOR_TEXT);
		swprintf_s(buf, L"消費スタミナ : %.0f", cursorWeapon->staminaCost);
		DrawShadowText(INFO_X, INFO_Y + 144, buf, COLOR_TEXT);
	}
	else
	{
		DrawShadowText(textOffsetX, INFO_Y + 40, L"空きスロット", COLOR_DISABLED);
	}

	const wchar_t* invGuide1 = isUsingGamepad
		? L"[十字] 移動  [A] 選択 / 入替"
		: L"[WASD] 移動  [F/Enter] 選択 / 入替";
	const wchar_t* invGuide2 = isUsingGamepad
		? L"[A] 同枠2回で装備  [B/START] 閉じる"
		: L"[F] 同枠2回で装備  [Q/Esc] 閉じる";
	DrawShadowText(INFO_X, SIDE_MENU_GUIDE_Y1, invGuide1, COLOR_TEXT);
	DrawShadowText(INFO_X, SIDE_MENU_GUIDE_Y2, invGuide2, COLOR_TEXT);
}

void HudDrawSystem::DrawTitleConfirmUi(EcsRegistry& registry) const
{
	auto players = registry.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent>();
	if (players.empty())
	{
		return;
	}
	const PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(players.front());
	if (!state.isTitleConfirmOpen)
	{
		return;
	}

	const bool isUsingGamepad = KeyConfInputManager::GetInstance().IsUsingGamepad();

	// 画面全体を軽く暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, SIDE_MENU_DIM_ALPHA);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, COLOR_TEXT_SHADOW, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 画面中央の確認モーダルウィンドウ
	constexpr int DIALOG_W = 540;
	constexpr int DIALOG_H = 240;
	constexpr float TEXT_SCALE = 0.78f;
	const int dialogX = Application::SCREEN_HALF_X - (DIALOG_W / 2);
	const int dialogY = Application::SCREEN_HALF_Y - (DIALOG_H / 2);

	DrawUiPanelBackground(dialogX, dialogY, DIALOG_W, DIALOG_H, SIDE_MENU_BG_ALPHA, SIDE_MENU_BG_FALLBACK);
	DrawBox(dialogX, dialogY, dialogX + DIALOG_W, dialogY + DIALOG_H, PANEL_FRAME_COLOR, FALSE);

	const wchar_t* msg = L"タイトル画面に戻りますか？";
	const int msgW = GetSpriteTextWidth(msg, TEXT_SCALE);
	DrawShadowText(Application::SCREEN_HALF_X - (msgW / 2), dialogY + 46, msg, COLOR_GOLD);

	// 「はい」「いいえ」の横並びボタン
	const wchar_t* labels[2] = { L"はい", L"いいえ" };
	constexpr int BTN_W = 160;
	constexpr int BTN_H = 48;
	constexpr int BTN_GAP = 36;
	const int totalBtnW = (BTN_W * 2) + BTN_GAP;
	const int btnStartX = Application::SCREEN_HALF_X - (totalBtnW / 2);
	const int btnY = dialogY + 114;

	for (int i = 0; i < 2; ++i)
	{
		const int bx = btnStartX + i * (BTN_W + BTN_GAP);
		const bool isSelected = (state.titleConfirmIndex == i);

		DrawUiPanelBackground(
			bx, btnY, BTN_W, BTN_H,
			isSelected ? SIDE_MENU_SELECTED_ALPHA : SIDE_MENU_BUTTON_ALPHA,
			isSelected ? SIDE_MENU_SELECTED_BG : SIDE_MENU_BUTTON_BG);
		DrawBox(bx, btnY, bx + BTN_W, btnY + BTN_H, isSelected ? COLOR_GOLD : PANEL_FRAME_COLOR, FALSE);

		const int labelW = GetSpriteTextWidth(labels[i], TEXT_SCALE);
		DrawShadowText(bx + (BTN_W - labelW) / 2, btnY + 12, labels[i], isSelected ? COLOR_GOLD : COLOR_TEXT);
	}

	const wchar_t* guide = isUsingGamepad
		? L"[十字] 選択  [A] 決定  [B] 戻る"
		: L"[A/D] 選択  [F/Enter] 決定  [Q/Esc] 戻る";
	const int guideW = GetSpriteTextWidth(guide, TEXT_SCALE);
	DrawShadowText(Application::SCREEN_HALF_X - (guideW / 2), dialogY + 188, guide, COLOR_TEXT);
}

void HudDrawSystem::DrawSideMenuPanel(const wchar_t* title, bool drawDivider) const
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, SIDE_MENU_DIM_ALPHA);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, COLOR_TEXT_SHADOW, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	DrawUiPanelBackground(SIDE_MENU_X, SIDE_MENU_Y, SIDE_MENU_W, SIDE_MENU_H, SIDE_MENU_BG_ALPHA, SIDE_MENU_BG_FALLBACK);
	DrawBox(SIDE_MENU_X, SIDE_MENU_Y, SIDE_MENU_X + SIDE_MENU_W, SIDE_MENU_Y + SIDE_MENU_H, PANEL_FRAME_COLOR, FALSE);

	DrawShadowText(SIDE_MENU_X + SIDE_MENU_PADDING_X, SIDE_MENU_TITLE_Y, title, COLOR_GOLD);
	if (drawDivider)
	{
		DrawLine(SIDE_MENU_X + SIDE_MENU_LINE_MARGIN_X, SIDE_MENU_DIVIDER_Y, SIDE_MENU_X + SIDE_MENU_W - SIDE_MENU_LINE_MARGIN_X, SIDE_MENU_DIVIDER_Y, PANEL_FRAME_COLOR);
	}
}

void HudDrawSystem::DrawDamageAreaRainEffect(EcsRegistry& registry, float deltaTime)
{
	auto players = registry.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent>();

	if (players.empty())
	{
		return;
	}

	const PlayerStateComponent& playerState = registry.GetComponent<PlayerStateComponent>(players.front());

	if (playerState.isInDamageArea)
	{
		rainIntensity_ = (std::min)(RAIN_MAX_INTENSITY, rainIntensity_ + RAIN_FADE_SPEED * deltaTime);
	}
	else
	{
		rainIntensity_ = (std::max)(RAIN_MIN_INTENSITY, rainIntensity_ - RAIN_FADE_SPEED * deltaTime);
	}

	if (rainIntensity_ <= RAIN_MIN_INTENSITY)
	{
		rainTime_ = 0.0f;
		return;
	}

	rainTime_ += deltaTime;

	const int rainShaderHandle = ResourceManager::GetInstance().GetHandleId(L"PS_RAIN");

	if (rainShaderHandle == -1)
	{
		return;
	}

	if (!rainRenderer_)
	{
		rainRenderer_ = std::make_unique<ShaderRenderer>();
	}

	RainShaderParam param{};
	param.time = rainTime_;
	param.intensity = rainIntensity_;
	param.screenWidth = static_cast<float>(Application::SCREEN_SIZE_X);
	param.screenHeight = static_cast<float>(Application::SCREEN_SIZE_Y);

	RenderCommand command{};
	command.renderType = RENDER_TYPE::DRAW_2D;
	command.vertexShaderHandleId = -1;
	command.pixelShaderHandleId = rainShaderHandle;
	command.modelHandleId = -1;
	command.textureHandleId = -1;
	command.normalMapHandleId = -1;
	command.positionX = 0.0f;
	command.positionY = 0.0f;
	command.scaleSize = RAIN_DEFAULT_SCALE;
	command.pixelParameterSize = static_cast<int>(sizeof(RainShaderParam));
	command.pixelParameterData.resize(sizeof(RainShaderParam));
	std::memcpy(command.pixelParameterData.data(), &param, sizeof(RainShaderParam));

	rainRenderer_->BeginBatch();
	rainRenderer_->ExecuteCommand(command);
	rainRenderer_->EndBatch();
}

void HudDrawSystem::DrawResultUi(EcsRegistry& registry) const
{
	auto players = registry.GetEntitiesWith<PlayerInputComponent, PlayerStateComponent>();

	if (players.empty())
	{
		return;
	}

	const PlayerStateComponent& state = registry.GetComponent<PlayerStateComponent>(players.front());

	if (state.resultState == PlayerStateComponent::RESULT_STATE::NONE)
	{
		return;
	}

	const bool isVictory = (state.resultState == PlayerStateComponent::RESULT_STATE::VICTORY);
	const float uiDelay = isVictory ? VICTORY_UI_DELAY : RESULT_UI_DELAY;
	const float fadeInEnd = isVictory ? VICTORY_FADE_IN_END : RESULT_FADE_IN_END;
	const float holdEnd = isVictory ? VICTORY_HOLD_END : RESULT_HOLD_END;
	const float fadeOutEnd = isVictory ? VICTORY_FADE_OUT_END : RESULT_FADE_OUT_END;

	const float t = state.resultElapsedTime;
	float bannerRatio = 1.0f;
	int backdropAlpha = RESULT_BACKDROP_ALPHA;
	int outBlackAlpha = 0;

	if (t < uiDelay)
	{
		bannerRatio = 0.0f;
		backdropAlpha = 0;
	}
	else if (t < fadeInEnd)
	{
		const float inDuration = fadeInEnd - uiDelay;
		const float p = std::clamp((t - uiDelay) / inDuration, 0.0f, 1.0f);
		bannerRatio = p * p * (3.0f - 2.0f * p);
		backdropAlpha = static_cast<int>(static_cast<float>(RESULT_BACKDROP_ALPHA) * bannerRatio);
	}
	else if (t >= holdEnd)
	{
		const float outDuration = fadeOutEnd - holdEnd;
		const float p = std::clamp((t - holdEnd) / outDuration, 0.0f, 1.0f);
		const float smoothOut = p * p * (3.0f - 2.0f * p);
		outBlackAlpha = static_cast<int>(static_cast<float>(RESULT_FULL_ALPHA) * smoothOut);
	}

	if (backdropAlpha > 0)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, backdropAlpha);
		DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, COLOR_TEXT_SHADOW, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	const int uiAlpha = static_cast<int>(static_cast<float>(RESULT_FULL_ALPHA) * bannerRatio);

	if (uiAlpha > 0)
	{
		const wchar_t* bannerKey = isVictory ? L"IMAGE_RESULT_VICTORY" : L"IMAGE_RESULT_DEFEAT";
		const int bannerHandle = ResourceManager::GetInstance().GetHandleId(bannerKey);

		if (bannerHandle != -1)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, uiAlpha);
			DrawExtendGraph(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, bannerHandle, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
		else
		{
			const int centerY = Application::SCREEN_HALF_Y;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, uiAlpha);
			DrawBox(0, centerY - RESULT_FALLBACK_HALF_H, Application::SCREEN_SIZE_X, centerY + RESULT_FALLBACK_HALF_H, COLOR_TEXT_SHADOW, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

			const wchar_t* mainText = isVictory ? L"VICTORY ACHIEVED" : L"YOU DIED";
			const unsigned int mainColor = isVictory ? COLOR_VICTORY_TEXT : COLOR_DEFEAT_TEXT;
			const int mainW = GetSpriteTextWidth(mainText, 1.6f);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, uiAlpha);
			DrawSpriteText(Application::SCREEN_HALF_X - (mainW / 2), centerY - 20, mainText, 1.6f, mainColor);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
	}

	// フェードアウト時はバナーの上から画面全体をゆっくり黒で覆う
	if (outBlackAlpha > 0)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, outBlackAlpha);
		DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, COLOR_TEXT_SHADOW, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

void HudDrawSystem::DrawFlaskSlot(const PlayerStateComponent& state) const
{
	const int flaskX = EQUIP_SLOT_BASE_X + (EQUIP_SLOT_DISPLAY_COUNT * (EQUIP_SLOT_WIDTH + EQUIP_SLOT_GAP)) + FLASK_SLOT_EXTRA_GAP;

	DrawUiPanelBackground(flaskX, EQUIP_SLOT_BASE_Y, EQUIP_SLOT_WIDTH, EQUIP_SLOT_HEIGHT, SLOT_BG_ALPHA, COLOR_BG);
	DrawBox(flaskX, EQUIP_SLOT_BASE_Y, flaskX + EQUIP_SLOT_WIDTH, EQUIP_SLOT_BASE_Y + EQUIP_SLOT_HEIGHT, COLOR_MENU_FRAME, FALSE);

	const int flaskIconHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_FLASK_ICON");

	if (flaskIconHandle != -1)
	{
		if (state.flaskCount <= 0)
		{
			SetDrawBright(FLASK_EMPTY_BRIGHTNESS, FLASK_EMPTY_BRIGHTNESS, FLASK_EMPTY_BRIGHTNESS);
		}

		DrawExtendGraph(flaskX + SLOT_ICON_PADDING_X, EQUIP_SLOT_BASE_Y + SLOT_ICON_PADDING_TOP, flaskX + EQUIP_SLOT_WIDTH - SLOT_ICON_PADDING_X, EQUIP_SLOT_BASE_Y + EQUIP_SLOT_HEIGHT - SLOT_ICON_PADDING_BOTTOM, flaskIconHandle, TRUE);
		SetDrawBright(DEFAULT_DRAW_BRIGHTNESS, DEFAULT_DRAW_BRIGHTNESS, DEFAULT_DRAW_BRIGHTNESS);
	}

	DrawFormatString(flaskX + SLOT_KEY_LABEL_OFFSET_X, EQUIP_SLOT_BASE_Y + SLOT_KEY_LABEL_OFFSET_Y, COLOR_GOLD, L"%ls", FLASK_KEY_LABEL);

	constexpr int FLASK_COUNT_TEXT_BUF_SIZE = 16;
	wchar_t flaskCountText[FLASK_COUNT_TEXT_BUF_SIZE]{};
	swprintf_s(flaskCountText, L"%d", state.flaskCount);
	const unsigned int countColor = (state.flaskCount > 0) ? COLOR_TEXT : COLOR_FLASK_EMPTY_TEXT;

	DrawSpriteText(flaskX + EQUIP_SLOT_WIDTH - FLASK_COUNT_OFFSET_X, EQUIP_SLOT_BASE_Y + EQUIP_SLOT_HEIGHT - FLASK_COUNT_OFFSET_Y, flaskCountText, FLASK_COUNT_TEXT_SCALE, countColor);
}

void HudDrawSystem::DrawLockOnMarker(EcsRegistry& registry) const
{
	auto cameras = registry.GetEntitiesWith<CameraComponent>();
	if (cameras.empty())
	{
		return;
	}

	const Entity locked = registry.GetComponent<CameraComponent>(cameras[0]).lockOnTarget;
	if (locked == NULL_ENTITY ||
		!registry.HasComponent<EnemyComponent>(locked) ||
		!registry.HasComponent<TransformComponent>(locked) ||
		!registry.HasComponent<StatusComponent>(locked) ||
		registry.GetComponent<StatusComponent>(locked).currentHp <= 0)
	{
		return;
	}

	const auto& enemyComp = registry.GetComponent<EnemyComponent>(locked);
	const bool isLarge =
		(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS) ||
		(enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::BOSS);
	const VECTOR targetPos = VAdd(
		registry.GetComponent<TransformComponent>(locked).position,
		VGet(0.0f, isLarge ? 14.0f : 8.0f, 0.0f));
	const VECTOR screenPos = ConvWorldPosToScreenPos(targetPos);

	if (screenPos.z >= 0.0f && screenPos.z <= 1.0f)
	{
		const int sx = static_cast<int>(screenPos.x);
		const int sy = static_cast<int>(screenPos.y);
		const unsigned int markerColor = (enemyComp.staggerTimer > 0.0f)
			? GetColor(255, 200, 60)   // スタン中（致命可能）：金色
			: GetColor(245, 245, 245); // 通常時：白
		DrawCircle(sx, sy, 14, markerColor, FALSE, 2);
		DrawCircle(sx, sy, 3, markerColor, TRUE);
	}
}

void HudDrawSystem::Update(EcsRegistry& registry)
{
	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();

	DrawDamageAreaRainEffect(registry, deltaTime);

	const int frameHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_FRAME");
	Resource hpBarRes = ResourceManager::GetInstance().Load(L"IMAGES_HUD_HP_BAR");
	int gaugeHandles[3]{ -1, -1, -1 };
	hpBarRes.CopyHandle(gaugeHandles);

	DrawNormalEnemyHpBars(registry, deltaTime);
	DrawLockOnMarker(registry);
	DrawPlayerHud(registry, deltaTime, frameHandle, gaugeHandles);
	DrawMiniBossHpBar(registry, deltaTime, frameHandle, gaugeHandles);
	DrawBlessingUi(registry);
	DrawRewardUi(registry);
	DrawSortieUi(registry);
	DrawTutorialUi(registry);
	DrawInventoryUi(registry);
	DrawFullMap(registry);
	DrawTitleConfirmUi(registry);
	DrawResultUi(registry);
}
