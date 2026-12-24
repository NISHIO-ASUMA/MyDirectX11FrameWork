//=========================================================
//
// トランスフォームコンポーネント [ transform_component.h ]
// Author : Asuma Nishio
//
// NOTE : 位置・回転 ( クォータニオン )・拡大率とワールド行列を持つ
//        2Dでも3Dでも共通で使う ( 2Dは座標がピクセル、回転は Z軸 )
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
// トランスフォームコンポーネントクラスを定義
//*********************************************************
class CTransformComponent : public CComponent
{
public:

	//*************************
	// 空間情報構造体
	//*************************
	struct Param
	{
		D3DXVECTOR3		pos = VECTOR3_NULL;			// 位置
		D3DXVECTOR3		oldPos = VECTOR3_NULL;		// 1フレーム前の位置
		D3DXVECTOR3		offsetPos = VECTOR3_NULL;	// 位置のオフセット
		D3DXVECTOR3		offsetRot = VECTOR3_NULL;	// 向きのオフセット
		D3DXQUATERNION	quaternion = QUATERNION_NULL;// クォータニオンの向き
		D3DXVECTOR3		scale = INITSCALE;			// 拡大率
		D3DXMATRIX		mtxRotation;				// 回転行列
		D3DXMATRIX		mtxWorld;					// ワールド行列
	};

	/// <summary>
	/// 引数なしコンストラクタ
	/// </summary>
	CTransformComponent();

	/// <summary>
	/// VECTOR3コンストラクタ
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="rot">向き(VECTOR3)</param>
	/// <param name="scale">拡大率</param>
	CTransformComponent(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot = VECTOR3_NULL, const D3DXVECTOR3& scale = INITSCALE);

	/// <summary>
	/// QUATERNIONコンストラクタ
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="quat">向き ( クォータニオン )</param>
	/// <param name="scale">拡大率</param>
	CTransformComponent(const D3DXVECTOR3& pos, const D3DXQUATERNION& quat, const D3DXVECTOR3& scale = INITSCALE);

	~CTransformComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void PreUpdate(void) override;
	void Update(void) override;
	void PostUpdate(void) override;
	void UpdateSlow(float fRate) override;

	/// <summary>
	/// 位置の設定
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="ResetVelocity">true なら1フレーム前の位置も合わせる</param>
	void SetPosition(const D3DXVECTOR3& pos, bool ResetVelocity = true);
	void SetQuaternion(const D3DXQUATERNION& quat);			// 向きの設定 ( クォータニオン )
	void QuaternionYawPitchRoll(const D3DXVECTOR3& rot);	// 向きの設定 ( VECTOR3 )
	void SetScaling(const D3DXVECTOR3& scale);				// 拡大率の設定

	D3DXVECTOR3 GetRight(void) const;		// 右方向
	D3DXVECTOR3 GetUp(void) const;			// 上方向
	D3DXVECTOR3 GetForward(void) const;		// 前方向

	const D3DXMATRIX& GetMtx(void) const { return m_param.mtxWorld; }			// ワールド行列の取得
	const D3DXMATRIX& GetMtxRot(void) const { return m_param.mtxRotation; }	// 回転行列の取得
	const D3DXVECTOR3& GetPos(void) const { return m_param.pos; }				// 位置の取得
	const D3DXVECTOR3& GetOldPos(void) const { return m_param.oldPos; }		// 1フレーム前の位置の取得

	const Param& GetParameter(void) const { return m_param; }	// 空間情報の取得
	void SetParameter(const Param& param) { m_param = param; MarkDirty(); }	// 空間情報の設定

	void UpdateMatrix(void);		// 行列の計算 ( 変わっていなくても計算する )
	void RefreshMatrix(void);		// 行列の計算 ( 自分か親が変わった時だけ )
	bool IsDirty(void) const { return m_isDirty; }	// 行列の計算し直しが必要か

	//*************************
	// 親子関係
	// 親がいる時、pos と quaternion は親から見た値になる
	//*************************

	/// <summary>
	/// 親の設定 ( nullptr で解除 )
	/// </summary>
	/// <param name="pParent">親の空間情報</param>
	/// <param name="isKeepWorld">true なら今のワールドの位置・向きを保ったまま付け替える</param>
	/// <returns>親子が循環する時は false</returns>
	bool SetParent(CTransformComponent* pParent, bool isKeepWorld = false);

	CTransformComponent* GetParent(void) const { return m_pParent; }							// 親の取得
	const std::vector<CTransformComponent*>& GetChildren(void) const { return m_children; }	// 子の取得

	D3DXVECTOR3 GetWorldPos(void) const;					// ワールドの位置
	D3DXQUATERNION GetWorldQuaternion(void) const;			// ワールドの向き
	void SetWorldPosition(const D3DXVECTOR3& pos, bool ResetVelocity = true);	// ワールドの位置で設定
	void SetWorldQuaternion(const D3DXQUATERNION& quat);	// ワールドの向きで設定

private:

	bool IsAncestor(const CTransformComponent* pTransform) const;	// 自分の親以上にいるか
	void DetachAll(void);											// 親子関係を全部切る
	void MarkDirty(void) { m_isDirty = true; }						// 行列の計算し直しが必要にする

	Param m_param;								// 空間情報パラメータ
	CTransformComponent* m_pParent;				// 親 ( 持ち主ではない )
	std::vector<CTransformComponent*> m_children;	// 子
	unsigned int m_nVersion;					// 行列を計算した回数 ( 子が親の変化を知るため )
	unsigned int m_nParentVersion;				// 最後に使った親の回数
	bool m_isDirty;								// 行列の計算し直しが必要か
};
