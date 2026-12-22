//=========================================================
//
// カメラ処理 [ camera.h ]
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
#include "camera/camera_system_base.h"
#include "camera/camera_lockon_system.h"

//*********************************************************
// カメラクラスを定義
//*********************************************************
class CCamera
{
public:

	//*************************
	// カメラ構造体を定義
	//*************************
	struct Camera
	{
		D3DXMATRIX mtxProjection;	// プロジェクションマトリックス
		D3DXMATRIX mtxView;			// ビューマトリックス
		D3DXVECTOR3 posV;			// 視点
		D3DXVECTOR3 posR;			// 注視点
		D3DXVECTOR3 vecU;			// 上方向ベクトル
		D3DXVECTOR3 rot;			// 角度
		float fDistance;			// 視点から注視点までの距離
	};

	CCamera();
	~CCamera();

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);
	void Update(void);
	void SetCamera(ID3D11DeviceContext* pContext);	// 行列を定数バッファへ書き込み、シェーダーへセット

	/// <summary>
	/// カメラシステムを足す
	/// </summary>
	/// <param name="pSystem">足すシステム</param>
	/// <returns>足したシステム ( 初期化に失敗したら nullptr )</returns>
	CCameraSystemBase* AddSystem(std::unique_ptr<CCameraSystemBase> pSystem);

	/// <summary>
	/// カメラシステムを作って足す
	/// </summary>
	/// <typeparam name="T">CCameraSystemBase を継承した型</typeparam>
	/// <param name="args">T のコンストラクタに渡す引数</param>
	/// <returns>足したシステム ( 初期化に失敗したら nullptr )</returns>
	template <typename T, typename... Args>
	T* CreateSystem(Args&&... args)
	{
		static_assert(std::is_base_of_v<CCameraSystemBase, T>, "T は CCameraSystemBase を継承している必要があります");
		return static_cast<T*>(AddSystem(std::make_unique<T>(std::forward<Args>(args)...)));
	}

	/// <summary>
	/// カメラシステムを型で探す ( 外す予定の物は返さない )
	/// </summary>
	template <typename T>
	T* GetSystem(void) const
	{
		for (const auto& pSystem : m_systems)
		{
			if (pSystem->IsRemove()) continue;
			if (T* pResult = dynamic_cast<T*>(pSystem.get())) return pResult;
		}
		return nullptr;
	}

	/// <summary>
	/// カメラシステムを型で外す ( 次の更新の最後に外れる )
	/// </summary>
	template <typename T>
	void RemoveSystem(void)
	{
		for (const auto& pSystem : m_systems)
		{
			if (dynamic_cast<T*>(pSystem.get())) pSystem->RequestRemove();
		}
	}

	/// <summary>
	/// カメラシステムを型で動かす・止める
	/// </summary>
	template <typename T>
	void SetSystemEnable(bool isEnable)
	{
		for (const auto& pSystem : m_systems)
		{
			if (dynamic_cast<T*>(pSystem.get())) pSystem->SetEnable(isEnable);
		}
	}

	/// <summary>
	/// 自由カメラ ( true の間は IsFreeUpdate のシステムだけ動く。追従などは止まる )
	/// </summary>
	void SetFreeMode(bool isFree) { m_isFreeMode = isFree; }
	bool IsFreeMode(void) const { return m_isFreeMode; }	// 自由カメラか

	/// <summary>
	/// ロックオンを始める ( 追従は止める )
	/// </summary>
	/// <param name="pPlayer">自分</param>
	/// <param name="pEnemy">敵</param>
	/// <param name="desc">ロックオンの設定</param>
	/// <returns>始められなければ false</returns>
	bool StartLockOn(CTransformComponent* pPlayer, CTransformComponent* pEnemy, const CCameraLockOnSystem::Desc& desc = CCameraLockOnSystem::Desc());
	void EndLockOn(void);									// ロックオンを終わる ( 追従に戻す )
	bool IsLockOn(void) const { return m_isLockOn; }		// ロックオン中か

	void ClearSystem(void);										// カメラシステムを全部外す
	int GetNumSystem(void) const { return static_cast<int>(m_systems.size()); }	// カメラシステムの数

	void SetPosV(const D3DXVECTOR3& posV) { m_Camera.posV = posV; }		// 視点の設定
	void SetPosR(const D3DXVECTOR3& posR) { m_Camera.posR = posR; }		// 注視点の設定
	void SetRot(const D3DXVECTOR3& rot) { m_Camera.rot = rot; }			// 角度の設定
	void SetDistance(float fDistance) { m_Camera.fDistance = fDistance; }	// 距離の設定

	const D3DXVECTOR3& GetPosV(void) const { return m_Camera.posV; }				// 視点の取得
	const D3DXVECTOR3& GetPosR(void) const { return m_Camera.posR; }				// 注視点の取得
	const D3DXVECTOR3& GetRot(void) const { return m_Camera.rot; }					// 角度の取得
	float GetDistance(void) const { return m_Camera.fDistance; }					// 距離の取得
	const D3DXMATRIX& GetView(void) const { return m_Camera.mtxView; }				// ビューマトリックスの取得
	const D3DXMATRIX& GetProjection(void) const { return m_Camera.mtxProjection; }	// プロジェクションマトリックスの取得

private:

	//*************************
	// 定数バッファ構造体 
	//*************************
	struct CameraBuffer
	{
		D3DXMATRIX mtxView;			// ビュー行列
		D3DXMATRIX mtxProjection;	// プロジェクション行列
	};
	static_assert(sizeof(CameraBuffer) % 16 == 0, "定数バッファのサイズは16の倍数にする");

	void UpdateMatrix(void);		// 行列の計算
	void CalcRotFromPos(void);		// 視点と注視点から角度と距離を求める
	void RemoveEndSystem(void);		// 終わった・外してもらうシステムを外す

	Camera m_Camera;						// カメラ情報
	ComPtr<ID3D11Buffer> m_pConstantBuffer;	// 定数バッファ
	std::vector<std::unique_ptr<CCameraSystemBase>> m_systems;	// カメラシステム
	bool m_isFreeMode;											// 自由カメラか
	bool m_isLockOn;											// ロックオン中か
	float m_fSaveDistance;										// ロックオンする前の距離
	D3DXVECTOR3 m_offset;										// 見た目だけのずれ
};
