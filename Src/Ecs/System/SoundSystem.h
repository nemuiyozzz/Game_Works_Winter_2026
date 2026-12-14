#pragma once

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
	static constexpr int DEFAULT_BGM_VOLUME = 32; // SEが埋もれないようBGMは控えめにする
	static constexpr int DEFAULT_SE_VOLUME = 95;
	static constexpr int MAX_CONCURRENT_SE = 6;   // 同時に鳴らすSEの最大数
	static constexpr float MIN_RETRIGGER_INTERVAL = 0.08f; // 同一SEの連続重複防止秒数

	// 管理変数
	std::vector<SoundData> sounds_;
	int masterVolumeBGM_;
	int masterVolumeSE_;
	bool isBgmMuted_ = false;
	std::recursive_mutex soundMutex_;

	// 内部処理用ヘルパー
	int ToDxVolume(int percent) const;
	void ApplyMasterVolumes(void);
	int GetSoundPriority(SOUND_ID id) const;
	bool TryAcquireSeSlot(int priority, float currentTime, SoundData& targetSound);

};

