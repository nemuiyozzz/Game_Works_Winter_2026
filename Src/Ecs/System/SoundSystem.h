#pragma once

#include <array>
#include <vector>
#include <mutex>
#include <DxLib.h>
#include "ISystem.h"
#include "../EcsRegistry.h"
#include "../Component/SoundComponent.h"

/// @brief サウンドリソースの管理と再生、3D音量計算を一括で行うシステム
class SoundSystem : public ISystem
{
public:

	/// @brief コンストラクタ 
	SoundSystem(void);

	/// @brief デストラクタ 
	~SoundSystem(void) override;

	/// @brief 各エンティティの再生リクエスト処理と3Dサウンドの更新
	/// @param registry ECSデータベース
	void Update(EcsRegistry& registry) override;

	/// @brief サウンドリソースの登録
	void AddSound(SOUND_TYPE type, SOUND_ID id, int dxHandle);

	/// @brief 指定BGMを再生する（他のBGMは停止し、同じBGM再生中なら継続）
	void PlayBGM(SOUND_ID id);

	/// @brief 指定SEを単発再生する
	void PlaySE(SOUND_ID id);

	/// @brief 指定サウンドの停止
	void Stop(SOUND_ID id);

	/// @brief 全BGMの停止
	void StopAllBGM(void);

	/// @brief BGMマスターボリュームの設定 
	void SetMasterVolumeBGM(int volume);

	/// @brief SEマスターボリュームの設定 
	void SetMasterVolumeSE(int volume);

	/// @brief BGMの一時ミュート設定（アーツ中など演出用にBGMを切る）
	void SetBgmMuted(bool isMuted);

	/// @brief サウンドが再生中か確認
	bool IsPlaying(SOUND_ID id);

private:

	/// @brief システム内部で保持するサウンドデータ構造体
	struct SoundData
	{
		SOUND_ID id;
		int handle;
		SOUND_TYPE type;
		int playMode;
		bool is3D;
		VECTOR playPos;
		float radius;
		int priority;
		float lastPlayedTime;
	};

	// 定数群
	static constexpr int MAX_PERCENT = 100;
	static constexpr int DX_MAX_VOLUME = 255;
	static constexpr int DEFAULT_BGM_VOLUME = 40; // SEが埋もれないようBGMは控えめにする
	static constexpr int DEFAULT_SE_VOLUME = 95;
	static constexpr int MAX_CONCURRENT_SE = 6;   // 同時に鳴らすSEの最大数
	static constexpr float MIN_RETRIGGER_INTERVAL = 0.08f; // 同一SEの連続重複防止秒数
	static constexpr float STAGGER_BGM_DUCK_DURATION = 1.50f; // 体勢崩し時のBGMダッキング秒数
	static constexpr float STAGGER_BGM_DUCK_RATIO = 0.35f;    // 体勢崩し時のBGM音量倍率
	static constexpr float STAGGER_PITCH_RATIO = 0.85f;       // 体勢崩しSEの再生周波数倍率（低音化・余韻延長）
	static constexpr float STAGGER_ECHO_DELAY_1 = 0.22f;      // 1回目残響エコーの遅延秒数
	static constexpr float STAGGER_ECHO_DELAY_2 = 0.48f;      // 2回目残響エコーの遅延秒数
	static constexpr int STAGGER_ECHO_VOLUME_1 = 45;          // 1回目残響エコーの音量（%）
	static constexpr int STAGGER_ECHO_VOLUME_2 = 22;          // 2回目残響エコーの音量（%）
	static constexpr int EXP_GAIN_REPEAT_COUNT = 3;           // 初回以降の追加再生回数（計4回）
	static constexpr float EXP_GAIN_REPEAT_INTERVAL = 0.09f;  // 経験値SEの連打間隔（秒）
	static constexpr std::array<float, EXP_GAIN_REPEAT_COUNT> EXP_GAIN_PITCH_RATIOS = { 1.12f, 1.25f, 1.38f };
	static constexpr float RESULT_SE_PITCH_RATIO = 0.80f;      // 勝利・敗北SEの再生周波数倍率
	static constexpr float RESULT_ECHO_DELAY_1 = 0.40f;        // リザルトSE 1回目残響の遅延秒数
	static constexpr float RESULT_ECHO_DELAY_2 = 0.85f;        // リザルトSE 2回目残響の遅延秒数
	static constexpr int RESULT_ECHO_VOLUME_1 = 45;            // リザルトSE 1回目残響の音量（%）
	static constexpr int RESULT_ECHO_VOLUME_2 = 22;            // リザルトSE 2回目残響の音量（%）

	// 管理変数
	std::vector<SoundData> sounds_;
	int masterVolumeBGM_;
	int masterVolumeSE_;
	bool isBgmMuted_ = false;
	float bgmDuckTimer_ = 0.0f; // 一時的にBGMを抑える残り時間（秒）
	int staggerBaseFreq_ = -1;     // 体勢崩しSEの元サンプリング周波数
	int staggerEchoHandle1_ = -1;  // 体勢崩しSE残響用複製ハンドル1
	int staggerEchoHandle2_ = -1;  // 体勢崩しSE残響用複製ハンドル2
	float staggerEchoTimer1_ = 0.0f; // 1回目残響までの残り時間
	float staggerEchoTimer2_ = 0.0f; // 2回目残響までの残り時間
	std::array<int, EXP_GAIN_REPEAT_COUNT> expGainEchoHandles_ = { -1, -1, -1 }; // 経験値SE連打用複製ハンドル
	int expGainRepeatRemaining_ = 0;  // 経験値SEの残り連打回数
	float expGainRepeatTimer_ = 0.0f; // 次回連打までの残り時間（秒）
	int victoryEchoHandle1_ = -1;     // 勝利SE残響用複製ハンドル1
	int victoryEchoHandle2_ = -1;     // 勝利SE残響用複製ハンドル2
	int defeatEchoHandle1_ = -1;      // 敗北SE残響用複製ハンドル1
	int defeatEchoHandle2_ = -1;      // 敗北SE残響用複製ハンドル2
	int activeResultEchoHandle1_ = -1; // 再生予約中のリザルト残響ハンドル1
	int activeResultEchoHandle2_ = -1; // 再生予約中のリザルト残響ハンドル2
	float resultEchoTimer1_ = 0.0f;    // リザルト1回目残響までの残り時間
	float resultEchoTimer2_ = 0.0f;    // リザルト2回目残響までの残り時間
	std::recursive_mutex soundMutex_;

	// 内部処理用ヘルパー
	int ToDxVolume(int percent) const;
	void ApplyMasterVolumes(void);
	int GetSoundPriority(SOUND_ID id) const;
	bool TryAcquireSeSlot(int priority, float currentTime, SoundData& targetSound);

};

