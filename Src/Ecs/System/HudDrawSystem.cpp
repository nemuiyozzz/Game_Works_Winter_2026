#include "../../Pch.h"
#include "HudDrawSystem.h"
#include "../Component/PlayerInputComponent.h"
#include "../Component/StatusComponent.h"
#include "../Component/PlayerStateComponent.h"
#include "../Component/EnemyComponent.h"
#include "../Component/TransformComponent.h"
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

namespace
{
	// プレイヤーHUD描画用の定数（ナイトレイン準拠レイアウト）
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

	// 画面下部中央のスキル・アーツアイコン配置定数
	constexpr int SKILL_ICON_OFFSET_X = -76; // 画面中央からのスキルアイコンXオフセット
	constexpr int ARTS_ICON_OFFSET_X = 66;   // 画面中央からのアーツアイコンXオフセット
	constexpr int BOTTOM_ICON_CENTER_Y = Application::SCREEN_SIZE_Y - 82; // アイコン中心Y座標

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
	constexpr unsigned int COLOR_DISABLED = 0x777777;    // 選択不可（経験値不足）色
	constexpr unsigned int COLOR_MENU_FRAME = 0x8a7950;  // メニュー枠線色

	// 祝福ガイド・レベルアップメニュー関連定数
	constexpr int PROMPT_WIDTH = 420;
	constexpr int PROMPT_HEIGHT = 40;
	constexpr int PROMPT_X = (Application::SCREEN_SIZE_X - PROMPT_WIDTH) / 2;
	constexpr int PROMPT_Y = Application::SCREEN_SIZE_Y - 160;
	constexpr int MENU_X = 110;
	constexpr int MENU_Y = 210;
	constexpr int MENU_WIDTH = 470;
	constexpr int MENU_HEIGHT = 320;
	constexpr int NOTICE_X = (Application::SCREEN_SIZE_X / 2) - 60;
	constexpr int NOTICE_Y = 120;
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
		// 1. ベースとして未チャージ部分（暗め）を全体描画
		SetDrawBright(65, 65, 78);
		DrawRotaGraph(centerX, centerY, scale, 0.0, iconHandle, TRUE);
		SetDrawBright(255, 255, 255);

		// 2. チャージ済み領域を下端から上へ向かって明るく＋加算発光で上書き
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

		// 3. 発動可能時は外周に発光リングを重ねる
		if (isReady)
		{
			const int ringAlpha = static_cast<int>(100.0f + 50.0f * pulse);
			SetDrawBlendMode(DX_BLENDMODE_ADD, ringAlpha);
			DrawCircle(centerX, centerY, fallbackRadius + 2, glowColor, FALSE, 2);
			DrawCircle(centerX, centerY, fallbackRadius + 5, glowColor, FALSE, 1);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
	}
	else
	{
		DrawCircle(centerX, centerY, fallbackRadius, isReady ? glowColor : COLOR_DISABLED, FALSE, 2);
	}
}

const int* HudDrawSystem::GetHudFontGlyphHandles(void) const
{
	static int glyphHandles[256]{};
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
			L"上下不中主伐倍備入全剣力動十可右呑周命器回囲在地城士夜大字安定尽左帯御必戻所手択持撃攻敵明替最朝未機武決消游潜特率画祝福移空能致装要触討調費足選閉防面騎（）：？";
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
	if (ch >= 0x80)
	{
		return 30.0f * scale;
	}
	switch (ch)
	{
	case L' ': return 11.0f * scale;
	case L'.': case L',': case L':': case L';': case L'\'': case L'!': case L'|':
	case L'i': case L'l': case L'I':
		return 11.0f * scale;
	case L'[': case L']': case L'(': case L')': case L'/': case L'-': case L'1':
		return 15.0f * scale;
	case L'W': case L'M': case L'm': case L'w': case L'@':
		return 24.0f * scale;
	default:
		return 18.0f * scale;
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
		if (glyphIdx >= 0 && glyphIdx < 256 && ch != L' ')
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

	// 0. 左上レベルオーブ＋レベル数値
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

	// 0.5 右上の経験値（ルーン）表示枠（ナイトレイン準拠：フェード帯＋紋章＋右寄せ数値）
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
		L"[M] MAP", 0.62f, COLOR_TEXT);

	// 0.75 左下の武器スロット枠（装備中の左手・右手武器アイコン表示）
	constexpr int SLOT_W = 64;
	constexpr int SLOT_H = 74;
	constexpr int SLOT_BASE_X = 34;
	constexpr int SLOT_BASE_Y = Application::SCREEN_SIZE_Y - SLOT_H - 28;
	int equippedIds[2] = { -1, -1 };
	if (registry.HasComponent<WeaponInventoryComponent>(playerEntity))
	{
		const auto& inv = registry.GetComponent<WeaponInventoryComponent>(playerEntity);
		equippedIds[0] = inv.leftSlots[inv.activeLeftIndex].weaponId;
		equippedIds[1] = inv.rightSlots[inv.activeRightIndex].weaponId;
	}
	for (int i = 0; i < 2; ++i)
	{
		const int sx = SLOT_BASE_X + (i * (SLOT_W + 10));
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
		DrawBox(sx, SLOT_BASE_Y, sx + SLOT_W, SLOT_BASE_Y + SLOT_H, COLOR_BG, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		DrawBox(sx, SLOT_BASE_Y, sx + SLOT_W, SLOT_BASE_Y + SLOT_H, COLOR_MENU_FRAME, FALSE);

		const int iconHandle = GetWeaponIconHandle(equippedIds[i]);
		if (iconHandle != -1)
		{
			DrawExtendGraph(sx + 4, SLOT_BASE_Y + 8, sx + SLOT_W - 4, SLOT_BASE_Y + SLOT_H - 4, iconHandle, TRUE);
		}
		const wchar_t* slotLabel = (i == 0) ? L"L" : L"R";
		DrawFormatString(sx + 6, SLOT_BASE_Y + 4, COLOR_GOLD, L"%ls", slotLabel);
	}

	// 1. HPバーの描画（最大HPに応じて横幅が変動）
	const int hpBarWidth = CalcDynamicBarWidth(
		static_cast<float>(status.maxHp), 100.0f, 260, 1.8f, 200, 680);
	const int hpInnerWidth = (std::max)(1, hpBarWidth - (INNER_MARGIN_X * 2));

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
	DrawBox(
		BAR_BASE_X + INNER_MARGIN_X, HP_BAR_Y + INNER_MARGIN_Y,
		BAR_BASE_X + hpBarWidth - INNER_MARGIN_X, HP_BAR_Y + GAUGE_TEX_HEIGHT - INNER_MARGIN_Y,
		COLOR_BG, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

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

	// 2. スタミナバーの描画（最大スタミナに応じて横幅が変動）
	const int staminaBarWidth = CalcDynamicBarWidth(
		state.maxStamina, 100.0f, 220, 2.4f, 180, 640);
	const int staminaInnerWidth = (std::max)(1, staminaBarWidth - (INNER_MARGIN_X * 2));

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
	DrawBox(
		BAR_BASE_X + INNER_MARGIN_X, STAMINA_BAR_Y + INNER_MARGIN_Y,
		BAR_BASE_X + staminaBarWidth - INNER_MARGIN_X, STAMINA_BAR_Y + GAUGE_TEX_HEIGHT - INNER_MARGIN_Y,
		COLOR_BG, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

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

	// 3. 画面下部中央：ナイトレイン風の円形スキル・アーツアイコン表示
	const int screenCenterX = Application::SCREEN_SIZE_X / 2;
	const bool isUsingGamepad =
		(KeyConfInputManager::GetInstance().GetActiveInputDevice() ==
			KeyConfInputManager::ACTIVE_INPUT_DEVICE::GAMEPAD);

	// 3-1. スキルアイコン（左側：秒数・バーを出さず画像の輝きでチャージ表現）
	const int skillCenterX = screenCenterX + SKILL_ICON_OFFSET_X;
	const int skillCenterY = BOTTOM_ICON_CENTER_Y;
	const int skillIconHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_SKILL_ICON");
	const bool isSkillReady = (state.skillCooldownTimer <= 0.0f);
	const float skillRatio = (state.skillMaxCooldown > 0.0f)
		? (1.0f - (state.skillCooldownTimer / state.skillMaxCooldown))
		: 1.0f;

	DrawGlowingChargeIcon(
		skillCenterX, skillCenterY,
		skillIconHandle, 0.98,
		skillRatio, isSkillReady,
		42, COLOR_SKILL);

	const wchar_t* skillKeyText = isUsingGamepad ? L"LT+Y" : L"E";
	const float keyHintScale = 0.68f;
	const int skillKeyW = GetSpriteTextWidth(skillKeyText, keyHintScale);
	DrawSpriteText(
		skillCenterX - (skillKeyW / 2), skillCenterY + 40,
		skillKeyText, keyHintScale, isSkillReady ? COLOR_SKILL : COLOR_TEXT);

	// 3-2. アーツアイコン（右側・大きめ：％・バーを出さず画像の輝きでチャージ表現）
	const int artsCenterX = screenCenterX + ARTS_ICON_OFFSET_X;
	const int artsCenterY = BOTTOM_ICON_CENTER_Y;
	const int artsIconHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_ARTS_ICON");
	const float artsRatio = (state.maxArtsGauge > 0.0f)
		? (state.artsGauge / state.maxArtsGauge)
		: 0.0f;
	const bool isArtsReady = (state.artsGauge >= state.maxArtsGauge);

	DrawGlowingChargeIcon(
		artsCenterX, artsCenterY,
		artsIconHandle, 1.04,
		artsRatio, isArtsReady,
		55, COLOR_ARTS);

	const wchar_t* artsKeyText = isUsingGamepad ? L"RT+Y" : L"R";
	const int artsKeyW = GetSpriteTextWidth(artsKeyText, keyHintScale);
	DrawSpriteText(
		artsCenterX - (artsKeyW / 2), artsCenterY + 50,
		artsKeyText, keyHintScale, isArtsReady ? COLOR_GOLD : COLOR_TEXT);

	// 4. クローショット発動中のワイヤーライン簡易描画
	if (state.isClawWireActive && registry.HasComponent<TransformComponent>(playerEntity))
	{
		VECTOR startWorld = VAdd(
			registry.GetComponent<TransformComponent>(playerEntity).position,
			VGet(0.0f, 8.0f, 0.0f));
		VECTOR endWorld = VAdd(state.clawWireTargetPos, VGet(0.0f, 8.0f, 0.0f));
		VECTOR startScreen = ConvWorldPosToScreenPos(startWorld);
		VECTOR endScreen = ConvWorldPosToScreenPos(endWorld);
		if (startScreen.z >= 0.0f && startScreen.z <= 1.0f &&
			endScreen.z >= 0.0f && endScreen.z <= 1.0f)
		{
			DrawLineAA(
				startScreen.x, startScreen.y,
				endScreen.x, endScreen.y,
				COLOR_SKILL, 3.0f);
		}
	}

	// 5. クロー長押しエイム中のターゲット選択レティクル描画
	if (state.isClawAiming)
	{
		const int centerX = Application::SCREEN_SIZE_X / 2;
		const int centerY = Application::SCREEN_SIZE_Y / 2;
		const unsigned int reticleColor = (state.clawAimTargetType == 1)
			? COLOR_HP
			: ((state.clawAimTargetType == 2) ? COLOR_SKILL : COLOR_DISABLED);
		const wchar_t* labelText = (state.clawAimTargetType == 1)
			? L"[ENEMY]"
			: ((state.clawAimTargetType == 2) ? L"[GROUND / OBJECT]" : L"[FORWARD]");

		DrawCircle(centerX, centerY, 16, reticleColor, FALSE, 2);
		DrawCircle(centerX, centerY, 3, reticleColor, TRUE);
		DrawFormatString(centerX - 48, centerY + 24, reticleColor, L"%ls", labelText);

		const VECTOR targetScreen = ConvWorldPosToScreenPos(state.clawAimTargetPos);
		if (targetScreen.z >= 0.0f && targetScreen.z <= 1.0f)
		{
			DrawCircle(
				static_cast<int>(targetScreen.x),
				static_cast<int>(targetScreen.y),
				12, reticleColor, FALSE, 2);
		}
	}

	// 6. 体勢崩し（致命の一撃可能）中の敵への黄金マーカー描画
	auto staggerEnemies = registry.GetEntitiesWith<EnemyComponent, TransformComponent, StatusComponent>();
	for (Entity enemyEntity : staggerEnemies)
	{
		const auto& enemyComp = registry.GetComponent<EnemyComponent>(enemyEntity);
		const auto& enemyStatus = registry.GetComponent<StatusComponent>(enemyEntity);
		if (enemyComp.staggerTimer <= 0.0f || enemyStatus.currentHp <= 0)
		{
			continue;
		}
		const VECTOR enemyPos = registry.GetComponent<TransformComponent>(enemyEntity).position;
		const float markerY = (enemyComp.enemyType == EnemyComponent::ENEMY_TYPE::MINI_BOSS) ? 14.0f : 7.0f;
		const VECTOR screenPos = ConvWorldPosToScreenPos(VAdd(enemyPos, VGet(0.0f, markerY, 0.0f)));
		if (screenPos.z >= 0.0f && screenPos.z <= 1.0f)
		{
			const int mx = static_cast<int>(screenPos.x);
			const int my = static_cast<int>(screenPos.y);
			DrawCircle(mx, my, 14, COLOR_GOLD, FALSE, 2);
			DrawCircle(mx, my, 5, COLOR_GOLD, TRUE);
			DrawFormatString(mx - 26, my - 30, COLOR_GOLD, L"致命可!");
		}
	}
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

		const bool isEngaged = enemyComp.isPlayerDetected ||
			(enemyComp.hpBarDisplayTimer > 0.0f) ||
			(status.currentHp < status.maxHp);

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
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 180);
		DrawBox(
			BOSS_BAR_X + INNER_MARGIN_X, BOSS_BAR_Y + INNER_MARGIN_Y,
			BOSS_BAR_X + BOSS_BAR_WIDTH - INNER_MARGIN_X, BOSS_BAR_Y + BOSS_BAR_HEIGHT - INNER_MARGIN_Y,
			COLOR_BG, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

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

	// 祝福接触中のガイド表示（操作デバイスに応じて F / Y を自動切替）
	if (state.isTouchingBlessing && !state.isBlessingMenuOpen)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 195);
		DrawBox(
			PROMPT_X, PROMPT_Y,
			PROMPT_X + PROMPT_WIDTH, PROMPT_Y + PROMPT_HEIGHT,
			COLOR_BG, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		DrawBox(
			PROMPT_X, PROMPT_Y,
			PROMPT_X + PROMPT_WIDTH, PROMPT_Y + PROMPT_HEIGHT,
			COLOR_MENU_FRAME, FALSE);

		if (state.isBlessingSealed)
		{
			DrawShadowText(
				PROMPT_X + 36, PROMPT_Y + 12,
				L"周囲に敵がいるため祝福が機能しない", 0xff8888);
		}
		else
		{
			const wchar_t* promptText = isUsingGamepad
				? L"[Y] 祝福に触れる（レベルアップ）"
				: L"[F] 祝福に触れる（レベルアップ）";
			DrawShadowText(
				PROMPT_X + 52, PROMPT_Y + 12,
				promptText, COLOR_TEXT);
		}
	}

	if (!state.isBlessingMenuOpen)
	{
		return;
	}

	// レベルアップメニューパネル
	DrawUiPanelBackground(MENU_X, MENU_Y, MENU_WIDTH, MENU_HEIGHT, 220, COLOR_BG);
	DrawBox(MENU_X, MENU_Y, MENU_X + MENU_WIDTH, MENU_Y + MENU_HEIGHT, COLOR_MENU_FRAME, FALSE);

	DrawShadowText(MENU_X + 24, MENU_Y + 20, L"祝福 - レベルアップ", COLOR_GOLD);

	const bool canLevelUp = (status.currentExperience >= status.nextLevelExperience);
	const int textX = MENU_X + 28;

	DrawFormatString(
		textX, MENU_Y + 60, COLOR_TEXT,
		L"レベル :  Lv.%d  ->  Lv.%d", status.level, status.level + 1);
	DrawFormatString(
		textX, MENU_Y + 88, COLOR_TEXT,
		L"最大HP :  %d  ->  %d", status.maxHp, status.maxHp + status.growthHp);
	DrawFormatString(
		textX, MENU_Y + 116, COLOR_TEXT,
		L"攻撃力 :  %d  ->  %d", status.attackPower, status.attackPower + status.growthAttack);
	DrawFormatString(
		textX, MENU_Y + 144, COLOR_TEXT,
		L"防御力 :  %d  ->  %d", status.defensePower, status.defensePower + status.growthDefense);

	const unsigned int expColor = canLevelUp ? COLOR_GOLD : COLOR_DISABLED;
	DrawFormatString(
		textX, MENU_Y + 178, expColor,
		L"所持EXP : %d  /  必要EXP : %d",
		status.currentExperience, status.nextLevelExperience);

	// 選択肢 0: レベルアップ
	const int buttonX = MENU_X + 28;
	const int buttonWidth = MENU_WIDTH - 56;
	const int buttonHeight = 32;
	const int levelButtonY = MENU_Y + 214;
	const int closeButtonY = MENU_Y + 254;

	if (state.blessingMenuIndex == 0)
	{
		DrawBox(
			buttonX, levelButtonY, buttonX + buttonWidth, levelButtonY + buttonHeight,
			COLOR_MENU_FRAME, FALSE);
	}
	DrawShadowText(
		buttonX + 14, levelButtonY + 8,
		canLevelUp ? L"> レベルアップする" : L"> レベルアップする（EXP不足）",
		canLevelUp ? (state.blessingMenuIndex == 0 ? COLOR_GOLD : COLOR_TEXT) : COLOR_DISABLED);

	// 選択肢 1: 閉じる
	if (state.blessingMenuIndex == 1)
	{
		DrawBox(
			buttonX, closeButtonY, buttonX + buttonWidth, closeButtonY + buttonHeight,
			COLOR_MENU_FRAME, FALSE);
	}
	DrawShadowText(
		buttonX + 14, closeButtonY + 8, L"> 閉じる",
		(state.blessingMenuIndex == 1) ? COLOR_GOLD : COLOR_TEXT);

	const wchar_t* guideText = isUsingGamepad
		? L"[十字キー] 選択   [A] 決定   [B] 閉じる"
		: L"[W/S] 選択   [F/Enter] 決定   [Esc] 閉じる";
	DrawShadowText(
		MENU_X + 24, MENU_Y + MENU_HEIGHT - 26,
		guideText, COLOR_TEXT);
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

	// 背景暗幕とマップ本体パネル
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 165);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, COLOR_TEXT_SHADOW, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 225);
	DrawBox(mapLeft, mapTop, mapRight, mapBottom, 0x10151e, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// グリッド線
	constexpr int GRID_DIVISIONS = 4;
	for (int i = 1; i < GRID_DIVISIONS; ++i)
	{
		const int gx = mapLeft + (mapSize * i) / GRID_DIVISIONS;
		const int gy = mapTop + (mapSize * i) / GRID_DIVISIONS;
		DrawLine(gx, mapTop, gx, mapBottom, 0x222c3a);
		DrawLine(mapLeft, gy, mapRight, gy, 0x222c3a);
	}

	// 1. 建物・障害物(BOXコライダー)の描画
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
			if (collider->GetShapeType() == ColliderBase::SHAPE::BOX &&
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
				DrawTriangle(cx, cy - 8, cx + 8, cy, cx, cy + 8, COLOR_GOLD, TRUE);
				DrawTriangle(cx, cy - 8, cx - 8, cy, cx, cy + 8, COLOR_GOLD, TRUE);
			}
			else if (collider->GetCollisionTag() == ColliderBase::TAG::SPIRIT_SPRING)
			{
				const VECTOR pos = registry.GetComponent<TransformComponent>(colEntity).position;
				int sx = 0;
				int sy = 0;
				WorldToMapPos(pos, mapCenterX, mapCenterY, mapHalfSize, WORLD_HALF_EXTENT, sx, sy);
				DrawCircle(sx, sy, 6, COLOR_SKILL, FALSE, 2);
				DrawCircle(sx, sy, 2, COLOR_TEXT, TRUE);
			}
		}
	}

	// 2. 収縮安全地帯（DamageAreaComponent::DAMAGE_OUTSIDE）の円描画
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

	// 3. プレイヤー現在位置＆向き矢印
	const TransformComponent& playerTransform =
		registry.GetComponent<TransformComponent>(playerEntity);
	int px = 0;
	int py = 0;
	WorldToMapPos(
		playerTransform.position, mapCenterX, mapCenterY, mapHalfSize, WORLD_HALF_EXTENT, px, py);
	const float forwardAngle = playerTransform.rotationEuler.y - DX_PI_F;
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
	DrawCircle(px, py, 14, COLOR_SKILL, FALSE, 1);

	// 5. 外枠・方角・タイトル・凡例
	DrawBox(mapLeft, mapTop, mapRight, mapBottom, COLOR_MENU_FRAME, FALSE);
	DrawBox(mapLeft - 2, mapTop - 2, mapRight + 2, mapBottom + 2, 0x3b4656, FALSE);
	DrawShadowText(mapCenterX - 4, mapTop + 8, L"N", COLOR_GOLD);
	DrawShadowText(mapCenterX - 4, mapBottom - 24, L"S", COLOR_TEXT);
	DrawShadowText(mapLeft + 10, mapCenterY - 8, L"W", COLOR_TEXT);
	DrawShadowText(mapRight - 22, mapCenterY - 8, L"E", COLOR_TEXT);
	DrawShadowText(mapLeft, mapTop - 26, L"WORLD MAP  [M] 閉じる", COLOR_GOLD);

	// 凡例
	const int legX = mapRight + 20;
	const int legY = mapTop + 20;
	if (legX + 150 < Application::SCREEN_SIZE_X)
	{
		DrawShadowText(legX, legY, L"▲ プレイヤー", COLOR_TEXT);
		DrawShadowText(legX, legY + 26, L"◆ 祝福", COLOR_GOLD);
		DrawShadowText(legX, legY + 52, L"○ 安全地帯", COLOR_SKILL);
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
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 195);
		DrawBox(PROMPT_X, PROMPT_Y, PROMPT_X + PROMPT_WIDTH, PROMPT_Y + PROMPT_HEIGHT, COLOR_BG, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		DrawBox(PROMPT_X, PROMPT_Y, PROMPT_X + PROMPT_WIDTH, PROMPT_Y + PROMPT_HEIGHT, COLOR_GOLD, FALSE);

		const wchar_t* promptText = isUsingGamepad
			? L"[Y] 潜在する力を調べる（武器入手）"
			: L"[F] 潜在する力を調べる（武器入手）";
		DrawShadowText(PROMPT_X + 36, PROMPT_Y + 12, promptText, COLOR_GOLD);
		return;
	}

	if (!state.isRewardMenuOpen ||
		state.touchingRewardEntity == NULL_ENTITY ||
		!registry.HasComponent<RewardDropComponent>(state.touchingRewardEntity))
	{
		return;
	}

	const auto& reward = registry.GetComponent<RewardDropComponent>(state.touchingRewardEntity);

	// 左側3択パネル＋中央詳細パネル（ナイトレイン風）
	constexpr int LIST_X = 64;
	constexpr int LIST_Y = 170;
	constexpr int ITEM_W = 360;
	constexpr int ITEM_H = 88;
	constexpr int ITEM_GAP = 14;

	DrawUiPanelBackground(LIST_X, LIST_Y - 46, ITEM_W, 38, 200, 0x151b26);
	DrawBox(LIST_X, LIST_Y - 46, LIST_X + ITEM_W, LIST_Y - 8, COLOR_MENU_FRAME, FALSE);
	DrawShadowText(LIST_X + 16, LIST_Y - 35, L"潜在する力（1つ選択して入手）", COLOR_GOLD);

	for (int i = 0; i < RewardDropComponent::CHOICE_COUNT; ++i)
	{
		const int iy = LIST_Y + i * (ITEM_H + ITEM_GAP);
		const bool isSelected = (i == state.rewardMenuIndex);
		const int weaponId = reward.candidateWeaponIds[i];

		DrawUiPanelBackground(LIST_X, iy, ITEM_W, ITEM_H, isSelected ? 235 : 185, isSelected ? 0x1e2838 : 0x121720);
		DrawBox(LIST_X, iy, LIST_X + ITEM_W, iy + ITEM_H, isSelected ? COLOR_GOLD : COLOR_MENU_FRAME, FALSE);

		const int iconHandle = GetWeaponIconHandle(weaponId);
		if (iconHandle != -1)
		{
			DrawExtendGraph(LIST_X + 12, iy + 8, LIST_X + 84, iy + 80, iconHandle, TRUE);
		}
		DrawShadowText(
			LIST_X + 102, iy + 32,
			GetWeaponDisplayName(weaponId),
			isSelected ? COLOR_GOLD : COLOR_TEXT);
	}

	// 中央詳細パネル
	const int selectedWeaponId = reward.candidateWeaponIds[state.rewardMenuIndex];
	const auto* weaponData = FindWeaponMasterById(registry, selectedWeaponId);
	constexpr int DETAIL_X = LIST_X + ITEM_W + 32;
	constexpr int DETAIL_Y = LIST_Y;
	constexpr int DETAIL_W = 360;
	constexpr int DETAIL_H = 290;

	DrawUiPanelBackground(DETAIL_X, DETAIL_Y, DETAIL_W, DETAIL_H, 215, 0x121822);
	DrawBox(DETAIL_X, DETAIL_Y, DETAIL_X + DETAIL_W, DETAIL_Y + DETAIL_H, COLOR_MENU_FRAME, FALSE);

	const int detailIcon = GetWeaponIconHandle(selectedWeaponId);
	if (detailIcon != -1)
	{
		DrawExtendGraph(DETAIL_X + 20, DETAIL_Y + 20, DETAIL_X + 100, DETAIL_Y + 100, detailIcon, TRUE);
	}
	DrawShadowText(DETAIL_X + 116, DETAIL_Y + 30, GetWeaponDisplayName(selectedWeaponId), COLOR_GOLD);

	if (weaponData != nullptr)
	{
		DrawShadowText(
			DETAIL_X + 116, DETAIL_Y + 62,
			GetWeaponTypeDisplayName(weaponData->weaponType), COLOR_TEXT);

		wchar_t statBuf[64]{};
		swprintf_s(statBuf, L"攻撃倍率  : x%.2f", weaponData->attackMultiplier);
		DrawShadowText(DETAIL_X + 24, DETAIL_Y + 130, statBuf, COLOR_TEXT);
		swprintf_s(statBuf, L"消費スタミナ : %.0f", weaponData->staminaCost);
		DrawShadowText(DETAIL_X + 24, DETAIL_Y + 162, statBuf, COLOR_TEXT);
	}

	const wchar_t* guide = isUsingGamepad
		? L"[十字上下] 選択  [A] 入手  [B] 閉じる"
		: L"[W/S] 選択  [F/Enter] 入手  [Esc] 閉じる";
	DrawShadowText(DETAIL_X + 20, DETAIL_Y + DETAIL_H - 34, guide, COLOR_TEXT);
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

	constexpr int PANEL_W = 520;
	constexpr int PANEL_X = 32;
	constexpr int PANEL_Y = 24;
	constexpr int PANEL_H = Application::SCREEN_SIZE_Y - (PANEL_Y * 2);
	constexpr unsigned int NIGHTREIGN_FRAME_COLOR = 0x6f86a8;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 90);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, COLOR_TEXT_SHADOW, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	DrawUiPanelBackground(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, 220, 0x151e2e);
	DrawBox(PANEL_X, PANEL_Y, PANEL_X + PANEL_W, PANEL_Y + PANEL_H, NIGHTREIGN_FRAME_COLOR, FALSE);

	DrawShadowText(PANEL_X + 28, PANEL_Y + 24, L"装備  -  EQUIPMENT", COLOR_GOLD);
	DrawLine(PANEL_X + 20, PANEL_Y + 56, PANEL_X + PANEL_W - 20, PANEL_Y + 56, NIGHTREIGN_FRAME_COLOR);

	constexpr int SLOT_SIZE = 104;
	constexpr int SLOT_GAP = 18;
	constexpr int ROW_GAP = 34;
	constexpr int GRID_X = PANEL_X + 94;
	constexpr int GRID_Y = PANEL_Y + 96;

	for (int row = 0; row < 2; ++row)
	{
		const int sy = GRID_Y + row * (SLOT_SIZE + ROW_GAP);
		DrawShadowText(
			PANEL_X + 28, sy + 42,
			(row == 0) ? L"右手" : L"左手",
			COLOR_TEXT);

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

			DrawUiPanelBackground(sx, sy, SLOT_SIZE, SLOT_SIZE, 200, 0x18202c);
			const int iconHandle = GetWeaponIconHandle(weaponId);
			if (iconHandle != -1)
			{
				DrawExtendGraph(sx + 6, sy + 6, sx + SLOT_SIZE - 6, sy + SLOT_SIZE - 6, iconHandle, TRUE);
			}

			unsigned int borderColor = NIGHTREIGN_FRAME_COLOR;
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

	// グリッド下部の詳細表示（縦長左寄せパネル内）
	const int cursorWeaponId = (state.inventoryCursorRow == 0)
		? inventory.rightSlots[state.inventoryCursorCol].weaponId
		: inventory.leftSlots[state.inventoryCursorCol].weaponId;
	const auto* cursorWeapon = FindWeaponMasterById(registry, cursorWeaponId);

	constexpr int INFO_X = PANEL_X + 28;
	constexpr int INFO_Y = GRID_Y + 2 * (SLOT_SIZE + ROW_GAP) + 28;
	DrawLine(PANEL_X + 20, INFO_Y - 16, PANEL_X + PANEL_W - 20, INFO_Y - 16, NIGHTREIGN_FRAME_COLOR);

	const int detailIcon = GetWeaponIconHandle(cursorWeaponId);
	if (detailIcon != -1)
	{
		DrawUiPanelBackground(INFO_X, INFO_Y + 4, 84, 84, 200, 0x18202c);
		DrawBox(INFO_X, INFO_Y + 4, INFO_X + 84, INFO_Y + 88, NIGHTREIGN_FRAME_COLOR, FALSE);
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
		: L"[F] 同枠2回で装備  [Tab/Esc] 閉じる";
	DrawShadowText(PANEL_X + 28, PANEL_Y + PANEL_H - 64, invGuide1, COLOR_TEXT);
	DrawShadowText(PANEL_X + 28, PANEL_Y + PANEL_H - 34, invGuide2, COLOR_TEXT);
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
	constexpr int MODAL_W = 460;
	constexpr int MODAL_H = 200;
	constexpr int MODAL_X = (Application::SCREEN_SIZE_X - MODAL_W) / 2;
	constexpr int MODAL_Y = (Application::SCREEN_SIZE_Y - MODAL_H) / 2;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, COLOR_TEXT_SHADOW, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	DrawUiPanelBackground(MODAL_X, MODAL_Y, MODAL_W, MODAL_H, 225, 0x111722);
	DrawBox(MODAL_X, MODAL_Y, MODAL_X + MODAL_W, MODAL_Y + MODAL_H, COLOR_MENU_FRAME, FALSE);

	DrawShadowText(MODAL_X + 115, MODAL_Y + 34, L"タイトル画面に戻りますか？", COLOR_GOLD);

	const wchar_t* labels[2] = { L"はい", L"いいえ" };
	constexpr int BTN_W = 140;
	constexpr int BTN_H = 40;
	constexpr int BTN_Y = MODAL_Y + 92;
	for (int i = 0; i < 2; ++i)
	{
		const int bx = MODAL_X + 70 + i * (BTN_W + 40);
		const bool isSelected = (state.titleConfirmIndex == i);
		DrawBox(bx, BTN_Y, bx + BTN_W, BTN_Y + BTN_H, isSelected ? 0x1f2b3d : 0x151b26, TRUE);
		DrawBox(bx, BTN_Y, bx + BTN_W, BTN_Y + BTN_H, isSelected ? COLOR_GOLD : COLOR_MENU_FRAME, FALSE);
		DrawShadowText(bx + (i == 0 ? 52 : 44), BTN_Y + 11, labels[i], isSelected ? COLOR_GOLD : COLOR_TEXT);
	}

	const wchar_t* guide = isUsingGamepad
		? L"[十字] 選択  [A] 決定  [B] キャンセル"
		: L"[A/D] 選択  [F/Enter] 決定  [Esc] キャンセル";
	DrawShadowText(MODAL_X + 64, MODAL_Y + MODAL_H - 34, guide, COLOR_TEXT);
}

void HudDrawSystem::Update(EcsRegistry& registry)
{
	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();

	const int frameHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_FRAME");
	Resource hpBarRes = ResourceManager::GetInstance().Load(L"IMAGES_HUD_HP_BAR");
	int gaugeHandles[3]{ -1, -1, -1 };
	hpBarRes.CopyHandle(gaugeHandles);

	DrawNormalEnemyHpBars(registry, deltaTime);
	DrawPlayerHud(registry, deltaTime, frameHandle, gaugeHandles);
	DrawMiniBossHpBar(registry, deltaTime, frameHandle, gaugeHandles);
	DrawBlessingUi(registry);
	DrawRewardUi(registry);
	DrawInventoryUi(registry);
	DrawFullMap(registry);
	DrawTitleConfirmUi(registry);
}
