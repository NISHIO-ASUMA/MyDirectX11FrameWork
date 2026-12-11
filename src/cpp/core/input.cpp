//=========================================================
//
// 入力処理 [ input.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/input.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cstring>
#include "core/manager.h"
#include "core/camera.h"

//*********************************************************
// 定数名前空間
//*********************************************************
namespace INPUTINFO
{
	constexpr int PREVSTICK = 2000;			// Lスティックのしきい値
	constexpr int RSTICK = 100;				// Rスティックのしきい値
	constexpr float STICKMAX = 32768.0f;	// スティックの最大値
}

//=========================================================
// コンストラクタ
//=========================================================
CInput::CInput() : m_pInput(nullptr),
m_pDevice(nullptr),
m_hWnd(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CInput::~CInput()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CInput::Init(HINSTANCE hInstance, HWND hWnd)
{
	m_hWnd = hWnd;

	// DirectInputオブジェクトの生成
	if (FAILED(DirectInput8Create(hInstance, DIRECTINPUT_VERSION, IID_IDirectInput8,
		reinterpret_cast<void**>(m_pInput.ReleaseAndGetAddressOf()), nullptr)))
	{
		return E_FAIL;
	}

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CInput::Uninit(void)
{
	// 入力デバイスの破棄
	if (m_pDevice)
	{
		m_pDevice->Unacquire();	// アクセス権の破棄
		m_pDevice.Reset();
	}

	// DirectInputオブジェクトの破棄
	m_pInput.Reset();
}

//=========================================================
// キーボードクラスのコンストラクタ
//=========================================================
CInputKeyboard::CInputKeyboard() : CInput(),
m_aKeystate{},
m_aOldState{},
m_aPressCount{}
{

}
//=========================================================
// キーボードクラスのデストラクタ
//=========================================================
CInputKeyboard::~CInputKeyboard()
{
	Uninit();
}
//=========================================================
// キーボードクラスの初期化処理
//=========================================================
HRESULT CInputKeyboard::Init(HINSTANCE hInstance, HWND hWnd)
{
	// 親クラスの初期化
	if (FAILED(CInput::Init(hInstance, hWnd))) return E_FAIL;

	// 入力デバイス生成
	if (FAILED(m_pInput->CreateDevice(GUID_SysKeyboard, &m_pDevice, nullptr))) return E_FAIL;

	// データフォーマットを設定
	if (FAILED(m_pDevice->SetDataFormat(&c_dfDIKeyboard))) return E_FAIL;

	// 協調モードを設定
	if (FAILED(m_pDevice->SetCooperativeLevel(hWnd, (DISCL_FOREGROUND | DISCL_NONEXCLUSIVE)))) return E_FAIL;

	// キーボードのアクセス権を獲得
	m_pDevice->Acquire();

	return S_OK;
}
//=========================================================
// キーボードクラスの終了処理
//=========================================================
void CInputKeyboard::Uninit(void)
{
	// 親クラスの終了処理
	CInput::Uninit();
}
//=========================================================
// キーボードクラスの更新処理
//=========================================================
void CInputKeyboard::Update(void)
{
	if (!m_pDevice) return;

	// 前回の状態を保存
	memcpy(m_aOldState, m_aKeystate, sizeof(m_aKeystate));

	// 入力デバイスからデータを取得
	BYTE aKeyState[KEY_MAX] = {};
	if (SUCCEEDED(m_pDevice->GetDeviceState(sizeof(aKeyState), aKeyState)))
	{
		memcpy(m_aKeystate, aKeyState, sizeof(m_aKeystate));
	}
	else
	{
		// 取れなかった時 ( ウィンドウが非アクティブ等 ) は離した扱いにする
		memset(m_aKeystate, 0, sizeof(m_aKeystate));
		m_pDevice->Acquire();
	}
}
//=========================================================
// キーボードのプレス情報の取得
//=========================================================
bool CInputKeyboard::GetPress(int nKey) const
{
	return (m_aKeystate[nKey] & 0x80) != 0;
}
//=========================================================
// キーボードのトリガー情報の取得
//=========================================================
bool CInputKeyboard::GetTrigger(int nKey) const
{
	// 今押していて、前は押していない
	return (m_aKeystate[nKey] & 0x80) && !(m_aOldState[nKey] & 0x80);
}
//=========================================================
// キーボードのリリース情報の取得
//=========================================================
bool CInputKeyboard::GetRelease(int nKey) const
{
	// 前は押していて、今は押していない
	return (m_aOldState[nKey] & 0x80) && !(m_aKeystate[nKey] & 0x80);
}
//=========================================================
// キーボードのリピート情報の取得
//=========================================================
bool CInputKeyboard::GetRepeat(int nKey, int nMaxTime)
{
	// 押していなければカウントをリセット
	if (!(m_aKeystate[nKey] & 0x80))
	{
		m_aPressCount[nKey] = 0;
		return false;
	}

	// 押している時間を加算して、一定時間ごとに true
	m_aPressCount[nKey]++;

	if (nMaxTime <= m_aPressCount[nKey])
	{
		m_aPressCount[nKey] = 0;
		return true;
	}

	return false;
}

//=========================================================
// ゲームパッドのコンストラクタ
//=========================================================
CJoyPad::CJoyPad() : CInput(),
m_joyKeyState{},
m_OldKeyState{},
m_joyKeyStateTrigger{},
m_nPressCount(0),
m_leftMotor(0),
m_rightMotor(0),
m_VibrationEndTime(0),
m_isVibration(false),
m_isConnect(false)
{

}
//=========================================================
// ゲームパッドのデストラクタ
//=========================================================
CJoyPad::~CJoyPad()
{
	Uninit();
}
//=========================================================
// ゲームパッドの初期化処理
//=========================================================
HRESULT CJoyPad::Init(HINSTANCE /*hInstance*/, HWND hWnd)
{
	// XInput は DirectInput を使わないので親の初期化は不要
	m_hWnd = hWnd;

	m_joyKeyState = {};
	m_joyKeyStateTrigger = {};
	m_OldKeyState = {};

	return S_OK;
}
//=========================================================
// ゲームパッドの終了処理
//=========================================================
void CJoyPad::Uninit(void)
{
	// 振動を止める
	if (m_isVibration)
	{
		XINPUT_VIBRATION vibration = {};
		XInputSetState(0, &vibration);
		m_isVibration = false;
	}

	// 親クラスの終了処理
	CInput::Uninit();
}
//=========================================================
// ゲームパッドの更新処理
//=========================================================
void CJoyPad::Update(void)
{
	// 前回入力値
	m_OldKeyState = m_joyKeyState;

	// ジョイパッドの状態を取得
	XINPUT_STATE joykeyState = {};
	if (XInputGetState(0, &joykeyState) == ERROR_SUCCESS)
	{
		m_isConnect = true;

		WORD Button = joykeyState.Gamepad.wButtons;			// 今の入力情報
		WORD OldButton = m_joyKeyState.Gamepad.wButtons;	// 1F前の入力情報

		m_joyKeyStateTrigger.Gamepad.wButtons = Button & ~OldButton;

		m_joyKeyState = joykeyState;
	}
	else
	{
		m_isConnect = false;

		// 状態リセット
		m_joyKeyState = {};
		m_joyKeyStateTrigger = {};
	}
}
//=========================================================
// ゲームパッド振動関数
//=========================================================
void CJoyPad::SetVibration(int leftMotor, int rightMotor, int durationMs)
{
	m_leftMotor = leftMotor;	// 左のモーターの強さ
	m_rightMotor = rightMotor;	// 右モーターの強さ
	m_VibrationEndTime = GetTickCount64() + static_cast<ULONGLONG>(durationMs);	// 終了時刻
	m_isVibration = true;

	// XInputを設定
	XINPUT_VIBRATION vibration = {};
	vibration.wLeftMotorSpeed = static_cast<WORD>(leftMotor);
	vibration.wRightMotorSpeed = static_cast<WORD>(rightMotor);
	XInputSetState(0, &vibration);
}
//=========================================================
// ゲームパッド振動更新処理
//=========================================================
void CJoyPad::UpdateVibration(void)
{
	// 振動時間が経過したら停止
	if (m_isVibration && GetTickCount64() >= m_VibrationEndTime)
	{
		XINPUT_VIBRATION vibration = {};
		XInputSetState(0, &vibration);
		m_isVibration = false;
	}
}
//=========================================================
// ゲームパッドのプレス情報の取得
//=========================================================
bool CJoyPad::GetPress(JOYKEY Key) const
{
	return (m_joyKeyState.Gamepad.wButtons & (0x01 << Key)) != 0;
}
//=========================================================
// ゲームパッドのトリガー情報の取得
//=========================================================
bool CJoyPad::GetTrigger(JOYKEY Key) const
{
	return (m_joyKeyStateTrigger.Gamepad.wButtons & (0x01 << Key)) != 0;
}
//=========================================================
// ゲームパッドのリリース情報の取得
//=========================================================
bool CJoyPad::GetRelease(JOYKEY Key) const
{
	// 前は押していて、今は押していない
	return (m_OldKeyState.Gamepad.wButtons & (0x01 << Key)) &&
		!(m_joyKeyState.Gamepad.wButtons & (0x01 << Key));
}
//=========================================================
// ゲームパッドのリピート情報の取得
//=========================================================
bool CJoyPad::GetRepeat(JOYKEY Key, int nMaxTime)
{
	// 押していなければカウントをリセット
	if (!(m_joyKeyState.Gamepad.wButtons & (0x01 << Key)))
	{
		m_nPressCount = 0;
		return false;
	}

	m_nPressCount++;

	if (nMaxTime <= m_nPressCount)
	{
		m_nPressCount = 0;
		return true;
	}

	return false;
}
//=========================================================
// LTボタンのトリガー情報
//=========================================================
bool CJoyPad::GetTriggerLT(void) const
{
	return (m_joyKeyState.Gamepad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD &&
		m_OldKeyState.Gamepad.bLeftTrigger <= XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
}
//=========================================================
// RTボタンのトリガー情報
//=========================================================
bool CJoyPad::GetTriggerRT(void) const
{
	return (m_joyKeyState.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD &&
		m_OldKeyState.Gamepad.bRightTrigger <= XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
}
//=========================================================
// LTボタンのプレス情報
//=========================================================
bool CJoyPad::GetPressLT(void) const
{
	return (m_joyKeyState.Gamepad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
}
//=========================================================
// RTボタンのプレス情報
//=========================================================
bool CJoyPad::GetPressRT(void) const
{
	return (m_joyKeyState.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
}
//=========================================================
// Lスティックが倒されているか
//=========================================================
bool CJoyPad::GetLeftStick(void) const
{
	return (m_joyKeyState.Gamepad.sThumbLX >= INPUTINFO::PREVSTICK ||
		m_joyKeyState.Gamepad.sThumbLX <= -INPUTINFO::PREVSTICK ||
		m_joyKeyState.Gamepad.sThumbLY >= INPUTINFO::PREVSTICK ||
		m_joyKeyState.Gamepad.sThumbLY <= -INPUTINFO::PREVSTICK);
}
//=========================================================
// Rスティックが倒されているか
//=========================================================
bool CJoyPad::GetRightStick(void) const
{
	return (m_joyKeyState.Gamepad.sThumbRX >= INPUTINFO::RSTICK ||
		m_joyKeyState.Gamepad.sThumbRX <= -INPUTINFO::RSTICK ||
		m_joyKeyState.Gamepad.sThumbRY >= INPUTINFO::RSTICK ||
		m_joyKeyState.Gamepad.sThumbRY <= -INPUTINFO::RSTICK);
}
//=========================================================
// Rスティックの横の倒し具合 ( -1.0 ～ 1.0 )
//=========================================================
float CJoyPad::GetRightStickX(void) const
{
	return (m_joyKeyState.Gamepad.sThumbRX / INPUTINFO::STICKMAX);
}
//=========================================================
// Rスティックの縦の倒し具合 ( -1.0 ～ 1.0 )
//=========================================================
float CJoyPad::GetRightStickY(void) const
{
	return (m_joyKeyState.Gamepad.sThumbRY / INPUTINFO::STICKMAX);
}
//=========================================================
// 十字キー入力判定
//=========================================================
bool CJoyPad::GetCrossKeyInput(void) const
{
	return GetPress(JOYKEY_UP) || GetPress(JOYKEY_DOWN) ||
		GetPress(JOYKEY_LEFT) || GetPress(JOYKEY_RIGHT);
}

//=========================================================
// マウスのコンストラクタ
//=========================================================
CInputMouse::CInputMouse() : CInput(),
m_PrevState{},
m_CurrentMouseState{},
m_pos(),
m_nCursorCount(0)
{

}
//=========================================================
// マウスのデストラクタ
//=========================================================
CInputMouse::~CInputMouse()
{
	Uninit();
}
//=========================================================
// マウスの初期化処理
//=========================================================
HRESULT CInputMouse::Init(HINSTANCE hInstance, HWND hWnd)
{
	// 親クラスの初期化処理
	if (FAILED(CInput::Init(hInstance, hWnd))) return E_FAIL;

	// デバイス生成
	if (FAILED(m_pInput->CreateDevice(GUID_SysMouse, &m_pDevice, nullptr))) return E_FAIL;

	// フォーマット設定
	if (FAILED(m_pDevice->SetDataFormat(&c_dfDIMouse))) return E_FAIL;

	// 協調モードの設定
	if (FAILED(m_pDevice->SetCooperativeLevel(hWnd, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND))) return E_FAIL;

	// マウスのアクセス権を獲得
	m_pDevice->Acquire();

	return S_OK;
}
//=========================================================
// マウスの終了処理
//=========================================================
void CInputMouse::Uninit(void)
{
	// 親クラスの終了処理
	CInput::Uninit();
}
//=========================================================
// マウスの更新処理
//=========================================================
void CInputMouse::Update(void)
{
	if (!m_pDevice) return;

	// 前回の情報を保存
	m_PrevState = m_CurrentMouseState;

	// 最新のマウスの状態を取得 ( lX,lY = 移動量 / lZ = ホイール )
	if (FAILED(m_pDevice->GetDeviceState(sizeof(DIMOUSESTATE), &m_CurrentMouseState)))
	{
		// 取れなかった時は動いていない・離した扱いにする
		m_CurrentMouseState = {};
		m_pDevice->Acquire();
	}

	// カーソル位置の更新
	UpdateCursorPos();
}
//=========================================================
// カーソル位置の更新
//=========================================================
void CInputMouse::UpdateCursorPos(void)
{
	// スクリーン座標 → ウィンドウの中の座標
	POINT p = {};
	GetCursorPos(&p);
	ScreenToClient(m_hWnd, &p);

	// ウィンドウの大きさ ( 表示スケールで 1280x720 と違う場合がある )
	RECT rect = {};
	GetClientRect(m_hWnd, &rect);
	const float fClientW = static_cast<float>(rect.right - rect.left);
	const float fClientH = static_cast<float>(rect.bottom - rect.top);
	if (fClientW <= 0.0f || fClientH <= 0.0f) return;

	// ゲーム画面の座標 ( 1280x720 ) に変換
	m_pos.x = static_cast<float>(p.x) * static_cast<float>(SCREEN_WIDTH) / fClientW;
	m_pos.y = static_cast<float>(p.y) * static_cast<float>(SCREEN_HEIGHT) / fClientH;
}
//=========================================================
// マウスのカーソル設定
//=========================================================
void CInputMouse::SetCursorVisibility(bool visible)
{
	if (visible)
	{
		// カーソルを表示
		while (m_nCursorCount < 0)
		{
			ShowCursor(TRUE);
			m_nCursorCount++;
		}
	}
	else
	{
		// カーソルを非表示
		while (m_nCursorCount >= 0)
		{
			ShowCursor(FALSE);
			m_nCursorCount--;
		}
	}
}
//=========================================================
// マウスのトリガー情報を取得
//=========================================================
bool CInputMouse::GetTriggerDown(int button_type) const
{
	return !(m_PrevState.rgbButtons[button_type] & 0x80) &&
		(m_CurrentMouseState.rgbButtons[button_type] & 0x80);
}
//=========================================================
// マウスのリリース情報の取得
//=========================================================
bool CInputMouse::GetTriggerUp(int button_type) const
{
	return (m_PrevState.rgbButtons[button_type] & 0x80) &&
		!(m_CurrentMouseState.rgbButtons[button_type] & 0x80);
}
//=========================================================
// マウスのプレス情報の取得
//=========================================================
bool CInputMouse::GetPress(int button_type) const
{
	return (m_CurrentMouseState.rgbButtons[button_type] & 0x80) != 0;
}
//=========================================================
// マウスの状態を取得
//=========================================================
bool CInputMouse::GetState(DIMOUSESTATE* mouseState)
{
	if (!m_pDevice || mouseState == nullptr) return false;

	// マウスの状態を取得
	HRESULT hr = m_pDevice->GetDeviceState(sizeof(DIMOUSESTATE), mouseState);

	if (FAILED(hr))
	{
		// 入力デバイスがリセットされている場合、再取得を試みる
		if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED)
		{
			m_pDevice->Acquire();
			hr = m_pDevice->GetDeviceState(sizeof(DIMOUSESTATE), mouseState);
		}

		if (FAILED(hr)) return false;
	}

	return true;
}
//=========================================================
// マウス位置からのレイを取得
//=========================================================
void CInputMouse::GetRay(D3DXVECTOR3* pOutOrigin, D3DXVECTOR3* pOutDir) const
{
	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera == nullptr) return;

	// カメラの行列
	const DirectX::XMMATRIX mtxView = pCamera->GetView().ToXM();
	const DirectX::XMMATRIX mtxProj = pCamera->GetProjection().ToXM();
	const DirectX::XMMATRIX mtxWorld = DirectX::XMMatrixIdentity();

	// マウス位置の手前 ( z = 0 ) と奥 ( z = 1 )
	const DirectX::XMVECTOR vNear = DirectX::XMVectorSet(m_pos.x, m_pos.y, 0.0f, 0.0f);
	const DirectX::XMVECTOR vFar = DirectX::XMVectorSet(m_pos.x, m_pos.y, 1.0f, 0.0f);

	// 画面の座標 → ワールド座標 ( DX9の D3DXVec3Unproject と同じ )
	const float fW = static_cast<float>(SCREEN_WIDTH);
	const float fH = static_cast<float>(SCREEN_HEIGHT);
	D3DXVECTOR3 rayOrigin(DirectX::XMVector3Unproject(vNear, 0.0f, 0.0f, fW, fH, 0.0f, 1.0f, mtxProj, mtxView, mtxWorld));
	D3DXVECTOR3 rayEnd(DirectX::XMVector3Unproject(vFar, 0.0f, 0.0f, fW, fH, 0.0f, 1.0f, mtxProj, mtxView, mtxWorld));

	// レイの方向を正規化
	D3DXVECTOR3 rayDir = rayEnd - rayOrigin;
	D3DXVec3Normalize(&rayDir, &rayDir);

	// 結果を引数に書き込み
	if (pOutOrigin) *pOutOrigin = rayOrigin;
	if (pOutDir) *pOutDir = rayDir;
}
