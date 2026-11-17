#include "../../../Pch.h"
#include "WeaponDataLoader.h"
#include <fstream>
#include <sstream>
#include <cstring>

namespace
{
	void CopyWStringToBuffer(const std::wstring& src, wchar_t* dst, size_t dstCount)
	{
		if (dst == nullptr || dstCount == 0) { return; }
		std::wmemset(dst, L'\0', dstCount);
		wcsncpy_s(dst, dstCount, src.c_str(), _TRUNCATE);
	}
}

bool WeaponDataLoader::ConvertCsvToBinary(
	const std::wstring& csvFilePath,
	const std::wstring& binaryFilePath)
{
	std::wifstream csvFile(csvFilePath);
	if (!csvFile.is_open())
	{
		return false;
	}

	std::vector<WeaponBinaryData> weapons;
	std::wstring line;
	bool isHeader = true;

	while (std::getline(csvFile, line))
	{
		if (!line.empty() && line.back() == L'\r')
		{
			line.pop_back();
		}
		if (line.empty())
		{
			continue;
		}
		if (isHeader)
		{
			isHeader = false;
			continue;
		}

		std::wstringstream ss(line);
		std::wstring cell;
		std::vector<std::wstring> cells;
		while (std::getline(ss, cell, L','))
		{
			cells.push_back(cell);
		}

		if (cells.size() < 8)
		{
			continue;
		}

		WeaponBinaryData data{};
		data.id = std::stoi(cells[0]);
		CopyWStringToBuffer(cells[1], data.name, 64);
		CopyWStringToBuffer(cells[2], data.modelResourceKey, 64);
		data.weaponType = std::stoi(cells[3]);
		data.attackMultiplier = std::stof(cells[4]);
		data.staminaCost = std::stof(cells[5]);
		data.colliderRadius = std::stof(cells[6]);
		data.colliderLength = std::stof(cells[7]);

		weapons.push_back(data);
	}

	std::ofstream binFile(binaryFilePath, std::ios::binary | std::ios::trunc);
	if (!binFile.is_open())
	{
		return false;
	}

	uint32_t count = static_cast<uint32_t>(weapons.size());
	binFile.write(reinterpret_cast<const char*>(&count), sizeof(count));
	if (count > 0)
	{
		binFile.write(
			reinterpret_cast<const char*>(weapons.data()),
			sizeof(WeaponBinaryData) * count);
	}

	return true;
}

bool WeaponDataLoader::LoadFromBinary(
	const std::wstring& binaryFilePath,
	LoadedWeaponData& outData)
{
	outData.weapons.clear();
	outData.idToIndexMap.clear();

	std::ifstream binFile(binaryFilePath, std::ios::binary);
	if (!binFile.is_open())
	{
		return false;
	}

	uint32_t count = 0;
	binFile.read(reinterpret_cast<char*>(&count), sizeof(count));
	if (count > 0)
	{
		outData.weapons.resize(count);
		binFile.read(
			reinterpret_cast<char*>(outData.weapons.data()),
			sizeof(WeaponBinaryData) * count);

		for (size_t i = 0; i < outData.weapons.size(); ++i)
		{
			outData.idToIndexMap[outData.weapons[i].id] = i;
		}
	}

	return true;
}
