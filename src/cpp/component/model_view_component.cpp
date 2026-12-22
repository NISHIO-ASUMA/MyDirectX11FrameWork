//=========================================================
//
// 3Dモデルを2Dに映すコンポーネント [ model_view_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/model_view_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>
#include "component/motion_component.h"
#include "component/polygon_2d_component.h"
#include "core/light.h"
#include "core/manager.h"
#include "core/shader.h"
#include "object/object_manager.h"
#include "utility/profiler.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace MODELVIEWINFO
{
	constexpr UINT CameraSlot = 0;			// カメラの定数バッファのスロット ( b0 )
	constexpr float MinSize = 1.0f;			// テクスチャの一番小さい大きさ
	constexpr float MaxSize = 4096.0f;		// テクスチャの一番大きい大きさ
}

//*********************************************************
// 静的メンバ変数
//*********************************************************
std::vector<CModelViewComponent*> CModelViewComponent::m_views;
int CModelViewComponent::m_nNextNo = 1;

//=========================================================
// コンストラクタ
//=========================================================
CModelViewComponent::CModelViewComponent() : CModelViewComponent(Desc())
{

}
//=========================================================
// コンストラクタ
//=========================================================
CModelViewComponent::CModelViewComponent(const Desc& desc) : CComponent(),
m_target(),
m_pCameraBuffer(nullptr),
m_desc(desc),
m_fZoom(1.0f),
m_nViewNo(m_nNextNo++)
{

}
//=========================================================
// デストラクタ
//=========================================================
CModelViewComponent::~CModelViewComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CModelViewComponent::Init(void)
{
	// 映した画像を貼る 2D ポリゴン ( 先に付けておく )
	CPolygon2DComponent* pPolygon = nullptr;
	if (!GetOwner()->TryGetComponent(pPolygon)) return E_FAIL;

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();

	// モデルを描くテクスチャの生成 ( 大きさはポリゴンの大きさ × 細かさ )
	const D3DXVECTOR2& size = pPolygon->GetSize();
	const float fWidth = std::clamp(size.x * m_desc.fQuality, MODELVIEWINFO::MinSize, MODELVIEWINFO::MaxSize);
	const float fHeight = std::clamp(size.y * m_desc.fQuality, MODELVIEWINFO::MinSize, MODELVIEWINFO::MaxSize);
	if (FAILED(pRenderer->CreateViewTarget(static_cast<UINT>(fWidth), static_cast<UINT>(fHeight), m_target))) return E_FAIL;

	// カメラの定数バッファの生成
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(CameraBuffer);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(pRenderer->GetDevice()->CreateBuffer(&desc, nullptr, &m_pCameraBuffer))) return E_FAIL;

	// ポリゴンにこのテクスチャを貼る
	pPolygon->SetTextureView(m_target.pSRV.Get());

	// シェーダーがまだ決まっていなければ、モデルの画像だけを描く物にする ( パネルが付いていればパネルを優先 )
	if (pPolygon->GetShader() == nullptr) pPolygon->SetShader(pRenderer->GetShaderModelView());

	// 一覧に入れる ( 描画の前に呼んでもらうため )
	m_views.push_back(this);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CModelViewComponent::Uninit(void)
{
	// 一覧から外す
	std::erase(m_views, this);

	m_pCameraBuffer.Reset();
	m_target = CRenderer::ViewTarget();
}
//=========================================================
// 更新処理
//=========================================================
void CModelViewComponent::Update(void)
{

}
//=========================================================
// 映すオブジェクトを足す
//=========================================================
void CModelViewComponent::AddObject(CGameObject* pObject)
{
	if (pObject == nullptr) return;

	// この画面の番号を付ける ( 普通の画面には描かれなくなる )
	pObject->SetViewNo(m_nViewNo);

	// モーションのパーツは別のオブジェクトなので、パーツにも付ける
	CMotionComponent* pMotion = nullptr;
	if (!pObject->TryGetComponent(pMotion)) return;

	for (int nCnt = 0; nCnt < pMotion->GetPartCount(); nCnt++)
	{
		if (CGameObject* pPart = pMotion->GetPart(nCnt)) pPart->SetViewNo(m_nViewNo);
	}
}
//=========================================================
// 全部のモデルをテクスチャに描く
//=========================================================
void CModelViewComponent::DrawAllView(void)
{
	if (m_views.empty()) return;

	CProfiler::CScope scope("モデルを2Dに映す");
	for (CModelViewComponent* pView : m_views) pView->DrawView();
}
//=========================================================
// モデルをテクスチャに描く
//=========================================================
void CModelViewComponent::DrawView(void)
{
	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	// 描画先を専用のテクスチャにする
	pRenderer->BeginView(m_target, m_desc.backCol);

	// カメラは専用の物、ライトは普通の画面と同じ物を使う
	SetCameraBuffer(pContext);
	CManager::GetInstance()->GetLight()->SetLight(pContext);
	pRenderer->GetShader3D()->Set(pContext);

	// この画面の番号が付いたオブジェクトだけ描く ( 描画先とカメラは、この後の CRenderer が元に戻す )
	CObjectManager::GetInstance()->Draw(0, CGameObject::PRIORITY_UI, m_nViewNo);
}
//=========================================================
// 専用のカメラをシェーダーへセット
//=========================================================
void CModelViewComponent::SetCameraBuffer(ID3D11DeviceContext* pContext)
{
	// ビュー行列 ( どこから、どこを見るか )
	const D3DXVECTOR3 vecU(0.0f, 1.0f, 0.0f);

	// 寄る時は、見る場所へ向かってカメラを近づける
	const D3DXVECTOR3 posV = m_desc.posR + (m_desc.posV - m_desc.posR) / (std::max)(m_fZoom, 0.1f);
	D3DXMATRIX mtxView;
	D3DXMatrixLookAtLH(&mtxView, &posV, &m_desc.posR, &vecU);

	// プロジェクション行列 ( 縦横の比をテクスチャに合わせないと、モデルが伸びて見える )
	const float fAspect = static_cast<float>(m_target.nWidth) / static_cast<float>(m_target.nHeight);
	D3DXMATRIX mtxProjection;
	D3DXMatrixPerspectiveFovLH(&mtxProjection, D3DXToRadian(m_desc.fFov), fAspect, m_desc.fNear, m_desc.fFar);

	// シェーダー用に転置して書き込み
	CameraBuffer buffer;
	D3DXMatrixTranspose(&buffer.mtxView, &mtxView);
	D3DXMatrixTranspose(&buffer.mtxProjection, &mtxProjection);
	pContext->UpdateSubresource(m_pCameraBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	// 頂点シェーダーの b0 へセット
	ID3D11Buffer* pBuffer = m_pCameraBuffer.Get();
	pContext->VSSetConstantBuffers(MODELVIEWINFO::CameraSlot, 1, &pBuffer);
}
