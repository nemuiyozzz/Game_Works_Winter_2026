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

	bool WriteBinaryFile(
		const std::wstring& binaryFilePath,
		const std::vector<WeaponDataLoader::WeaponBinaryData>& weapons)
	{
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
				sizeof(WeaponDataLoader::WeaponBinaryData) * count);
		}
		return true;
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

		if (cells.size() < 22)
		{
			continue;
		}

		WeaponBinaryData data{};
		data.id = std::stoi(cells[0]);
		CopyWStringToBuffer(cells[1], data.name, 64);
		CopyWStringToBuffer(cells[2], data.modelResourceKey, 64);
		if (cells[3] == L"OversizedWeapon")
		{
			data.weaponType = static_cast<int>(WEAPON_TYPE::COLOSSAL_WEAPON);
		}
		else if (cells[3] == L"Greatsword")
		{
			data.weaponType = static_cast<int>(WEAPON_TYPE::GREATSWORD);
		}
		else
		{
			data.weaponType = std::stoi(cells[3]);
		}
		data.attackMultiplier = std::stof(cells[4]);
		data.staminaCost = std::stof(cells[5]);
		data.localPosition = VGet(std::stof(cells[6]), std::stof(cells[7]), std::stof(cells[8]));
		data.localRotation = VGet(std::stof(cells[9]), std::stof(cells[10]), std::stof(cells[11]));
		data.localScale = VGet(std::stof(cells[12]), std::stof(cells[13]), std::stof(cells[14]));
		data.colliderStart = VGet(std::stof(cells[15]), std::stof(cells[16]), std::stof(cells[17]));
		data.colliderEnd = VGet(std::stof(cells[18]), std::stof(cells[19]), std::stof(cells[20]));
		data.colliderRadius = std::stof(cells[21]);

		weapons.push_back(data);
	}

	return WriteBinaryFile(binaryFilePath, weapons);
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

bool WeaponDataLoader::SaveToCsvAndBinary(
	const std::wstring& csvFilePath,
	const std::wstring& binaryFilePath,
	const LoadedWeaponData& data)
{
	std::wofstream csvFile(csvFilePath, std::ios::trunc);
	if (!csvFile.is_open())
	{
		return false;
	}

	csvFile << L"ID,Name,ModelResourceKey,WeaponType,AttackMultiplier,StaminaCost,"
		<< L"PosX,PosY,PosZ,RotX,RotY,RotZ,ScaleX,ScaleY,ScaleZ,"
		<< L"ColStartX,ColStartY,ColStartZ,ColEndX,ColEndY,ColEndZ,ColRadius\n";

	for (const auto& w : data.weapons)
	{
		std::wstring typeStr = (w.weaponType == static_cast<int>(WEAPON_TYPE::COLOSSAL_WEAPON))
			? L"OversizedWeapon"
			: L"Greatsword";

		csvFile << w.id << L","
			<< w.name << L","
			<< w.modelResourceKey << L","
			<< typeStr << L","
			<< w.attackMultiplier << L","
			<< w.staminaCost << L","
			<< w.localPosition.x << L"," << w.localPosition.y << L"," << w.localPosition.z << L","
			<< w.localRotation.x << L"," << w.localRotation.y << L"," << w.localRotation.z << L","
			<< w.localScale.x << L"," << w.localScale.y << L"," << w.localScale.z << L","
			<< w.colliderStart.x << L"," << w.colliderStart.y << L"," << w.colliderStart.z << L","
			<< w.colliderEnd.x << L"," << w.colliderEnd.y << L"," << w.colliderEnd.z << L","
			<< w.colliderRadius << L"\n";
	}

	return WriteBinaryFile(binaryFilePath, data.weapons);
}
