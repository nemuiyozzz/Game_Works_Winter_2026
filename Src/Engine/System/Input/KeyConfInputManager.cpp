#include "../../../Pch.h"
#include "KeyConfInputManager.h"
#include "../../Utility/UtilityMath.h"
#include "../../../Application.h"

KeyConfInputManager* KeyConfInputManager::instance_ = nullptr;

void KeyConfInputManager::CreateInstance(void)
{
	if (instance_ == nullptr)
	{
		instance_ = new KeyConfInputManager();
	}
}

KeyConfInputManager& KeyConfInputManager::GetInstance(void)
{
	if (instance_ == nullptr)
	{
		CreateInstance();
	}
	return *instance_;
}

void KeyConfInputManager::DestroyInstance(void)
{
	delete instance_;
	instance_ = nullptr;
}

KeyConfInputManager::KeyConfInputManager(void)
	: mousePosition_(UtilityMath::VECTOR2_ZERO)
	, inputTable_()
	, currentInputState_()
	, previousInputState_()
	, stickInfo_{}
	, rightStickSensitivity_{}
	, mouseSensitivity_{}
	, mouseWheelVol_(0)
	, usePadNo_(DX_INPUT_PAD1)
	, activeInputDevice_(ACTIVE_INPUT_DEVICE::KEYBOARD_MOUSE)
#ifdef _DEBUG
	, gameViewX_(0.0f)
	, gameViewY_(0.0f)
	, gameViewW_(static_cast<float>(Application::SCREEN_SIZE_X))
	, gameViewH_(static_cast<float>(Application::SCREEN_SIZE_Y))
#endif
{
	InitInputTable();
	LoadInputTable();
	LoadSensitivitySettings();

	for (const auto& pair : inputTable_)
	{
		currentInputState_[pair.first] = false;
		previousInputState_[pair.first] = false;
	}
}

void KeyConfInputManager::InitInputTable(void)
{
	inputTable_.clear();

	inputTable_[L"UP"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_W},
		{INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_STICK_UP)}
	};

	inputTable_[L"DOWN"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_S},
		{INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_STICK_DOWN)}
	};

	inputTable_[L"LEFT"] =
	{
	  {INPUT_TYPE::KEY_BOARD, KEY_INPUT_A},
	  {INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_STICK_LEFT)}
	};

	inputTable_[L"RIGHT"] =
	{
	  {INPUT_TYPE::KEY_BOARD, KEY_INPUT_D},
	  {INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_STICK_RIGHT)}
	};

	inputTable_[L"JUMP"] =
	{
	  {INPUT_TYPE::KEY_BOARD, KEY_INPUT_SPACE},
	  {INPUT_TYPE::JOYPAD, PAD_INPUT_A}
	};

	inputTable_[L"DODGE"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_LSHIFT},
		{INPUT_TYPE::JOYPAD, PAD_INPUT_B}
	};

	inputTable_[L"SPRINT"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_LALT},
		{INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_STICK_PUSH)}
	};

	inputTable_[L"ATTACK_RIGHT"] =
	{
		{INPUT_TYPE::MOUSE, MOUSE_INPUT_LEFT},
		{INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::RIGHT_SHOULDER)}
	};

	inputTable_[L"ATTACK_LEFT"] =
	{
		{INPUT_TYPE::MOUSE, MOUSE_INPUT_RIGHT},
		{INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_SHOULDER)}
	};

	inputTable_[L"SKILL"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_E},
		{INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_TRIGGER), true, INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::BUTTON_Y)}
	};

	inputTable_[L"ARTS"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_R},
		{INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::RIGHT_TRIGGER), true, INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::BUTTON_Y)}
	};

	inputTable_[L"HEAL"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_1},
		{INPUT_TYPE::JOYPAD, PAD_INPUT_C}
	};

	inputTable_[L"OK"] =
	{
	  {INPUT_TYPE::KEY_BOARD, KEY_INPUT_SPACE},
	  {INPUT_TYPE::MOUSE, MOUSE_INPUT_LEFT},
	  {INPUT_TYPE::JOYPAD, PAD_INPUT_A}
	};

	inputTable_[L"CANCEL"] =
	{
	  {INPUT_TYPE::KEY_BOARD, KEY_INPUT_ESCAPE},
	  {INPUT_TYPE::KEY_BOARD, KEY_INPUT_DELETE},
	  {INPUT_TYPE::JOYPAD, PAD_INPUT_B}
	};

	inputTable_[L"DEBUG_GUI"] =
	{
	  {INPUT_TYPE::KEY_BOARD, KEY_INPUT_F1}
	};

	inputTable_[L"DEBUG_COLLIDER"] =
	{
	  {INPUT_TYPE::KEY_BOARD, KEY_INPUT_F3}
	};

	inputTable_[L"DEBUG_COLLIDER_2D"] =
	{
	  {INPUT_TYPE::KEY_BOARD, KEY_INPUT_F4}
	};

	inputTable_[L"PAUSE"] =
	{
	  {INPUT_TYPE::KEY_BOARD, KEY_INPUT_ESCAPE},
	  {INPUT_TYPE::JOYPAD, PAD_INPUT_8}
	};

	inputTable_[L"MAP"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_M},
		{INPUT_TYPE::JOYPAD, PAD_INPUT_7}
	};

	inputTable_[L"LOCK_ON"] =
	{
		{INPUT_TYPE::MOUSE, MOUSE_INPUT_MIDDLE},
		{INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::RIGHT_STICK_PUSH)}
	};

	inputTable_[L"TARGET_CHANGE_LEFT"] =
	{
		{INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_SHOULDER)}
	};

	inputTable_[L"TARGET_CHANGE_RIGHT"] =
	{
		{INPUT_TYPE::XINPUT_ANALOG, static_cast<unsigned int>(XINPUT_ANALOG_ID::RIGHT_SHOULDER)}
	};

	inputTable_[L"CAMERA_UP"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_UP}
	};

	inputTable_[L"CAMERA_DOWN"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_DOWN}
	};

	inputTable_[L"CAMERA_LEFT"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_LEFT}
	};

	inputTable_[L"CAMERA_RIGHT"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_RIGHT}
	};

	inputTable_[L"CAMERA_LOOK"] =
	{
		{ INPUT_TYPE::MOUSE, MOUSE_INPUT_RIGHT }
	};

	inputTable_[L"CAMERA_PAN"] =
	{
		{ INPUT_TYPE::MOUSE, MOUSE_INPUT_MIDDLE }
	};

	inputTable_[L"CAMERA_ASCEND"] =
	{
		{ INPUT_TYPE::KEY_BOARD, KEY_INPUT_E }
	};

	inputTable_[L"CAMERA_DESCEND"] =
	{
		{ INPUT_TYPE::KEY_BOARD, KEY_INPUT_Q }
	};

	inputTable_[L"APPLY_DEBUG"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_BACK},
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_END}
	};

	inputTable_[L"UNAPPLY_DEBUG"] =
	{
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_RSHIFT},
		{INPUT_TYPE::KEY_BOARD, KEY_INPUT_HOME}
	};
}

void KeyConfInputManager::Update(void)
{
	previousInputState_ = currentInputState_;

	// キーボードの生データ
	std::array<char, 256> keyState{};
	GetHitKeyStateAll(keyState.data());

	int mouseState = GetMouseInput();
	int padState = GetJoypadInputState(usePadNo_);

	GetGameMousePoint(&mousePosition_.x_, &mousePosition_.y_);

	mouseWheelVol_ = GetMouseWheelRotVol();

	// XInputの状態
	XINPUT_STATE xInput{};
	const bool hasXInput = (GetJoypadXInputState(usePadNo_, &xInput) == 0);
	if (hasXInput)
	{
		stickInfo_.leftStickX = xInput.ThumbLX;
		stickInfo_.leftStickY = xInput.ThumbLY;
		stickInfo_.rightStickX = xInput.ThumbRX;
		stickInfo_.rightStickY = xInput.ThumbRY;
	}
	else
	{
		stickInfo_.leftStickX = 0;
		stickInfo_.leftStickY = 0;
		stickInfo_.rightStickX = 0;
		stickInfo_.rightStickY = 0;
	}

	UpdateActiveInputDevice(keyState, mouseState, padState, xInput, hasXInput);

	for (const auto& pair : inputTable_)
	{
		const auto& eventName = pair.first;
		bool hit = false;

		if (eventName == L"APPLY_DEBUG" || eventName == L"UNAPPLY_DEBUG")
		{
			hit = true;

			for (const auto& inputInfo : pair.second)
			{
				if (CheckKeyboardInput(inputInfo, keyState) == false)
				{
					hit = false;
					break;
				}
			}
		}
		else
		{
			auto isSinglePressed = [&](INPUT_TYPE type, unsigned int id) -> bool
			{
				InputInfo tmp{ type, id };
				switch (type)
				{
				case INPUT_TYPE::KEY_BOARD:
					return CheckKeyboardInput(tmp, keyState);
				case INPUT_TYPE::MOUSE:
					return (mouseState & id) != 0;
				case INPUT_TYPE::JOYPAD:
					return (padState & id) != 0;
				case INPUT_TYPE::XINPUT_ANALOG:
					return CheckXInputAnalog(tmp, xInput);
				default:
					return false;
				}
			};

			for (const auto& inputInfo : pair.second)
			{
				bool isPressed = isSinglePressed(inputInfo.type, inputInfo.id);
				if (isPressed && inputInfo.hasModifier)
				{
					isPressed = isSinglePressed(inputInfo.modifierType, inputInfo.modifierId);
				}
				if (isPressed)
				{
					hit = true;
					break;
				}
			}
		}
		currentInputState_[eventName] = hit;
	}
}

bool KeyConfInputManager::IsPressed(const std::wstring& _name) const
{
	auto input = currentInputState_.find(_name);

	return (input != currentInputState_.end()) && input->second;
}

bool KeyConfInputManager::IsTriggerUp(const std::wstring& _name) const
{
	auto curInput = currentInputState_.find(_name);
	auto preInput = previousInputState_.find(_name);

	if (curInput == currentInputState_.end())
	{
		return false;
	}

	return !(curInput->second) && preInput->second;
}

bool KeyConfInputManager::IsTriggerDown(const std::wstring& _name) const
{
	auto curInput = currentInputState_.find(_name);
	auto preInput = previousInputState_.find(_name);

	if (curInput == currentInputState_.cend())
	{
		return false;
	}

	return curInput->second && !(preInput->second);
}

Vector2F KeyConfInputManager::GetMouseVelocityAndFixCenter(void)
{
	int centerX = Application::SCREEN_HALF_X;
	int centerY = Application::SCREEN_HALF_Y;

	int currentX = 0; // 現在のマウスX
	int currentY = 0; // 現在のマウスY
	GetMousePoint(&currentX, &currentY);

	float diffX = static_cast<float>(currentX - centerX); // Xの移動量
	float diffY = static_cast<float>(currentY - centerY); // Yの移動量

	if (abs(diffX) <= 1.0f)
	{
		diffX = 0.0f;
	}

	if (abs(diffY) <= 1.0f)
	{
		diffY = 0.0f;
	}

	SetMousePoint(centerX, centerY);

	SetMouseDispFlag(false);

	return Vector2F(diffX, diffY);
}

void KeyConfInputManager::SetMouseSensitivity(const MouseSensitivity& _sensitivity)
{
	mouseSensitivity_ = _sensitivity;
}

void KeyConfInputManager::CalculateNormalizedStick(int _rawX, int _rawY, float _deadZone,
	float& _outNormalX, float& _outNormalY) const
{
	float normalX = static_cast<float>(_rawX) / XINPUT_VAL_MAX;
	float normalY = static_cast<float>(_rawY) / XINPUT_VAL_MAX;
	float length = sqrtf(normalX * normalX + normalY * normalY);

	if (length < _deadZone)
	{
		_outNormalX = 0.0f;
		_outNormalY = 0.0f;
		return;
	}

	float scale = (length - _deadZone) / (1.0f - _deadZone);

	_outNormalX = (normalX / length) * scale;
	_outNormalY = (normalY / length) * scale;
}

void KeyConfInputManager::ApplyRightStickSensitivity(int _rightStickX, int _rightStickY,
	float& _outNormalX, float& _outNormalY) const
{
	float normalX = 0.0f;
	float normalY = 0.0f;
	CalculateNormalizedStick(_rightStickX, _rightStickY, rightStickSensitivity_.deadZone,
		normalX, normalY);

	normalX *= rightStickSensitivity_.x;
	normalY *= rightStickSensitivity_.y;

	normalX = std::fmax(-1.0f, std::fmin(1.0f, normalX));
	normalY = std::fmax(-1.0f, std::fmin(1.0f, normalY));

	if (rightStickSensitivity_.invertX)
	{
		normalX = -normalX;
	}
	if (rightStickSensitivity_.invertY)
	{
		normalY = -normalY;
	}

	_outNormalX = normalX;
	_outNormalY = normalY;
}

bool KeyConfInputManager::CheckKeyboardInput(const InputInfo& _inputInfo,
	const std::array<char, 256>& _keyState) const
{
	if (_keyState[_inputInfo.id] != 0)
	{
		return true;
	}
	return false;
}

bool KeyConfInputManager::CheckXInputAnalog(const InputInfo& _inputInfo,
	const XINPUT_STATE& _xInputState) const
{
	const int TRIGGER_THRESHOLD = 128; // トリガーのしきい値
	const int STICK_THRESHOLD = 16000; // スティックのしきい値

	switch (static_cast<XINPUT_ANALOG_ID>(_inputInfo.id))
	{
	case XINPUT_ANALOG_ID::LEFT_TRIGGER:
	{
		if (_xInputState.LeftTrigger > TRIGGER_THRESHOLD)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::RIGHT_TRIGGER:
	{
		if (_xInputState.RightTrigger > TRIGGER_THRESHOLD)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::LEFT_STICK_UP:
	{
		if (_xInputState.ThumbLY > STICK_THRESHOLD)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::LEFT_STICK_DOWN:
	{
		if (_xInputState.ThumbLY < -STICK_THRESHOLD)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::LEFT_STICK_LEFT:
	{
		if (_xInputState.ThumbLX < -STICK_THRESHOLD)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::LEFT_STICK_RIGHT:
	{
		if (_xInputState.ThumbLX > STICK_THRESHOLD)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::RIGHT_STICK_UP:
	{
		if (_xInputState.ThumbRY > STICK_THRESHOLD)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::RIGHT_STICK_DOWN:
	{
		if (_xInputState.ThumbRY < -STICK_THRESHOLD)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::RIGHT_STICK_LEFT:
	{
		if (_xInputState.ThumbRX < -STICK_THRESHOLD)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::RIGHT_STICK_RIGHT:
	{
		if (_xInputState.ThumbRX > STICK_THRESHOLD)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::LEFT_SHOULDER:
	{
		if (_xInputState.Buttons[XINPUT_BUTTON_LEFT_SHOULDER] != 0)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::RIGHT_SHOULDER:
	{
		if (_xInputState.Buttons[XINPUT_BUTTON_RIGHT_SHOULDER] != 0)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::LEFT_STICK_PUSH:
	{
		if (_xInputState.Buttons[XINPUT_BUTTON_LEFT_THUMB] != 0)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::RIGHT_STICK_PUSH:
	{
		if (_xInputState.Buttons[XINPUT_BUTTON_RIGHT_THUMB] != 0)
		{
			return true;
		}
	}
	break;

	case XINPUT_ANALOG_ID::BUTTON_Y:
	{
		if (_xInputState.Buttons[XINPUT_BUTTON_Y] != 0)
		{
			return true;
		}
	}
	break;

	}
	return false;
}

VECTOR KeyConfInputManager::GetLeftStickDirection(void) const
{
	float normalX = 0.0f;
	float normalY = 0.0f;

	CalculateNormalizedStick(stickInfo_.leftStickX, stickInfo_.leftStickY,
		LEFT_STICK_DEAD_ZONE, normalX, normalY);

	if (normalX == 0.0f && normalY == 0.0f)
	{
		return VGet(0.0f, 0.0f, 0.0f);
	}

	return VNorm(VGet(normalX, 0.0f, normalY));
}

Vector2F KeyConfInputManager::GetRIghtStick(void) const
{
	float x = 0.0f; // 処理後のX
	float y = 0.0f; // 処理後のY

	ApplyRightStickSensitivity(stickInfo_.rightStickX, stickInfo_.rightStickY, x, y);

	return Vector2F(x, y);
}

Vector2F KeyConfInputManager::GetLeftStickRaw(void) const
{
	float normalX = static_cast<float>(stickInfo_.leftStickX) / XINPUT_VAL_MAX;
	float normalY = static_cast<float>(stickInfo_.leftStickY) / XINPUT_VAL_MAX;

	float length = sqrtf(normalX * normalX + normalY * normalY);

	if (length < LEFT_STICK_DEAD_ZONE)
	{
		return UtilityMath::VECTOR2F_ZERO;
	}

	return Vector2F(normalX, normalY);
}

Vector2F KeyConfInputManager::GetRightStickRaw(void) const
{
	float normalX = static_cast<float>(stickInfo_.rightStickX) / XINPUT_VAL_MAX;
	float normalY = static_cast<float>(stickInfo_.rightStickY) / XINPUT_VAL_MAX;

	// スティックの傾きの長さ
	float length = sqrtf(normalX * normalX + normalY * normalY);

	if (length < rightStickSensitivity_.deadZone)
	{
		return UtilityMath::VECTOR2F_ZERO;
	}

	return Vector2F(normalX, normalY);
}

void KeyConfInputManager::SetRightStickSensitivity(const RightStickSensitivity& _sensitivity)
{
	rightStickSensitivity_ = _sensitivity;
}

void KeyConfInputManager::SaveInputTable(void)
{
	FILE* file = nullptr;
	_wfopen_s(&file, Application::PATH_KEY_CONFIG.c_str(), L"wb");

	if (!file)
	{
		return;
	}

	// ヘッダー情報
	KeyConfigHeader header{};
	memcpy(header.signature, "kcnf", 4);
	header.version = 1.0f;
	header.dataNum = static_cast<uint32_t>(inputTable_.size());
	fwrite(&header, sizeof(header), 1, file);

	for (const auto& pair : inputTable_)
	{
		// 名前の文字数
		uint8_t nameSize = static_cast<uint8_t>(pair.first.size());
		fwrite(&nameSize, sizeof(nameSize), 1, file);
		fwrite(pair.first.data(), sizeof(wchar_t), nameSize, file);

		// 割り当てられているキーの数
		uint8_t dataSize = static_cast<uint8_t>(pair.second.size());
		fwrite(&dataSize, sizeof(dataSize), 1, file);
		fwrite(pair.second.data(), sizeof(InputInfo), dataSize, file);
	}

	fclose(file);
}

void KeyConfInputManager::LoadInputTable(void)
{
	// ファイル読み込み
	auto handle = FileRead_open(Application::PATH_KEY_CONFIG.c_str());

	if (handle == 0)
	{
		return;
	}

	// ヘッダー情報
	KeyConfigHeader header{};
	FileRead_read(&header, sizeof(header), handle);

	if (memcmp(header.signature, "kcnf", 4) != 0)
	{
		FileRead_close(handle);
		return;
	}

	for (uint32_t i = 0; i < header.dataNum; ++i)
	{
		// 名前の文字数
		uint8_t nameSize = 0;

		FileRead_read(&nameSize, sizeof(nameSize), handle);

		// イベント名
		std::wstring eventName(nameSize, L'\0');
		FileRead_read(eventName.data(), nameSize * sizeof(wchar_t), handle);

		// 割り当てられているキーの数
		uint8_t dataSize = 0;
		FileRead_read(&dataSize, sizeof(dataSize), handle);

		inputTable_[eventName].resize(dataSize);
		FileRead_read(inputTable_[eventName].data(), sizeof(InputInfo) * dataSize, handle);
	}

	FileRead_close(handle);
}

void KeyConfInputManager::SaveSensitivitySettings(void) const
{
	FILE* file = nullptr;
	_wfopen_s(&file, Application::PATH_SENSITIVITY.c_str(), L"wb");

	if (!file)
	{
		return;
	}

	// 感度設定用のヘッダー
	SensitivityHeader header{};

	memcpy(header.signature, "sens", 4);
	fwrite(&header, sizeof(header), 1, file);
	fwrite(&mouseSensitivity_, sizeof(mouseSensitivity_), 1, file);
	fwrite(&rightStickSensitivity_, sizeof(rightStickSensitivity_), 1, file);

	fclose(file);
}

void KeyConfInputManager::LoadSensitivitySettings(void)
{
	// ファイル読み込み
	auto handle = FileRead_open(Application::PATH_SENSITIVITY.c_str());

	if (handle == 0)
	{
		return;
	}

	SensitivityHeader header{};

	FileRead_read(&header, sizeof(header), handle);

	if (memcmp(header.signature, "sens", 4) != 0)
	{
		FileRead_close(handle);
		return;
	}

	FileRead_read(&mouseSensitivity_, sizeof(mouseSensitivity_), handle);
	FileRead_read(&rightStickSensitivity_, sizeof(rightStickSensitivity_), handle);

	FileRead_close(handle);
}

void KeyConfInputManager::SetUsePadNumber(int _padNo)
{
	usePadNo_ = _padNo;
}

void KeyConfInputManager::UpdateActiveInputDevice(
	const std::array<char, 256>& keyState,
	int mouseState,
	int padState,
	const XINPUT_STATE& xInputState,
	bool hasXInput)
{
	// パッド入力の検出（ボタン・アナログスティック・トリガー）
	constexpr int STICK_DETECT_THRESHOLD = 10000;
	constexpr unsigned char TRIGGER_DETECT_THRESHOLD = 64;

	bool isGamepadInput = (padState != 0);
	if (!isGamepadInput && hasXInput)
	{
		for (int i = 0; i < 16; ++i)
		{
			if (xInputState.Buttons[i] != 0)
			{
				isGamepadInput = true;
				break;
			}
		}

		if (!isGamepadInput)
		{
			const bool hasStickInput =
				(std::abs(xInputState.ThumbLX) > STICK_DETECT_THRESHOLD) ||
				(std::abs(xInputState.ThumbLY) > STICK_DETECT_THRESHOLD) ||
				(std::abs(xInputState.ThumbRX) > STICK_DETECT_THRESHOLD) ||
				(std::abs(xInputState.ThumbRY) > STICK_DETECT_THRESHOLD);
			const bool hasTriggerInput =
				(xInputState.LeftTrigger > TRIGGER_DETECT_THRESHOLD) ||
				(xInputState.RightTrigger > TRIGGER_DETECT_THRESHOLD);
			isGamepadInput = hasStickInput || hasTriggerInput;
		}
	}

	if (isGamepadInput)
	{
		activeInputDevice_ = ACTIVE_INPUT_DEVICE::GAMEPAD;
		if (GetMouseDispFlag() == TRUE)
		{
			SetMouseDispFlag(FALSE);
		}
		return;
	}

	// キーボード・マウス入力の検出
	bool isKeyboardMouseInput = (mouseState != 0) || (mouseWheelVol_ != 0);
	if (!isKeyboardMouseInput)
	{
		for (const char keyValue : keyState)
		{
			if (keyValue != 0)
			{
				isKeyboardMouseInput = true;
				break;
			}
		}
	}

	if (isKeyboardMouseInput)
	{
		const bool isSwitchedFromGamepad =
			(activeInputDevice_ != ACTIVE_INPUT_DEVICE::KEYBOARD_MOUSE);
		activeInputDevice_ = ACTIVE_INPUT_DEVICE::KEYBOARD_MOUSE;
		if (isSwitchedFromGamepad)
		{
			SetMouseDispFlag(TRUE);
		}
	}
}

void KeyConfInputManager::ResetInputTableToDefault(void)
{
	InitInputTable();
	for (const auto& pair : inputTable_)
	{
		currentInputState_[pair.first] = false;
		previousInputState_[pair.first] = false;
	}
}

std::wstring KeyConfInputManager::FormatKeyboardKeyName(unsigned int keyId) const
{
	switch (keyId)
	{
	case KEY_INPUT_A: return L"A";
	case KEY_INPUT_B: return L"B";
	case KEY_INPUT_C: return L"C";
	case KEY_INPUT_D: return L"D";
	case KEY_INPUT_E: return L"E";
	case KEY_INPUT_F: return L"F";
	case KEY_INPUT_G: return L"G";
	case KEY_INPUT_H: return L"H";
	case KEY_INPUT_I: return L"I";
	case KEY_INPUT_J: return L"J";
	case KEY_INPUT_K: return L"K";
	case KEY_INPUT_L: return L"L";
	case KEY_INPUT_M: return L"M";
	case KEY_INPUT_N: return L"N";
	case KEY_INPUT_O: return L"O";
	case KEY_INPUT_P: return L"P";
	case KEY_INPUT_Q: return L"Q";
	case KEY_INPUT_R: return L"R";
	case KEY_INPUT_S: return L"S";
	case KEY_INPUT_T: return L"T";
	case KEY_INPUT_U: return L"U";
	case KEY_INPUT_V: return L"V";
	case KEY_INPUT_W: return L"W";
	case KEY_INPUT_X: return L"X";
	case KEY_INPUT_Y: return L"Y";
	case KEY_INPUT_Z: return L"Z";
	case KEY_INPUT_0: return L"0";
	case KEY_INPUT_1: return L"1";
	case KEY_INPUT_2: return L"2";
	case KEY_INPUT_3: return L"3";
	case KEY_INPUT_4: return L"4";
	case KEY_INPUT_5: return L"5";
	case KEY_INPUT_6: return L"6";
	case KEY_INPUT_7: return L"7";
	case KEY_INPUT_8: return L"8";
	case KEY_INPUT_9: return L"9";
	case KEY_INPUT_SPACE: return L"Space";
	case KEY_INPUT_LSHIFT: return L"LShift";
	case KEY_INPUT_RSHIFT: return L"RShift";
	case KEY_INPUT_LCONTROL: return L"LCtrl";
	case KEY_INPUT_RCONTROL: return L"RCtrl";
	case KEY_INPUT_LALT: return L"LAlt";
	case KEY_INPUT_RALT: return L"RAlt";
	case KEY_INPUT_TAB: return L"Tab";
	case KEY_INPUT_RETURN: return L"Enter";
	case KEY_INPUT_ESCAPE: return L"Esc";
	case KEY_INPUT_UP: return L"Up";
	case KEY_INPUT_DOWN: return L"Down";
	case KEY_INPUT_LEFT: return L"Left";
	case KEY_INPUT_RIGHT: return L"Right";
	default: return L"Key(" + std::to_wstring(keyId) + L")";
	}
}

std::wstring KeyConfInputManager::FormatSingleInputName(const InputInfo& info) const
{
	switch (info.type)
	{
	case INPUT_TYPE::KEY_BOARD:
		return FormatKeyboardKeyName(info.id);
	case INPUT_TYPE::MOUSE:
		if (info.id == MOUSE_INPUT_LEFT) { return L"Left Click"; }
		if (info.id == MOUSE_INPUT_RIGHT) { return L"Right Click"; }
		if (info.id == MOUSE_INPUT_MIDDLE) { return L"Middle Click"; }
		return L"Mouse(" + std::to_wstring(info.id) + L")";
	case INPUT_TYPE::JOYPAD:
		if (info.id == PAD_INPUT_A) { return L"A"; }
		if (info.id == PAD_INPUT_B) { return L"B"; }
		if (info.id == PAD_INPUT_C) { return L"X"; }
		return L"Pad(" + std::to_wstring(info.id) + L")";
	case INPUT_TYPE::XINPUT_ANALOG:
		switch (static_cast<XINPUT_ANALOG_ID>(info.id))
		{
		case XINPUT_ANALOG_ID::LEFT_TRIGGER: return L"LT";
		case XINPUT_ANALOG_ID::RIGHT_TRIGGER: return L"RT";
		case XINPUT_ANALOG_ID::LEFT_SHOULDER: return L"LB";
		case XINPUT_ANALOG_ID::RIGHT_SHOULDER: return L"RB";
		case XINPUT_ANALOG_ID::LEFT_STICK_PUSH: return L"L3";
		case XINPUT_ANALOG_ID::RIGHT_STICK_PUSH: return L"R3";
		case XINPUT_ANALOG_ID::BUTTON_Y: return L"Y";
		default: return L"Stick";
		}
	default:
		return L"---";
	}
}

std::wstring KeyConfInputManager::GetBindingDisplayName(const std::wstring& actionName, bool isGamepad) const
{
	auto it = inputTable_.find(actionName);
	if (it == inputTable_.end())
	{
		return L"---";
	}

	for (const auto& info : it->second)
	{
		const bool isEntryPad = (info.type == INPUT_TYPE::JOYPAD || info.type == INPUT_TYPE::XINPUT_ANALOG);
		if (isEntryPad != isGamepad)
		{
			continue;
		}
		if (info.hasModifier)
		{
			InputInfo modInfo{};
			modInfo.type = info.modifierType;
			modInfo.id = info.modifierId;
			return FormatSingleInputName(modInfo) + L" + " + FormatSingleInputName(info);
		}
		return FormatSingleInputName(info);
	}
	return L"未割当";
}

bool KeyConfInputManager::RebindFromCurrentInput(const std::wstring& actionName, bool isGamepad)
{
	auto it = inputTable_.find(actionName);
	if (it == inputTable_.end())
	{
		return false;
	}

	InputInfo newInfo{};
	bool detected = false;

	if (!isGamepad)
	{
		const int mouseState = GetMouseInput();
		if ((mouseState & MOUSE_INPUT_LEFT) != 0)
		{
			newInfo.type = INPUT_TYPE::MOUSE;
			newInfo.id = MOUSE_INPUT_LEFT;
			detected = true;
		}
		else if ((mouseState & MOUSE_INPUT_RIGHT) != 0)
		{
			newInfo.type = INPUT_TYPE::MOUSE;
			newInfo.id = MOUSE_INPUT_RIGHT;
			detected = true;
		}
		else if ((mouseState & MOUSE_INPUT_MIDDLE) != 0)
		{
			newInfo.type = INPUT_TYPE::MOUSE;
			newInfo.id = MOUSE_INPUT_MIDDLE;
			detected = true;
		}
		else
		{
			std::array<char, 256> keyState{};
			GetHitKeyStateAll(keyState.data());
			for (unsigned int key = 1; key < 256; ++key)
			{
				if (key == KEY_INPUT_ESCAPE || key == KEY_INPUT_F1 || key == KEY_INPUT_F2)
				{
					continue;
				}
				if (keyState[key] != 0)
				{
					newInfo.type = INPUT_TYPE::KEY_BOARD;
					newInfo.id = key;
					detected = true;
					break;
				}
			}
		}
	}
	else
	{
		XINPUT_STATE pad{};
		if (GetJoypadXInputState(DX_INPUT_PAD1, &pad) == 0)
		{
			constexpr unsigned char TRIGGER_THRESHOLD = 128;
			if (pad.Buttons[XINPUT_BUTTON_LEFT_SHOULDER] != 0)
			{
				newInfo.type = INPUT_TYPE::XINPUT_ANALOG;
				newInfo.id = static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_SHOULDER);
				detected = true;
			}
			else if (pad.Buttons[XINPUT_BUTTON_RIGHT_SHOULDER] != 0)
			{
				newInfo.type = INPUT_TYPE::XINPUT_ANALOG;
				newInfo.id = static_cast<unsigned int>(XINPUT_ANALOG_ID::RIGHT_SHOULDER);
				detected = true;
			}
			else if (pad.Buttons[XINPUT_BUTTON_LEFT_THUMB] != 0)
			{
				newInfo.type = INPUT_TYPE::XINPUT_ANALOG;
				newInfo.id = static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_STICK_PUSH);
				detected = true;
			}
			else if (pad.Buttons[XINPUT_BUTTON_RIGHT_THUMB] != 0)
			{
				newInfo.type = INPUT_TYPE::XINPUT_ANALOG;
				newInfo.id = static_cast<unsigned int>(XINPUT_ANALOG_ID::RIGHT_STICK_PUSH);
				detected = true;
			}
			else if (pad.LeftTrigger > TRIGGER_THRESHOLD)
			{
				newInfo.type = INPUT_TYPE::XINPUT_ANALOG;
				newInfo.id = static_cast<unsigned int>(XINPUT_ANALOG_ID::LEFT_TRIGGER);
				detected = true;
			}
			else if (pad.RightTrigger > TRIGGER_THRESHOLD)
			{
				newInfo.type = INPUT_TYPE::XINPUT_ANALOG;
				newInfo.id = static_cast<unsigned int>(XINPUT_ANALOG_ID::RIGHT_TRIGGER);
				detected = true;
			}
			else if (pad.Buttons[XINPUT_BUTTON_A] != 0)
			{
				newInfo.type = INPUT_TYPE::JOYPAD;
				newInfo.id = PAD_INPUT_A;
				detected = true;
			}
			else if (pad.Buttons[XINPUT_BUTTON_B] != 0)
			{
				newInfo.type = INPUT_TYPE::JOYPAD;
				newInfo.id = PAD_INPUT_B;
				detected = true;
			}
			else if (pad.Buttons[XINPUT_BUTTON_X] != 0)
			{
				newInfo.type = INPUT_TYPE::JOYPAD;
				newInfo.id = PAD_INPUT_C;
				detected = true;
			}
			else if (pad.Buttons[XINPUT_BUTTON_Y] != 0)
			{
				newInfo.type = INPUT_TYPE::XINPUT_ANALOG;
				newInfo.id = static_cast<unsigned int>(XINPUT_ANALOG_ID::BUTTON_Y);
				detected = true;
			}
		}
	}

	if (!detected)
	{
		return false;
	}

	// 対象デバイス側（KB/マウス または Pad）のエントリを差し替える
	for (auto& info : it->second)
	{
		const bool isEntryPad = (info.type == INPUT_TYPE::JOYPAD || info.type == INPUT_TYPE::XINPUT_ANALOG);
		if (isEntryPad == isGamepad)
		{
			info = newInfo;
			return true;
		}
	}

	it->second.push_back(newInfo);
	return true;
}

void KeyConfInputManager::SetGameViewRect(float viewX, float viewY, float viewW, float viewH)
{
#ifdef _DEBUG
	gameViewX_ = viewX;
	gameViewY_ = viewY;
	gameViewW_ = viewW;
	gameViewH_ = viewH;
#else
	(void)viewX;
	(void)viewY;
	(void)viewW;
	(void)viewH;
#endif
}

void KeyConfInputManager::GetGameMousePoint(int* outX, int* outY) const
{
	int rawX = 0;
	int rawY = 0;
	GetMousePoint(&rawX, &rawY);

#ifdef _DEBUG
	if (gameViewW_ > 0.0f && gameViewH_ > 0.0f)
	{
		const float normX = (static_cast<float>(rawX) - gameViewX_) / gameViewW_;
		const float normY = (static_cast<float>(rawY) - gameViewY_) / gameViewH_;
		if (outX != nullptr)
		{
			*outX = static_cast<int>(normX * static_cast<float>(Application::SCREEN_SIZE_X));
		}
		if (outY != nullptr)
		{
			*outY = static_cast<int>(normY * static_cast<float>(Application::SCREEN_SIZE_Y));
		}
		return;
	}
#endif

	if (outX != nullptr)
	{
		*outX = rawX;
	}
	if (outY != nullptr)
	{
		*outY = rawY;
	}
}