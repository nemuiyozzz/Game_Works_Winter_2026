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
	constexpr int SKILL_ICON_OFFSET_X = -68; // 画面中央からのスキルアイコンXオフセット
	constexpr int ARTS_ICON_OFFSET_X = 56;   // 画面中央からのアーツアイコンXオフセット
	constexpr int BOTTOM_ICON_CENTER_Y = Application::SCREEN_SIZE_Y - 76; // アイコン中心Y座標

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

	/// @brief 現在HPの割合（0.0〜1.0）を計算する
	float CalcHpRatio(const StatusComponent& status)
	{
		float ratio = (status.maxHp > 0)
			? static_cast<float>(status.currentHp) / static_cast<float>(status.maxHp)
			: 0.0f;
		return (std::max)(0.0f, (std::min)(1.0f, ratio));
	}

	/// @brief 遅延ダメージ追従割合を更新する
	void UpdateDelayedHp(StatusComponent& status, float hpRatio, float deltaTime)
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

	/// @brief 左右端の装飾幅を維持したまま横幅を伸縮して描画する（3スライス描画）
	void DrawThreeSliceGraph(
		int x, int y, int totalWidth, int height,
		int graphHandle, int texWidth, int texHeight, int capWidth)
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

	/// @brief プレイヤーの最大値（HP/スタミナ）に応じた動的バー幅を算出する
	int CalcDynamicBarWidth(
		float maxValue, float baseValue, int baseWidth,
		float pixelsPerUnit, int minWidth, int maxWidth)
	{
		const int rawWidth = baseWidth + static_cast<int>((maxValue - baseValue) * pixelsPerUnit);
		return (std::max)(minWidth, (std::min)(maxWidth, rawWidth));
	}

	/// @brief 武器IDから武器マスターデータを検索する
	const WeaponDataLoader::WeaponBinaryData* FindWeaponMasterById(
		EcsRegistry& registry, int weaponId)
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

	/// @brief 武器IDに対応する武器アイコン画像ハンドルを取得する
	int GetWeaponIconHandle(int weaponId)
	{
		if (weaponId < 0 || weaponId > 5)
		{
			return -1;
		}
		const std::wstring key = L"IMAGE_WEAPON_ICON_" + std::to_wstring(weaponId);
		return ResourceManager::GetInstance().GetHandleId(key);
	}

	/// @brief 武器IDに対応する日本語表示名を返す
	const wchar_t* GetWeaponDisplayName(int weaponId)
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

	/// @brief 武器種別の日本語表示名を返す
	const wchar_t* GetWeaponTypeDisplayName(int weaponType)
	{
		switch (static_cast<WEAPON_TYPE>(weaponType))
		{
		case WEAPON_TYPE::COLOSSAL_WEAPON:  return L"特大武器";
		case WEAPON_TYPE::GREATSWORD:       return L"大剣";
		default:                            return L"武器";
		}
	}

	/// @brief プレイヤー自身のHP・スタミナ・スキル/アーツHUDを描画する（ナイトレイン配置）
	void DrawPlayerHud(
		EcsRegistry& registry, float deltaTime,
		int frameHandle, const int gaugeHandles[3])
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
		const int lvDigitOffsetX = (status.level >= 10) ? -9 : -5;
		DrawFormatString(orbCenterX + lvDigitOffsetX + 1, orbCenterY - 7, COLOR_TEXT_SHADOW, L"%d", status.level);
		DrawFormatString(orbCenterX + lvDigitOffsetX, orbCenterY - 8, COLOR_TEXT, L"%d", status.level);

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
		const int expTextWidth = GetDrawStringWidth(expText, static_cast<int>(wcslen(expText)));
		const int expTextX = EXP_BOX_X + EXP_BOX_W - 28 - expTextWidth;
		DrawFormatString(expTextX + 1, EXP_BOX_Y + 9, COLOR_TEXT_SHADOW, L"%ls", expText);
		DrawFormatString(expTextX, EXP_BOX_Y + 8, COLOR_TEXT, L"%ls", expText);
		DrawFormatString(
			EXP_BOX_X + EXP_BOX_W - 88, EXP_BOX_Y + EXP_BOX_H + 6,
			COLOR_TEXT, L"[M] MAP");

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

		// 3-1. スキルアイコン（左側）
		const int skillCenterX = screenCenterX + SKILL_ICON_OFFSET_X;
		const int skillCenterY = BOTTOM_ICON_CENTER_Y;
		const int skillIconHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_SKILL_ICON");
		const bool isSkillReady = (state.skillCooldownTimer <= 0.0f);
		const float skillRatio = (state.skillMaxCooldown > 0.0f)
			? (1.0f - (state.skillCooldownTimer / state.skillMaxCooldown))
			: 1.0f;
		const float clampedSkillRatio = (std::max)(0.0f, (std::min)(1.0f, skillRatio));

		if (skillIconHandle != -1)
		{
			if (!isSkillReady)
			{
				SetDrawBright(110, 110, 120);
			}
			DrawRotaGraph(skillCenterX, skillCenterY, 0.85, 0.0, skillIconHandle, TRUE);
			SetDrawBright(255, 255, 255);
		}
		else
		{
			DrawCircle(skillCenterX, skillCenterY, 36, isSkillReady ? COLOR_SKILL : COLOR_DISABLED, FALSE, 2);
		}

		if (!isSkillReady)
		{
			DrawCircle(skillCenterX, skillCenterY, 37, COLOR_DISABLED, FALSE, 2);
			DrawFormatString(
				skillCenterX - 14, skillCenterY - 8, COLOR_TEXT,
				L"%.1f", state.skillCooldownTimer);
			const int barW = 54;
			DrawBox(skillCenterX - (barW / 2), skillCenterY + 20, skillCenterX + (barW / 2), skillCenterY + 25, COLOR_BG, TRUE);
			DrawBox(
				skillCenterX - (barW / 2), skillCenterY + 20,
				skillCenterX - (barW / 2) + static_cast<int>(barW * clampedSkillRatio), skillCenterY + 25,
				COLOR_SKILL, TRUE);
		}
		const wchar_t* skillKeyText = isUsingGamepad ? L"LT+Y" : L"E";
		DrawFormatString(skillCenterX - (isUsingGamepad ? 14 : 4), skillCenterY + 42, COLOR_TEXT, L"%ls", skillKeyText);

		// 3-2. アーツアイコン（右側・大きめ）
		const int artsCenterX = screenCenterX + ARTS_ICON_OFFSET_X;
		const int artsCenterY = BOTTOM_ICON_CENTER_Y;
		const int artsIconHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_ARTS_ICON");
		const float artsRatio = (state.maxArtsGauge > 0.0f)
			? (state.artsGauge / state.maxArtsGauge)
			: 0.0f;
		const float clampedArtsRatio = (std::max)(0.0f, (std::min)(1.0f, artsRatio));
		const bool isArtsReady = (state.artsGauge >= state.maxArtsGauge);

		if (artsIconHandle != -1)
		{
			if (!isArtsReady)
			{
				SetDrawBright(110, 115, 130);
			}
			DrawRotaGraph(artsCenterX, artsCenterY, 0.90, 0.0, artsIconHandle, TRUE);
			SetDrawBright(255, 255, 255);

			if (isArtsReady)
			{
				SetDrawBlendMode(DX_BLENDMODE_ADD, 130);
				DrawCircle(artsCenterX, artsCenterY, 50, COLOR_SKILL, FALSE, 3);
				DrawCircle(artsCenterX, artsCenterY, 53, 0xaaddff, FALSE, 1);
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			}
		}
		else
		{
			DrawCircle(artsCenterX, artsCenterY, 48, isArtsReady ? COLOR_GOLD : COLOR_ARTS, FALSE, 2);
		}

		if (!isArtsReady)
		{
			DrawFormatString(
				artsCenterX - 16, artsCenterY - 8, COLOR_TEXT,
				L"%d%%", static_cast<int>(clampedArtsRatio * 100.0f));
			const int barW = 64;
			DrawBox(artsCenterX - (barW / 2), artsCenterY + 24, artsCenterX + (barW / 2), artsCenterY + 29, COLOR_BG, TRUE);
			DrawBox(
				artsCenterX - (barW / 2), artsCenterY + 24,
				artsCenterX - (barW / 2) + static_cast<int>(barW * clampedArtsRatio), artsCenterY + 29,
				COLOR_ARTS, TRUE);
		}
		const wchar_t* artsKeyText = isUsingGamepad ? L"RT+Y" : L"R";
		DrawFormatString(artsCenterX - (isUsingGamepad ? 14 : 4), artsCenterY + 52, isArtsReady ? COLOR_GOLD : COLOR_TEXT, L"%ls", artsKeyText);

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

	/// @brief 攻撃を受けた雑魚敵の頭上にHPバーを描画する
	void DrawNormalEnemyHpBars(EcsRegistry& registry, float deltaTime)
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

	/// @brief 交戦中の中ボスのHPバーを画面下部にナイトレイン風で描画する
	void DrawMiniBossHpBar(
		EcsRegistry& registry, float deltaTime,
		int frameHandle, const int gaugeHandles[3])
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

	void DrawShadowText(int x, int y, const wchar_t* text, unsigned int color)
	{
		DrawString(x + 1, y + 1, text, COLOR_TEXT_SHADOW);
		DrawString(x, y, text, color);
	}

	void DrawBlessingUi(EcsRegistry& registry)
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
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 220);
		DrawBox(MENU_X, MENU_Y, MENU_X + MENU_WIDTH, MENU_Y + MENU_HEIGHT, COLOR_BG, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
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

	/// @brief ワールド座標(X, Z)を全体マップ上のスクリーン座標に変換する
	void WorldToMapPos(
		const VECTOR& worldPos,
		int mapCenterX, int mapCenterY, int mapHalfSize, float worldHalfExtent,
		int& outX, int& outY)
	{
		const float normX = (std::max)(-1.0f, (std::min)(1.0f, worldPos.x / worldHalfExtent));
		const float normZ = (std::max)(-1.0f, (std::min)(1.0f, worldPos.z / worldHalfExtent));
		outX = mapCenterX + static_cast<int>(normX * static_cast<float>(mapHalfSize));
		outY = mapCenterY - static_cast<int>(normZ * static_cast<float>(mapHalfSize));
	}

	/// @brief 全体マップ（Mキーで開閉）を描画する
	void DrawFullMap(EcsRegistry& registry)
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

	/// @brief 中ボス撃破報酬「潜在する力（3択武器選択）」UIを描画する
	void DrawRewardUi(EcsRegistry& registry)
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

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 175);
		DrawBox(LIST_X, LIST_Y - 46, LIST_X + ITEM_W, LIST_Y - 8, 0x151b26, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		DrawBox(LIST_X, LIST_Y - 46, LIST_X + ITEM_W, LIST_Y - 8, COLOR_MENU_FRAME, FALSE);
		DrawShadowText(LIST_X + 16, LIST_Y - 35, L"潜在する力（1つ選択して入手）", COLOR_GOLD);

		for (int i = 0; i < RewardDropComponent::CHOICE_COUNT; ++i)
		{
			const int iy = LIST_Y + i * (ITEM_H + ITEM_GAP);
			const bool isSelected = (i == state.rewardMenuIndex);
			const int weaponId = reward.candidateWeaponIds[i];

			SetDrawBlendMode(DX_BLENDMODE_ALPHA, isSelected ? 220 : 170);
			DrawBox(LIST_X, iy, LIST_X + ITEM_W, iy + ITEM_H, isSelected ? 0x1e2838 : 0x121720, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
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

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 210);
		DrawBox(DETAIL_X, DETAIL_Y, DETAIL_X + DETAIL_W, DETAIL_Y + DETAIL_H, 0x121822, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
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

	/// @brief Tab装備インベントリ（右手3＋左手3スロット）UIを描画する
	void DrawInventoryUi(EcsRegistry& registry)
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

		constexpr int PANEL_W = 680;
		constexpr int PANEL_H = 380;
		constexpr int PANEL_X = (Application::SCREEN_SIZE_X - PANEL_W) / 2;
		constexpr int PANEL_Y = (Application::SCREEN_SIZE_Y - PANEL_H) / 2;

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 165);
		DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, COLOR_TEXT_SHADOW, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 225);
		DrawBox(PANEL_X, PANEL_Y, PANEL_X + PANEL_W, PANEL_Y + PANEL_H, 0x111722, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		DrawBox(PANEL_X, PANEL_Y, PANEL_X + PANEL_W, PANEL_Y + PANEL_H, COLOR_MENU_FRAME, FALSE);

		DrawShadowText(PANEL_X + 28, PANEL_Y + 20, L"装備インベントリ（右手3枠 / 左手3枠）", COLOR_GOLD);

		constexpr int SLOT_SIZE = 88;
		constexpr int SLOT_GAP = 16;
		constexpr int GRID_X = PANEL_X + 110;
		constexpr int GRID_Y = PANEL_Y + 76;

		for (int row = 0; row < 2; ++row)
		{
			const int sy = GRID_Y + row * (SLOT_SIZE + 26);
			DrawShadowText(
				PANEL_X + 28, sy + 34,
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

				DrawBox(sx, sy, sx + SLOT_SIZE, sy + SLOT_SIZE, 0x18202c, TRUE);
				const int iconHandle = GetWeaponIconHandle(weaponId);
				if (iconHandle != -1)
				{
					DrawExtendGraph(sx + 6, sy + 6, sx + SLOT_SIZE - 6, sy + SLOT_SIZE - 6, iconHandle, TRUE);
				}

				unsigned int borderColor = COLOR_MENU_FRAME;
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

		// 右側の詳細表示
		const int cursorWeaponId = (state.inventoryCursorRow == 0)
			? inventory.rightSlots[state.inventoryCursorCol].weaponId
			: inventory.leftSlots[state.inventoryCursorCol].weaponId;
		const auto* cursorWeapon = FindWeaponMasterById(registry, cursorWeaponId);

		constexpr int INFO_X = GRID_X + 3 * (SLOT_SIZE + SLOT_GAP) + 22;
		constexpr int INFO_Y = GRID_Y;
		DrawShadowText(INFO_X, INFO_Y, GetWeaponDisplayName(cursorWeaponId), COLOR_GOLD);
		if (cursorWeapon != nullptr)
		{
			DrawShadowText(INFO_X, INFO_Y + 30, GetWeaponTypeDisplayName(cursorWeapon->weaponType), COLOR_TEXT);
			wchar_t buf[64]{};
			swprintf_s(buf, L"攻撃倍率: x%.2f", cursorWeapon->attackMultiplier);
			DrawShadowText(INFO_X, INFO_Y + 64, buf, COLOR_TEXT);
			swprintf_s(buf, L"消費スタミナ: %.0f", cursorWeapon->staminaCost);
			DrawShadowText(INFO_X, INFO_Y + 92, buf, COLOR_TEXT);
		}
		else
		{
			DrawShadowText(INFO_X, INFO_Y + 30, L"空きスロット", COLOR_DISABLED);
		}

		const wchar_t* invGuide = isUsingGamepad
			? L"[十字] 移動  [A] 選択/入替(2回で装備)  [B/Start] 閉じる"
			: L"[WASD] 移動  [F/Enter] 選択/入替(2回で装備)  [Tab/Esc] 閉じる";
		DrawShadowText(PANEL_X + 28, PANEL_Y + PANEL_H - 36, invGuide, COLOR_TEXT);
	}

	/// @brief Escキーによるタイトル画面戻り確認UIを描画する
	void DrawTitleConfirmUi(EcsRegistry& registry)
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

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 175);
		DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, COLOR_TEXT_SHADOW, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 230);
		DrawBox(MODAL_X, MODAL_Y, MODAL_X + MODAL_W, MODAL_Y + MODAL_H, 0x111722, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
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
