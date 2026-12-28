#pragma once

#include <cstdint>
#include <string>

/// @brief ゲーム全体の設定を管理・保存するクラス
class ConfigManager
{
public:
	
	/// @brief 保存するデータの構造体
	struct ConfigData
	{
		uint32_t magic = 0u;		// ファイル種別識別子
		uint32_t version = 0u;		// バージョン番号
		int bgmVolume = 0;			// BGM音量
		int seVolume = 0;			// SE音量
		bool isFullScreen = false;	// フルスクリーンを使用するかどうか
	};

	/// @brief シングルトンインスタンスの生成 
	static void CreateInstance(void);

	/// @brief シングルトンインスタンスの取得
	/// @return ConfigManagerの参照
	static ConfigManager& GetInstance(void);

	/// @brief シングルトンインスタンスの破棄 
	static void DestroyInstance(void);

	/// @brief 設定ファイルの読み込み 
	void Load(void);

	/// @brief 現在の設定を保存する 
	void Save(void) const;

	/// @brief 設定地を全て初期化する
	void ResetToDefault(void);

	/// @brief BGM音量を取得する
	/// @return 現在のBGM音量
	int GetBgmVolume(void) const { return data_.bgmVolume; }

	/// @brief BGM音量を設定する
	/// @param volume 設定するBGM音量
	void SetBgmVolume(int volume);

	/// @brief SE音量を取得する
	/// @return 現在のSE音量
	int GetSeVolume(void) const { return data_.seVolume; }

	/// @brief SE音量を設定する
	/// @param volume 設定するSE音量
	void SetSeVolume(int volume);

	/// @brief フルスクリーン設定を取得する
	/// @return フルスクリーン設定なら true、ウィンドウモードなら false
	bool GetIsFullscreen(void) const { return data_.isFullScreen; }

	/// @brief フルスクリーン設定を変更する
	/// @param isFullscreen フルスクリーンにするなら true、ウィンドウモードなら false
	void SetIsFullscreen(bool isFullscreen);

private:

	// シングルトンインスタンス
	static ConfigManager* instance_;

	// 設定データ
	ConfigData data_;

	// 保存先ファイルパス
	std::wstring configFilepath_;

	/// @brief コンストラクタ 
	ConfigManager(void);

	/// @brief デストラクタ 
	~ConfigManager(void) = default;

	/// @brief 音量を 0～100 の範囲へ収める
	/// @param volume 収める対象の音量値
	/// @return 0～100 の範囲に収められた音量値
	int ClampVolume(int volume) const;

	/// @brief コピーコンストラクタの禁止
	/// @param other コピー元
	ConfigManager(const ConfigManager&) = delete;

	/// @brief コピー代入演算子の禁止
	/// @param  other 代入元
	/// @return 自身の参照
	ConfigManager& operator=(const ConfigManager&) = delete;

	/// @brief ムーブコンストラクタを禁止する
	/// @param other ムーブ元
	ConfigManager(ConfigManager&&) = delete;

	/// @brief ムーブ代入演算子を禁止する
	/// @param other ムーブ代入元
	/// @return 自身の参照
	ConfigManager& operator=(ConfigManager&&) = delete;
};