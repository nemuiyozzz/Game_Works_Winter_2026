#pragma once

#include "ISystem.h"

class CameraCullingSystem : public ISystem
{
public:

	/// @brief コンストラクタ 
	CameraCullingSystem(void) = default;

	/// @brief デストラクタ 
	~CameraCullingSystem(void) override = default;

	/// @brief 更新処理
	/// @param registry データベース
	void Update(EcsRegistry& registry) override;
};

