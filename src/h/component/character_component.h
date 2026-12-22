//=========================================================
//
// キャラクターコンポーネント処理 [ character_component.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "component/component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CRigidBodyComponent;
class CVelocityComponent;

//*********************************************************
// キャラクターコンポーネントクラスを定義
//*********************************************************
class CCharacterComponent : public CComponent
{
public:

	//*************************
	// 生成時の設定
	//*************************
	struct Desc
	{
		float fMoveSpeed = 300.0f;		// 移動の速さ
		float fJumpPower = 450.0f;		// ジャンプの縦の速さ
		float fTurnRate = 0.2f;			// 向きを変える速さ
		float fGroundRayOffset = 10.0f;	// 接地のレイを足元からどれだけ上から飛ばすか
		float fGroundDistance = 5.0f;	// 足元からどれだけ下まで地面を探すか
		float fGroundSlope = 0.7f;		// 地面とみなす面の傾き
	};

	CCharacterComponent();
	explicit CCharacterComponent(const Desc& desc);
	~CCharacterComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	/// <summary>
	/// このフレームの移動の向き
	/// </summary>
	/// <param name="dir">XZの向き </param>
	void Move(const D3DXVECTOR3& dir);

	/// <summary>
	/// このフレームの横の速さを直接決める ( Move より優先。向きは変えない。回避など )
	/// </summary>
	/// <param name="velocity">横の速度 ( 1秒 )</param>
	void MoveVelocity(const D3DXVECTOR3& velocity);

	/// <summary>
	/// ジャンプ ( 地面にいる時だけ )
	/// </summary>
	/// <returns>跳んだら true</returns>
	bool Jump(void);

	/// <summary>
	/// 向きたい角度の設定
	/// </summary>
	/// <param name="fAngle">Y軸の角度</param>
	/// <param name="isImmediate">true ですぐにその向きにする</param>
	void SetAngle(float fAngle, bool isImmediate = false);

	/// <summary>
	/// このフレームに向く場所 ( 移動の向きより優先。呼ばなくなれば進む向きを向く )
	/// </summary>
	/// <param name="pos">向く場所 ( ワールド )</param>
	void LookAt(const D3DXVECTOR3& pos);

	void SetMoveSpeed(float fSpeed) { m_desc.fMoveSpeed = fSpeed; }		// 移動の速さの設定
	void SetJumpPower(float fPower) { m_desc.fJumpPower = fPower; }		// ジャンプの速さの設定

	bool IsGround(void) const { return m_isGround; }						// 地面にいるか
	bool IsMove(void) const { return m_isMove; }							// 移動しているか
	float GetAngle(void) const { return m_fAngle; }							// 今の角度
	float GetTargetAngle(void) const { return m_fTargetAngle; }				// 向きたい角度
	const D3DXVECTOR3& GetGroundNormal(void) const { return m_groundNormal; }	// 足元の面の向き
	CGameObject* GetGroundObject(void) const { return m_pGroundObject; }	// 足元のオブジェクト
	const Desc& GetDesc(void) const { return m_desc; }						// 設定の取得

private:

	void CheckGround(void);		// 接地判定
	void UpdateMove(void);		// 移動の反映
	void UpdateTurn(void);		// 向きの反映

	Desc m_desc;						// 設定
	CRigidBodyComponent* m_pRigidBody;	// 接地判定と向きに使う剛体
	CVelocityComponent* m_pVelocity;	// 移動に使う速度
	D3DXVECTOR3 m_moveDir;				// このフレームの移動の向き
	D3DXVECTOR3 m_moveVelocity;			// このフレームの直接決めた速度
	D3DXVECTOR3 m_groundNormal;			// 足元の面の向き
	CGameObject* m_pGroundObject;		// 足元のオブジェクト
	float m_fAngle;						// 今の角度
	float m_fTargetAngle;				// 向きたい角度
	bool m_isGround;					// 地面にいるか
	bool m_isMove;						// 移動しているか
	bool m_isLookAt;					// このフレームに向く場所があるか
	bool m_isMoveVelocity;				// このフレームに直接決めた速度があるか
};
