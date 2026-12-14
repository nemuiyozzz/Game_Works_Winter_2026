# プロジェクト命名規則（Naming Convention）

`Game_Works_Winter_2026` プロジェクトにおけるソースコード・リソース・データの命名規則まとめです。

---

## 1. ファイル・ディレクトリ名

| 対象 | 規則 | 例 |
| :--- | :--- | :--- |
| C++ ヘッダ / ソース | 先頭大文字のパスカルケース（単語の頭文字を大文字） | `SceneGame.h`, `PlayerControlSystem.cpp` |
| インターフェース | 先頭に `I` ＋ パスカルケース | `ISystem.h`, `IPlayerState.h`, `IEnemyState.h` |
| ECS コンポーネント | 機能名 ＋ `Component` | `TransformComponent.h`, `PlayerStateComponent.h` |
| ECS システム | 機能名 ＋ `System` | `MovementSystem.cpp`, `HudDrawSystem.cpp` |
| ステートクラス | `Player` / `Enemy` ＋ 状態名 ＋ `State` | `PlayerJumpState.cpp`, `PlayerClawAimState.cpp` |
| シーン / ステージ | `Scene` / `Stage` ＋ 名称（パスカルケース） | `SceneTitle.cpp`, `SceneResult.cpp`, `StageBattle.cpp` |
| CSV / バイナリデータ | パスカルケース | `ResourceList.csv`, `WeaponData.csv`, `StageBattle.csv` |
| UI・3D アセットファイル | パスカルケース | `HudHpBar.png`, `ResultVictoryBanner.png`, `Castle.mv1` |

---

## 2. クラス・構造体・列挙型

| 対象 | 規則 | 例 |
| :--- | :--- | :--- |
| `class` / `struct` | 先頭大文字のパスカルケース | `SceneResult`, `PlayerActions`, `WeaponInventoryComponent` |
| `enum class` 名 | 全大文字＋アンダースコア区切り（スネークケース） | `PLAYER_ANIM`, `ENEMY_TYPE`, `AI_STATE`, `RESULT_TYPE`, `TAG` |
| `enum class` の列挙子 | 全大文字＋アンダースコア区切り（スネークケース） | `VICTORY`, `DEFEAT`, `MINI_BOSS`, `SPIRIT_SPRING` |

---

## 3. 関数・メソッド

- **関数 / メソッド名**：先頭大文字のパスカルケース
  - 例：`Initialize`, `Update`, `Draw`, `Release`, `SampleStageGroundY`, `ExecuteCriticalHitDamage`
- **引数なし関数の記述**：`(void)` を明記する
  - 例：`void Initialize(void);`
- **接頭辞の使い分け**：
  - 取得 / 設定：`Get○○` / `Set○○`
  - 状態確認 / 判定：`Is○○` / `Check○○` / `Can○○` / `Has○○`
  - 条件付き実行：`Try○○`（例：`TryConsumeStamina`）
  - 要求 / 実行：`Request○○` / `Execute○○`

---

## 4. 変数・メンバ変数・定数

| 対象 | 規則 | 例 |
| :--- | :--- | :--- |
| `private` / `protected` メンバ変数 | 先頭小文字のキャメルケース ＋ 末尾アンダースコア（`_`） | `ecsRegistry_`, `playerEntity_`, `elapsedTime_`, `bannerHandle_` |
| `struct`（コンポーネント等）の `public` メンバ | 先頭小文字のキャメルケース（末尾 `_` なし） | `currentHp`, `spiritSpringCooldown`, `isInventoryOpen` |
| ローカル変数・引数 | 先頭小文字のキャメルケース | `deltaTime`, `groundY`, `isBossDefeated` |
| `constexpr` 定数 | 全大文字＋アンダースコア区切り（スネークケース） | `SCREEN_SIZE_X`, `SLOT_COUNT_PER_HAND`, `SPIRIT_SPRING_JUMP_VELOCITY_Y` |
| `bool` 変数・フラグ | `is` / `has` / `can` ＋ 先頭大文字のキャメルケース | `isVictory`, `hasPad`, `isPlayRequested` |
| 前フレーム入力の保持フラグ | `prev` ＋ 入力名（先頭小文字のキャメルケース） | `prevTabPressed`, `prevEscPressed`, `prevMapKeyPressed` |

---

## 5. リソースキー（`Data/Csv/ResourceList.csv`）

種別プレフィックス ＋ `_` ＋ 全大文字のスネークケースで統一します。

| 種別 | プレフィックス | 例 |
| :--- | :--- | :--- |
| 3D モデル | `MODEL_` | `MODEL_PLAYER`, `MODEL_CASTLE`, `MODEL_SPIRIT_SPRING` |
| Effekseer エフェクト | `EFFECT_` | `EFFECT_SITE_OF_GRACE`, `EFFECT_SOUL_CHEST`, `EFFECT_SPIRIT_SPRING` |
| 単体画像 | `IMAGE_` | `IMAGE_TITLE`, `IMAGE_HUD_FRAME`, `IMAGE_RESULT_VICTORY` |
| 分割画像（スプライトシート） | `IMAGES_` | `IMAGES_TITLE_FONT`, `IMAGES_HUD_HP_BAR` |
| 効果音 / BGM | `SE_` / `BGM_` | `SE_SWORD_SWING`, `SE_SWORD_HIT`, `BGM_TITLE` |
| シェーダ | `VS_` / `PS_` | `VS_LAMBERT`, `PS_LAMBERT`, `PS_SKY_DOME` |

---

## 6. ヘッダ・コメント記述

- インクルードガードは `#pragma once` を使用する。
- クラス・公開メソッド・構造体には Doxygen 形式コメント（`/// @brief`, `/// @param`, `/// @return`）を記述する。
- 日本語コメントで意図（「なぜその処理・数値なのか」）を補足する。

---

## 7. 関数の配置ルール（`private` メンバ関数 vs 無名 `namespace`）

- **クラス固有の補助関数は、無名 `namespace` ではなくクラスの `private` メンバ関数として `.h` に宣言し、`.cpp` に実装する。**
  - 後からソースを読む人がヘッダ（`.h`）だけを見ても、そのクラスがどんな処理を持っているかを一覧で把握できるようにするため。
- **無名 `namespace`（`namespace { ... }`）は、その `.cpp` 内だけで使う定数（`constexpr`）や局所データ構造の定義に留める。**
