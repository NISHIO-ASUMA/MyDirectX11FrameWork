//=========================================================
//
// キャラクターパネルのコンポーネント [ character_panel_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/character_panel_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>
#include "component/model_view_component.h"
#include "component/polygon_2d_component.h"
#include "core/manager.h"
#include "core/renderer.h"
#include "core/texture.h"
#include "object/game_object.h"
#include "utility/tween.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace CHARACTERPANELINFO
{
	constexpr UINT PanelSlot = 11;				// シェーダーへ渡す値のスロット ( b11 )
	constexpr UINT BackSlot = 1;				// 後ろの文字のテクスチャのスロット ( t1 )
	constexpr float FrameTime = 1.0f / 60.0f;	// 1フレームの秒数
}

//=========================================================
// コンストラクタ
//=========================================================
CCharacterPanelComponent::CCharacterPanelComponent() : CCharacterPanelComponent(Desc())
{

}
//=========================================================
// コンストラクタ
//=========================================================
CCharacterPanelComponent::CCharacterPanelComponent(const Desc& desc) : CComponent(),
m_pPanelBuffer(nullptr),
m_desc(desc),
m_nBackTexIdx(-1),
m_isSelect(desc.isSelect),
m_fSelect(desc.isSelect ? 1.0f : 0.0f),
m_nTime(0)
{

}
//=========================================================
// デストラクタ
//=========================================================
CCharacterPanelComponent::~CCharacterPanelComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CCharacterPanelComponent::Init(void)
{
	// パネルにする 2D ポリゴン
	CPolygon2DComponent* pPolygon = nullptr;
	if (!GetOwner()->TryGetComponent(pPolygon)) return E_FAIL;

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();

	// シェーダーへ渡す値のバッファの生成
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(PanelBuffer);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(pRenderer->GetDevice()->CreateBuffer(&desc, nullptr, &m_pPanelBuffer))) return E_FAIL;

	// 後ろの文字の画像の登録
	if (!m_desc.backTexName.empty())
	{
		m_nBackTexIdx = CManager::GetInstance()->GetTexture()->Register(m_desc.backTexName.c_str());
	}

	// ポリゴンをパネルのシェーダーで描いてもらう ( 描く直前に、パネルの値もセットする )
	pPolygon->SetShader(pRenderer->GetShaderCharacterPanel());
	pPolygon->SetOnDraw([this](ID3D11DeviceContext* pContext) { SetShaderValue(pContext); });

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CCharacterPanelComponent::Uninit(void)
{
	// 消えた後に呼ばれないように、ポリゴンを元に戻す
	CPolygon2DComponent* pPolygon = nullptr;
	if (GetOwner()->TryGetComponent(pPolygon))
	{
		pPolygon->SetShader(nullptr);
		pPolygon->SetOnDraw(nullptr);
	}

	m_pPanelBuffer.Reset();
}
//=========================================================
// 更新処理
//=========================================================
void CCharacterPanelComponent::Update(void)
{
	// 枠の光を流す
	m_nTime++;

	// 選んだ見た目へ少しずつ近づける
	const float fMove = 1.0f / (std::max)(m_desc.nSelectFrame, 1);
	m_fSelect = std::clamp(m_fSelect + (m_isSelect ? fMove : -fMove), 0.0f, 1.0f);

	// モデルを映していれば、選んだ分だけ寄る
	CModelViewComponent* pView = nullptr;
	if (GetOwner()->TryGetComponent(pView))
	{
		pView->SetZoom(1.0f + (m_desc.fSelectZoom - 1.0f) * Tween::Ease(Tween::EASE_INOUT_SINE, m_fSelect));
	}
}
//=========================================================
// パネルの値と後ろの文字をシェーダーへセット
//=========================================================
void CCharacterPanelComponent::SetShaderValue(ID3D11DeviceContext* pContext)
{
	CPolygon2DComponent* pPolygon = nullptr;
	if (!GetOwner()->TryGetComponent(pPolygon)) return;

	// 後ろの文字の画像 ( 無ければ濃さを 0 にして見えなくする )
	ID3D11ShaderResourceView* pBack = CManager::GetInstance()->GetTexture()->GetAddress(m_nBackTexIdx);
	const float fBackAlpha = pBack ? m_desc.fBackAlpha : 0.0f;
	pContext->PSSetShaderResources(CHARACTERPANELINFO::BackSlot, 1, &pBack);

	// シェーダーへ渡す値を詰める
	PanelBuffer buffer = {};
	buffer.topCol = m_desc.topCol;
	buffer.bottomCol = m_desc.bottomCol;
	buffer.lineCol = m_desc.lineCol;
	buffer.size = pPolygon->GetSize();
	buffer.fSlant = m_desc.fSlant;
	buffer.fCut = m_desc.fCut;
	buffer.fLineWidth = m_desc.fLineWidth;
	buffer.fNameHeight = m_desc.fNameHeight;
	buffer.fBackAlpha = fBackAlpha;
	buffer.fTime = m_nTime * CHARACTERPANELINFO::FrameTime;
	buffer.fSelect = m_fSelect;
	pContext->UpdateSubresource(m_pPanelBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	// ピクセルシェーダーの b11 へセット
	ID3D11Buffer* pBuffer = m_pPanelBuffer.Get();
	pContext->PSSetConstantBuffers(CHARACTERPANELINFO::PanelSlot, 1, &pBuffer);
}
