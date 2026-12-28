#include "../../../Pch.h"
#include "ConfigManager.h"

namespace
{
	// ファイル識別用の定数
	constexpr uint32_t CONFIG_MAGIC = 0x31474643u;
	constexpr uint32_t CONFIG_VERSION = 1u;

	// 音量の範囲・初期値
	constexpr int MIN_VOLUME = 0;
	constexpr int MAX_VOLUME = 100;
	constexpr int DEFAULT_BGM_VOLUME = 80;
	constexpr int DEFAULT_SE_VOLUME = 80;
	constexpr bool DEFAULT_FULLSCREEN = false;
}

ConfigManager* ConfigManager::instance_ = nullptr;

void ConfigManager::CreateInstance(void)
{
	if (instance_ == nullptr)
	{
		instance_ = new ConfigManager();
	}
}

ConfigManager& ConfigManager::GetInstance(void)
{
	return *instance_;
}

void ConfigManager::DestroyInstance(void)
{
	if (instance_ != nullptr)
	{
		delete instance_;
		instance_ = nullptr;
	}
}

ConfigManager::ConfigManager(void)
	: configFilepath_(L"Data/Config/Config.bin")
{
	ResetToDefault();
}

void ConfigManager::ResetToDefault(void)
{
	data_.magic = CONFIG_MAGIC;
	data_.version = CONFIG_VERSION;
	data_.bgmVolume = DEFAULT_BGM_VOLUME;
	data_.seVolume = DEFAULT_SE_VOLUME;
	data_.isFullScreen = DEFAULT_FULLSCREEN;
}

void ConfigManager::Load(void)
{
	std::ifstream file(configFilepath_, std::ios::binary);

	if (!file.is_open())
	{
		ResetToDefault();
		return;
	}

	ConfigData loaded{};
	
	file.read(reinterpret_cast<char*>(&loaded), sizeof(ConfigData));

	if (!file.good() || loaded.magic != CONFIG_MAGIC || loaded.version != CONFIG_VERSION)
	{
		ResetToDefault();
		return;
	}

	data_ = loaded;
	data_.bgmVolume = ClampVolume(data_.bgmVolume);
	data_.seVolume = ClampVolume(data_.seVolume);
}

void ConfigManager::Save(void) const
{
	std::ofstream file(configFilepath_, std::ios::binary | std::ios::trunc);

	if (!file.is_open())
	{
		return;
	}

	file.write(reinterpret_cast<const char*>(&data_), sizeof(ConfigData));
}

void ConfigManager::SetBgmVolume(int volume)
{
	data_.bgmVolume = ClampVolume(volume);
}

void ConfigManager::SetSeVolume(int volume)
{
	data_.seVolume = ClampVolume(volume);
}

void ConfigManager::SetIsFullscreen(bool isFullscreen)
{
	data_.isFullScreen = isFullscreen;
}

int ConfigManager::ClampVolume(int volume) const
{
	return std::clamp(volume, MIN_VOLUME, MAX_VOLUME);
}