//=========================================================
//
// カメラシステムの元クラス [ camera_system_base.h ]
// Author : Asuma Nishio
//
// NOTE : CCamera が足した順に Update を呼ぶ
//        派生クラスは視点・注視点・角度・距離を書き換える
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// カメラシステムの元クラスを定義
//*********************************************************
class CCameraSystemBase
{
public:

	CCameraSystemBase();
	virtual ~CCameraSystemBase();

	// コピー禁止
	CCameraSystemBase(const CCameraSystemBase&) = delete;
	CCameraSystemBase& operator=(const CCameraSystemBase&) = delete;

	virtual HRESULT Init(void) { return S_OK; }	// カメラに足した時
	virtual void Uninit(void) {}					// カメラから外す時

	/// <summary>
	/// 更新処理
	/// </summary>
	/// <param name="posV">視点</param>
	/// <param name="posR">注視点</param>
	/// <param name="rot">角度 ( x : 上下 / y : 横 )</param>
	/// <param name="fDistance">視点から注視点までの距離</param>
	virtual void Update(D3DXVECTOR3& posV, D3DXVECTOR3& posR, D3DXVECTOR3& rot, float& fDistance) = 0;

	virtual bool IsEnd(void) const { return false; }		// 終わったか ( true で CCamera が外す )
	virtual bool IsFreeUpdate(void) const { return false; }	// 自由カメラの時も動くか ( マウス操作など )
	virtual D3DXVECTOR3 GetOffset(void) const { return VECTOR3_NULL; }	// 見た目だけのずれ ( 揺れなど )

	void SetEnable(bool isEnable) { m_isEnable = isEnable; }	// 動かすか
	void RequestRemove(void) { m_isRemove = true; }			// 外してもらう
	bool IsEnable(void) const { return m_isEnable; }		// 動かすか
	bool IsRemove(void) const { return m_isRemove; }		// 外してもらうか

	/// <summary>
	/// 注視点・角度・距離から視点を出す
	/// </summary>
	static D3DXVECTOR3 CalcPosV(const D3DXVECTOR3& posR, const D3DXVECTOR3& rot, float fDistance);

	/// <summary>
	/// 視点・角度・距離から注視点を出す
	/// </summary>
	static D3DXVECTOR3 CalcPosR(const D3DXVECTOR3& posV, const D3DXVECTOR3& rot, float fDistance);

	/// <summary>
	/// 角度を -π～π に収める
	/// </summary>
	static float NormalAngle(float fAngle);

private:

	bool m_isEnable;	// 動かすか
	bool m_isRemove;	// 外してもらうか
};
