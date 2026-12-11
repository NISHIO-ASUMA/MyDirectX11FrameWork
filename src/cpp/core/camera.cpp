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
#include "core/input.h"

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
	constexpr float MAX_VIEWUP = 3.0f;			// カメラの角度制限値 ( 上 )
	constexpr float MAX_VIEWDOWN = 0.1f;		// カメラの角度制限値 ( 下 )
	constexpr float MOUSE_SPEED = 0.01f;		// マウスの回転の速さ
	constexpr float WHEEL_SPEED = 20.0f;		// ホイール1目盛りで動く距離
	constexpr float MIN_DISTANCE = 50.0f;		// 一番近づける距離

	const D3DXVECTOR3 InitPos = { 0.0f, 800.0f, -500.0f };		// カメラ初期座標
	const D3DXVECTOR3 InitVecU = { 0.0f, 1.0f, 0.0f };			// 上方向ベクトル
}

//=========================================================
// コンストラクタ
//=========================================================
CCamera::CCamera() : m_Camera{},
m_pConstantBuffer(nullptr)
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

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CCamera::Uninit(void)
{
	// 定数バッファの破棄
	m_pConstantBuffer.Reset();
}
//=========================================================
// 更新処理
//=========================================================
void CCamera::Update(void)
{
#ifdef _DEBUG
	// マウスでのカメラ操作
	CInputMouse* pMouse = CManager::GetInstance()->GetMouse();
	if (pMouse)
	{
		MouseView(pMouse);
		WheelMouse(pMouse->GetWheel());
	}
#endif // _DEBUG

	// 角度の正規化
	if (m_Camera.rot.y > D3DX_PI)
	{
		m_Camera.rot.y -= CAMERAINFO::NorRot;
	}
	else if (m_Camera.rot.y < -D3DX_PI)
	{
		m_Camera.rot.y += CAMERAINFO::NorRot;
	}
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
	// ビューマトリックスの作成
	D3DXMatrixLookAtLH(&m_Camera.mtxView,
		&m_Camera.posV,
		&m_Camera.posR,
		&m_Camera.vecU);

	// プロジェクションマトリックスの作成
	D3DXMatrixPerspectiveFovLH(&m_Camera.mtxProjection,
		CAMERAINFO::Fov,
		static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT),
		CAMERAINFO::Near,
		CAMERAINFO::Far);
}
//=========================================================
// マウス操作の視点移動
//=========================================================
void CCamera::MouseView(CInputMouse* pMouse)
{
	if (pMouse == nullptr) return;

	// 左のALT押しているときのみ
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr || !pKeyboard->GetPress(DIK_LALT)) return;

	// 左クリック
	const bool isLeft = pMouse->GetPress(CInputMouse::MOUSE_LEFT);
	const bool isRight = pMouse->GetPress(CInputMouse::MOUSE_RIGHT);
	if (!isLeft && !isRight) return;

	// マウスの移動量から回転量を更新
	const D3DXVECTOR2 move = pMouse->GetMouseVelocity();
	m_Camera.rot.y += move.x * CAMERAINFO::MOUSE_SPEED;
	m_Camera.rot.x += move.y * CAMERAINFO::MOUSE_SPEED;

	// 上下の回転を制限
	if (m_Camera.rot.x > CAMERAINFO::MAX_VIEWUP) m_Camera.rot.x = CAMERAINFO::MAX_VIEWUP;
	if (m_Camera.rot.x < CAMERAINFO::MAX_VIEWDOWN) m_Camera.rot.x = CAMERAINFO::MAX_VIEWDOWN;

	// 横の回転の正規化
	if (m_Camera.rot.y > D3DX_PI)
	{
		m_Camera.rot.y -= CAMERAINFO::NorRot;
	}
	else if (m_Camera.rot.y < -D3DX_PI)
	{
		m_Camera.rot.y += CAMERAINFO::NorRot;
	}

	// 座標を更新
	if (isLeft)
	{
		UpdatePosV();
	}
	else
	{
		UpdatePosR();
	}
}
//=========================================================
// マウスホイール処理
//=========================================================
void CCamera::WheelMouse(int nDelta)
{
	if (nDelta == 0) return;

	// 距離の計算
	m_Camera.fDistance -= CAMERAINFO::WHEEL_SPEED * (static_cast<float>(nDelta) / static_cast<float>(WHEEL_DELTA));

	// 近づきすぎないようにする
	if (m_Camera.fDistance < CAMERAINFO::MIN_DISTANCE)
	{
		m_Camera.fDistance = CAMERAINFO::MIN_DISTANCE;
	}

	// 注視点はそのままで視点を動かす
	UpdatePosV();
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
//=========================================================
// 視点を求める
//=========================================================
void CCamera::UpdatePosV(void)
{
	m_Camera.posV.x = m_Camera.posR.x - sinf(m_Camera.rot.x) * sinf(m_Camera.rot.y) * m_Camera.fDistance;
	m_Camera.posV.y = m_Camera.posR.y - cosf(m_Camera.rot.x) * m_Camera.fDistance;
	m_Camera.posV.z = m_Camera.posR.z - sinf(m_Camera.rot.x) * cosf(m_Camera.rot.y) * m_Camera.fDistance;
}
//=========================================================
// 注視点を求める
//=========================================================
void CCamera::UpdatePosR(void)
{
	m_Camera.posR.x = m_Camera.posV.x + sinf(m_Camera.rot.x) * sinf(m_Camera.rot.y) * m_Camera.fDistance;
	m_Camera.posR.y = m_Camera.posV.y + cosf(m_Camera.rot.x) * m_Camera.fDistance;
	m_Camera.posR.z = m_Camera.posV.z + sinf(m_Camera.rot.x) * cosf(m_Camera.rot.y) * m_Camera.fDistance;
}
