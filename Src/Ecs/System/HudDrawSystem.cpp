#include "../../Pch.h"
#include "HudDrawSystem.h"
#include "../Component/PlayerInputComponent.h"
#include "../Component/StatusComponent.h"
#include "../Component/PlayerStateComponent.h"
#include "../Component/EnemyComponent.h"
#include "../Component/TransformComponent.h"
#include "../../Application.h"
#include "../../Engine/System/Resource/ResourceManager.h"
#include "../../Engine/System/Time/TimeManager.h"
#include <algorithm>

namespace
{
	// プレイヤーHUD描画用の定数（HudGaugeFrame.png / HudHpBar.png の 520x18 に合わせた配置）
	constexpr int BAR_BASE_X = 50;        // バーの左上基準X座標
	constexpr int HP_BAR_Y = 50;          // HPバーのY座標
	constexpr int STAMINA_BAR_Y = 74;     // スタミナバーのY座標
	constexpr int GAUGE_TEX_WIDTH = 520;  // ゲージ画像の全体幅
	constexpr int GAUGE_TEX_HEIGHT = 18;  // ゲージ画像の高さ
	constexpr int INNER_MARGIN_X = 22;    // フレーム左右の尖った部分の内側余白
	constexpr int INNER_MARGIN_Y = 3;     // フレーム上下の枠線の太さ
	constexpr int INNER_MAX_WIDTH = GAUGE_TEX_WIDTH - (INNER_MARGIN_X * 2);

	// 雑魚敵 頭上HPバー用の定数
	constexpr float ENEMY_HEAD_OFFSET_Y = 130.0f; // 敵の足元から頭上バーまでのYオフセット
	constexpr int ENEMY_BAR_WIDTH = 96;           // 頭上バーの横幅
	constexpr int ENEMY_BAR_HEIGHT = 7;           // 頭上バーの高さ
	constexpr int ENEMY_BAR_BORDER = 1;           // 頭上バーの外枠の太さ

	// 中ボス 画面下部HPバー用の定数（ナイトレイン風の横長配置）
	constexpr int BOSS_BAR_WIDTH = 960;
	constexpr int BOSS_BAR_HEIGHT = 18;
	constexpr int BOSS_BAR_X = (Application::SCREEN_SIZE_X - BOSS_BAR_WIDTH) / 2;
	constexpr int BOSS_BAR_Y = Application::SCREEN_SIZE_Y - 92;
	constexpr int BOSS_NAME_OFFSET_X = INNER_MARGIN_X;
	constexpr int BOSS_NAME_OFFSET_Y = -24;
	constexpr const wchar_t* MINI_BOSS_DISPLAY_NAME = L"中ボス";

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
	constexpr unsigned int COLOR_DISABLED = 0x777777;    // 選択不可（経験値不足）色
	constexpr unsigned int COLOR_MENU_FRAME = 0x8a7950;  // メニュー枠線色

	// 祝福ガイド・レベルアップメニュー関連定数
	constexpr int PLAYER_LEVEL_TEXT_Y = HP_BAR_Y - 24;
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

	/// @brief プレイヤー自身のHP・スタミナHUDを描画する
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

		// 0. レベルと経験値表示
		DrawFormatString(
			BAR_BASE_X + INNER_MARGIN_X + 1, PLAYER_LEVEL_TEXT_Y + 1,
			COLOR_TEXT_SHADOW, L"Lv.%d   EXP %d / %d",
			status.level, status.currentExperience, status.nextLevelExperience);
		DrawFormatString(
			BAR_BASE_X + INNER_MARGIN_X, PLAYER_LEVEL_TEXT_Y,
			COLOR_GOLD, L"Lv.%d   EXP %d / %d",
			status.level, status.currentExperience, status.nextLevelExperience);

		// 1. HPバーの描画
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
		DrawBox(
			BAR_BASE_X + INNER_MARGIN_X, HP_BAR_Y + INNER_MARGIN_Y,
			BAR_BASE_X + GAUGE_TEX_WIDTH - INNER_MARGIN_X, HP_BAR_Y + GAUGE_TEX_HEIGHT - INNER_MARGIN_Y,
			COLOR_BG, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

		if (gaugeHandles[0] != -1 && gaugeHandles[1] != -1)
		{
			int delayedWidth = static_cast<int>(GAUGE_TEX_WIDTH * status.delayedHpRatio);
			if (delayedWidth > 0)
			{
				DrawRectGraph(BAR_BASE_X, HP_BAR_Y, 0, 0, delayedWidth, GAUGE_TEX_HEIGHT, gaugeHandles[1], TRUE, FALSE);
			}

			int currentWidth = static_cast<int>(GAUGE_TEX_WIDTH * hpRatio);
			if (currentWidth > 0)
			{
				DrawRectGraph(BAR_BASE_X, HP_BAR_Y, 0, 0, currentWidth, GAUGE_TEX_HEIGHT, gaugeHandles[0], TRUE, FALSE);
			}
		}
		else
		{
			int currentHpWidth = static_cast<int>(INNER_MAX_WIDTH * hpRatio);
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
			DrawGraph(BAR_BASE_X, HP_BAR_Y, frameHandle, TRUE);
		}

		// 2. スタミナバーの描画（同じフレーム＋分割画像3段目を使用）
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
		DrawBox(
			BAR_BASE_X + INNER_MARGIN_X, STAMINA_BAR_Y + INNER_MARGIN_Y,
			BAR_BASE_X + GAUGE_TEX_WIDTH - INNER_MARGIN_X, STAMINA_BAR_Y + GAUGE_TEX_HEIGHT - INNER_MARGIN_Y,
			COLOR_BG, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

		if (gaugeHandles[2] != -1)
		{
			int currentStaminaWidth = static_cast<int>(GAUGE_TEX_WIDTH * staminaRatio);
			if (currentStaminaWidth > 0)
			{
				DrawRectGraph(BAR_BASE_X, STAMINA_BAR_Y, 0, 0, currentStaminaWidth, GAUGE_TEX_HEIGHT, gaugeHandles[2], TRUE, FALSE);
			}
		}
		else
		{
			int currentStaminaWidth = static_cast<int>(INNER_MAX_WIDTH * staminaRatio);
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
			DrawGraph(BAR_BASE_X, STAMINA_BAR_Y, frameHandle, TRUE);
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
			if (enemyComp.enemyType != EnemyComponent::ENEMY_TYPE::MINI_BOSS)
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
			const int nameX = BOSS_BAR_X + BOSS_NAME_OFFSET_X;
			const int nameY = BOSS_BAR_Y + BOSS_NAME_OFFSET_Y;
			DrawString(nameX + 1, nameY + 1, MINI_BOSS_DISPLAY_NAME, COLOR_TEXT_SHADOW);
			DrawString(nameX, nameY, MINI_BOSS_DISPLAY_NAME, COLOR_TEXT);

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

		if (state.levelUpNoticeTimer > 0.0f)
		{
			DrawShadowText(NOTICE_X, NOTICE_Y, L"LEVEL UP!", COLOR_GOLD);
		}

		// 祝福接触中のガイド表示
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

			DrawShadowText(
				PROMPT_X + 36, PROMPT_Y + 12,
				L"[F / Y] 祝福に触れる（レベルアップ）", COLOR_TEXT);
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

		DrawShadowText(
			MENU_X + 24, MENU_Y + MENU_HEIGHT - 26,
			L"[W/S / 十字] 選択   [F/Enter / A] 決定   [Esc / B] 閉じる", COLOR_TEXT);
	}
}

void HudDrawSystem::Update(EcsRegistry& registry)
{
	const float deltaTime = TimeManager::GetInstance().GetDeltaTime();

	const int frameHandle = ResourceManager::GetInstance().GetHandleId(L"IMAGE_HUD_FRAME");
	Resource hpBarRes = ResourceManager::GetInstance().Load(L"IMAGES_HUD_HP_BAR");
	int gaugeHandles[3]{ -1, -1, -1 };
	hpBarRes.CopyHandle(gaugeHandles);

	DrawPlayerHud(registry, deltaTime, frameHandle, gaugeHandles);
	DrawNormalEnemyHpBars(registry, deltaTime);
	DrawMiniBossHpBar(registry, deltaTime, frameHandle, gaugeHandles);
	DrawBlessingUi(registry);
}
