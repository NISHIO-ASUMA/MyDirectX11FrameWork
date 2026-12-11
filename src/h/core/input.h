//=========================================================
//
// 入力処理 [ input.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// 入力親クラスを定義
//*********************************************************
class CInput
{
public:

	CInput();
	virtual ~CInput();

	// コピー禁止
	CInput(const CInput&) = delete;
	CInput& operator=(const CInput&) = delete;

	virtual HRESULT Init(HINSTANCE hInstance, HWND hWnd);
	virtual void Uninit(void);
	virtual void Update(void) = 0;

	IDirectInputDevice8* GetInputDevice(void) const { return m_pDevice.Get(); }

protected:

	ComPtr<IDirectInput8> m_pInput;			// DirectInput ( デバイスごとに持つ )
	ComPtr<IDirectInputDevice8> m_pDevice;	// 入力デバイス
	HWND m_hWnd;							// ウィンドウハンドル
};

//*********************************************************
// キーボードクラスを定義
//*********************************************************
class CInputKeyboard : public CInput
{
public:

	CInputKeyboard();
	~CInputKeyboard() override;

	HRESULT Init(HINSTANCE hInstance, HWND hWnd) override;
	void Uninit(void) override;
	void Update(void) override;

	bool GetPress(int nKey) const;
	bool GetTrigger(int nKey) const;
	bool GetRelease(int nKey) const;
	bool GetRepeat(int nKey, int nMaxTime);

private:

	static constexpr int KEY_MAX = 256;	// 最大キー数

	BYTE m_aKeystate[KEY_MAX];		// キー入力状態
	BYTE m_aOldState[KEY_MAX];		// 過去の入力内容を保存
	int m_aPressCount[KEY_MAX];		// キーごとの押している時間
};

//*********************************************************
// ゲームパッドクラスを定義
//*********************************************************
class CJoyPad : public CInput
{
public:

	//*********************************
	// ジョイパッドのキーの列挙型
	//*********************************
	enum JOYKEY
	{
		JOYKEY_UP,			 // 十字キー(上)
		JOYKEY_DOWN,		 // 十字キー(下)
		JOYKEY_LEFT,		 // 十字キー(左)
		JOYKEY_RIGHT,		 // 十字キー(右)
		JOYKEY_START,		 // スタートキー
		JOYKEY_BACK,		 // バックキー
		JOYKEY_LS,			 // L3(Lスティック)
		JOYKEY_RS,			 // R3(Rスティック)
		JOYKEY_LEFT_B,		 // LBキー
		JOYKEY_RIGHT_B,		 // RBキー
		JOYKEY_LEFT_TRIGGER, // LTキー
		JOYKEY_RIGHT_TRIGGER,// RTキー
		JOYKEY_A,			 // Aボタン
		JOYKEY_B,			 // Bボタン
		JOYKEY_X,			 // Xボタン
		JOYKEY_Y,			 // Yボタン
		JOYKEY_MAX			 // パッドの最大数
	};

	CJoyPad();
	~CJoyPad() override;

	HRESULT Init(HINSTANCE hInstance, HWND hWnd) override;
	void Uninit(void) override;
	void Update(void) override;
	void UpdateVibration(void);

	bool GetPress(JOYKEY Key) const;
	bool GetTrigger(JOYKEY Key) const;
	bool GetRelease(JOYKEY Key) const;
	bool GetRepeat(JOYKEY Key, int nMaxTime);
	bool GetTriggerLT(void) const;
	bool GetTriggerRT(void) const;
	bool GetPressLT(void) const;
	bool GetPressRT(void) const;
	bool GetLeftStick(void) const;
	bool GetRightStick(void) const;
	float GetRightStickX(void) const;
	float GetRightStickY(void) const;
	bool GetCrossKeyInput(void) const;

	const XINPUT_STATE* GetStickAngle(void) const { return &m_joyKeyState; }

	/// <summary>
	/// コントローラーの振動処理
	/// </summary>
	/// <param name="leftMotor">左側の振動の強さ</param>
	/// <param name="rightMotor">右側の振動の強さ</param>
	/// <param name="durationMs">振動時間 ( ミリ秒 )</param>
	void SetVibration(int leftMotor, int rightMotor, int durationMs);

	bool GetConnectGamePad(void) const { return m_isConnect; }	// コントローラーが接続されているか

private:

	XINPUT_STATE m_joyKeyState;			// ジョイパッドのプレス情報
	XINPUT_STATE m_OldKeyState;			// 過去のジョイパッド入力情報
	XINPUT_STATE m_joyKeyStateTrigger;	// ジョイパッドのトリガー情報

	int m_nPressCount;					// 入力カウント
	int m_leftMotor;					// 左モーターの強さ
	int m_rightMotor;					// 右モーターの強さ
	ULONGLONG m_VibrationEndTime;		// 振動終了時刻
	bool m_isVibration;					// 振動中かどうか
	bool m_isConnect;					// 接続されているかどうか
};

//*********************************************************
// マウスクラスを定義
//*********************************************************
class CInputMouse : public CInput
{
public:

	//**************************
	// ボタンキー種類
	//**************************
	enum MOUSE
	{
		MOUSE_LEFT,
		MOUSE_RIGHT,
		MOUSE_CENTER,
		MOUSE_MAX
	};

	CInputMouse();
	~CInputMouse() override;

	HRESULT Init(HINSTANCE hInstance, HWND hWnd) override;
	void Uninit(void) override;
	void Update(void) override;

	void SetCursorVisibility(bool visible);
	void GetRay(D3DXVECTOR3* pOutOrigin, D3DXVECTOR3* pOutDir) const;

	bool GetTriggerDown(int button_type) const;
	bool GetTriggerUp(int button_type) const;
	bool GetPress(int button_type) const;
	bool GetState(DIMOUSESTATE* mouseState);

	// カーソル位置
	const D3DXVECTOR2& GetMousePos(void) const { return m_pos; }
	int GetMouseX(void) const { return static_cast<int>(m_pos.x); }
	int GetMouseY(void) const { return static_cast<int>(m_pos.y); }

	// 移動量
	D3DXVECTOR2 GetMouseVelocity(void) const { return D3DXVECTOR2(static_cast<float>(m_CurrentMouseState.lX), static_cast<float>(m_CurrentMouseState.lY)); }
	D3DXVECTOR2 GetMouseOldVelocity(void) const { return D3DXVECTOR2(static_cast<float>(m_PrevState.lX), static_cast<float>(m_PrevState.lY)); }

	// ホイールの回転量
	int GetWheel(void) const { return static_cast<int>(m_CurrentMouseState.lZ); }

	BOOL IsMouseWheelPresent(void) const { return (GetSystemMetrics(SM_MOUSEWHEELPRESENT) != 0); }

private:

	void UpdateCursorPos(void);	// カーソル位置の更新

	DIMOUSESTATE m_PrevState;			// 前回のマウス状態
	DIMOUSESTATE m_CurrentMouseState;	// 現在のマウス状態
	D3DXVECTOR2 m_pos;					// カーソル位置 ( ゲーム画面の座標 )
	int m_nCursorCount;					// カーソル表示カウント
};
