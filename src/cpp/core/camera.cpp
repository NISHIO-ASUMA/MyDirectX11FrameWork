//=========================================================
//
// カメラ処理 [ camera.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/camera.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "core/manager.h"
#include "camera/camera_mouse_system.h"
#include "camera/camera_follow_system.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace CAMERAINFO
{
	constexpr float NorRot = D3DX_PI * 2.0f;	// 正規化値
	constexpr float Fov = D3DXToRadian(45.0f);	// 視野角
	constexpr float Near = 10.0f;				// 描画する一番近い距離
	constexpr float Far = 6000.0f;				// 描画する一番遠い距離
	constexpr UINT BufferSlot = 0;				// 定数バッファのスロット

	const D3DXVECTOR3 InitPos = { 0.0f, 800.0f, -500.0f };		// カメラ初期座標
	const D3DXVECTOR3 InitVecU = { 0.0f, 1.0f, 0.0f };			// 上方向ベクトル
}

//=========================================================
// コンストラクタ
//=========================================================
CCamera::CCamera() : m_Camera{},
m_pConstantBuffer(nullptr),
m_systems(),
m_isFreeMode(false),
m_isLockOn(false),
m_fSaveDistance(0.0f),
m_offset(VECTOR3_NULL)
{

}
//=========================================================
// デストラクタ
//=========================================================
CCamera::~CCamera()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CCamera::Init(ID3D11Device* pDevice)
{
	if (pDevice == nullptr) return E_FAIL;

	m_Camera.posV = CAMERAINFO::InitPos;	// 視点
	m_Camera.posR = VECTOR3_NULL;			// 注視点
	m_Camera.vecU = CAMERAINFO::InitVecU;	// 上方向ベクトル

	// 視点と注視点から角度と距離を求める
	CalcRotFromPos();

	// 行列を作っておく
	UpdateMatrix();

	// 定数バッファの設定
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(CameraBuffer);			// サイズ
	desc.Usage = D3D11_USAGE_DEFAULT;				// UpdateSubresource で更新する
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;	// 定数バッファとして使う
	desc.CPUAccessFlags = 0;

	// 定数バッファの生成
	if (FAILED(pDevice->CreateBuffer(&desc, nullptr, &m_pConstantBuffer)))
	{
		MessageBox(nullptr, TEXT("カメラの定数バッファの生成に失敗しました"), TEXT("エラー"), MB_OK | MB_ICONERROR);
		return E_FAIL;
	}

	// マウス操作は最初から入れておく
	CreateSystem<CCameraMouseSystem>();

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CCamera::Uninit(void)
{
	// カメラシステムを全部外す
	ClearSystem();

	// 定数バッファの破棄
	m_pConstantBuffer.Reset();
}
//=========================================================
// 更新処理
//=========================================================
void CCamera::Update(void)
{
	m_offset = VECTOR3_NULL;

	// 足した順にカメラシステムを更新
	for (const auto& pSystem : m_systems)
	{
		if (!pSystem->IsEnable() || pSystem->IsRemove()) continue;

		// 自由カメラの時はマウス操作などだけ動かす
		if (m_isFreeMode && !pSystem->IsFreeUpdate()) continue;

		pSystem->Update(m_Camera.posV, m_Camera.posR, m_Camera.rot, m_Camera.fDistance);
		m_offset += pSystem->GetOffset();
	}

	// 角度の正規化
	m_Camera.rot.y = CCameraSystemBase::NormalAngle(m_Camera.rot.y);

	// 終わったシステムを外す
	RemoveEndSystem();

	// 離れすぎなどでロックオンが外れていたら追従に戻す
	if (m_isLockOn && GetSystem<CCameraLockOnSystem>() == nullptr) EndLockOn();
}
//=========================================================
// ロックオンを始める
//=========================================================
bool CCamera::StartLockOn(CTransformComponent* pPlayer, CTransformComponent* pEnemy, const CCameraLockOnSystem::Desc& desc)
{
	// 敵を替える時は前のロックオンを外す
	RemoveSystem<CCameraLockOnSystem>();
	if (CreateSystem<CCameraLockOnSystem>(pPlayer, pEnemy, desc) == nullptr)
	{
		EndLockOn();
		return false;
	}

	// 終わった時に戻す距離を覚えておく
	if (!m_isLockOn) m_fSaveDistance = m_Camera.fDistance;

	SetSystemEnable<CCameraFollowSystem>(false);
	m_isLockOn = true;

	return true;
}
//=========================================================
// ロックオンを終わる
//=========================================================
void CCamera::EndLockOn(void)
{
	if (!m_isLockOn) return;

	RemoveSystem<CCameraLockOnSystem>();
	m_isLockOn = false;

	// 追従に戻して、距離もなめらかに戻す
	SetSystemEnable<CCameraFollowSystem>(true);
	if (CCameraFollowSystem* pFollow = GetSystem<CCameraFollowSystem>()) pFollow->ReturnDistance(m_fSaveDistance);
}
//=========================================================
// カメラシステムを足す
//=========================================================
CCameraSystemBase* CCamera::AddSystem(std::unique_ptr<CCameraSystemBase> pSystem)
{
	if (pSystem == nullptr) return nullptr;

	// 初期化できなければ足さない
	if (FAILED(pSystem->Init()))
	{
		pSystem->Uninit();
		return nullptr;
	}

	// 所有権をカメラへ移す
	CCameraSystemBase* pResult = pSystem.get();
	m_systems.push_back(std::move(pSystem));

	return pResult;
}
//=========================================================
// カメラシステムを全部外す
//=========================================================
void CCamera::ClearSystem(void)
{
	for (const auto& pSystem : m_systems)
	{
		pSystem->Uninit();
	}
	m_systems.clear();
	m_isLockOn = false;
}
//=========================================================
// 終わった・外してもらうシステムを外す
//=========================================================
void CCamera::RemoveEndSystem(void)
{
	auto itr = std::remove_if(m_systems.begin(), m_systems.end(), [](const std::unique_ptr<CCameraSystemBase>& pSystem)
	{
		if (!pSystem->IsEnd() && !pSystem->IsRemove()) return false;

		pSystem->Uninit();
		return true;
	});
	m_systems.erase(itr, m_systems.end());
}
//=========================================================
// カメラをセット
//=========================================================
void CCamera::SetCamera(ID3D11DeviceContext* pContext)
{
	if (pContext == nullptr || !m_pConstantBuffer) return;

	// 行列の計算
	UpdateMatrix();

	// シェーダー用に転置して詰める
	CameraBuffer buffer;
	D3DXMatrixTranspose(&buffer.mtxView, &m_Camera.mtxView);
	D3DXMatrixTranspose(&buffer.mtxProjection, &m_Camera.mtxProjection);

	// 定数バッファへ書き込み
	pContext->UpdateSubresource(m_pConstantBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	// 頂点シェーダへセット
	ID3D11Buffer* pBuffer = m_pConstantBuffer.Get();
	pContext->VSSetConstantBuffers(CAMERAINFO::BufferSlot, 1, &pBuffer);
}
//=========================================================
// 行列の計算
//=========================================================
void CCamera::UpdateMatrix(void)
{
	// 揺れなどのずれを足す ( 元の位置は変えない )
	const D3DXVECTOR3 posV = m_Camera.posV + m_offset;
	const D3DXVECTOR3 posR = m_Camera.posR + m_offset;

	// ビューマトリックスの作成
	D3DXMatrixLookAtLH(&m_Camera.mtxView,
		&posV,
		&posR,
		&m_Camera.vecU);

	// プロジェクションマトリックスの作成
	D3DXMatrixPerspectiveFovLH(&m_Camera.mtxProjection,
		CAMERAINFO::Fov,
		static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT),
		CAMERAINFO::Near,
		CAMERAINFO::Far);
}
//=========================================================
// 視点と注視点から角度と距離を求める
//=========================================================
void CCamera::CalcRotFromPos(void)
{
	// 視点から注視点への向き
	D3DXVECTOR3 dir = m_Camera.posR - m_Camera.posV;
	m_Camera.fDistance = D3DXVec3Length(&dir);
	if (m_Camera.fDistance <= 0.0f) return;

	dir /= m_Camera.fDistance;
	m_Camera.rot.x = acosf(dir.y);
	m_Camera.rot.y = atan2f(dir.x, dir.z);
	m_Camera.rot.z = 0.0f;
}
