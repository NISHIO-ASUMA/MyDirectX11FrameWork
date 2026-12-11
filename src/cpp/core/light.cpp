//=========================================================
//
// ライト処理 [ light.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/light.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace LIGHTINFO
{
	constexpr UINT BufferSlot = 2;	// 定数バッファのスロット

	// ライトの向き
	const D3DXVECTOR3 InitDir[CLight::NUMLIGHT] =
	{
		D3DXVECTOR3(0.13f, -0.53f, 0.76f),
		D3DXVECTOR3(-0.23f, -0.78f, -0.56f),
		D3DXVECTOR3(-0.11f, 0.25f, 0.92f),
	};
}

//=========================================================
// コンストラクタ
//=========================================================
CLight::CLight() : m_aDir{},
m_aDiffuse{},
m_ambient{},
m_pConstantBuffer(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CLight::~CLight()
{
	Uninit();
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CLight::Init(ID3D11Device* pDevice)
{
	if (pDevice == nullptr) return E_FAIL;

	// 初期値の設定
	SetDefault();

	// 定数バッファの設定
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(LightBuffer);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

	// 定数バッファの生成
	if (FAILED(pDevice->CreateBuffer(&desc, nullptr, &m_pConstantBuffer)))
	{
		MessageBox(nullptr, TEXT("ライトの定数バッファの生成に失敗しました"), TEXT("エラー"), MB_OK | MB_ICONERROR);
		return E_FAIL;
	}

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CLight::Uninit(void)
{
	m_pConstantBuffer.Reset();
}
//=========================================================
// 更新処理
//=========================================================
void CLight::Update(void)
{

}
//=========================================================
// ライトをセット
//=========================================================
void CLight::SetLight(ID3D11DeviceContext* pContext)
{
	if (pContext == nullptr || !m_pConstantBuffer) return;

	// 定数バッファ用に詰める
	LightBuffer buffer;
	for (int nCnt = 0; nCnt < NUMLIGHT; nCnt++)
	{
		buffer.aDir[nCnt] = D3DXVECTOR4(m_aDir[nCnt].x, m_aDir[nCnt].y, m_aDir[nCnt].z, 0.0f);
		buffer.aDiffuse[nCnt] = m_aDiffuse[nCnt];
	}
	buffer.ambient = m_ambient;

	// 定数バッファへ書き込み
	pContext->UpdateSubresource(m_pConstantBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	// ピクセルシェーダーのb2へセット
	ID3D11Buffer* pBuffer = m_pConstantBuffer.Get();
	pContext->PSSetConstantBuffers(LIGHTINFO::BufferSlot, 1, &pBuffer);
}
//=========================================================
// 全ライトの明るさを変える
//=========================================================
void CLight::ChangeLight(float fRatio)
{
	ChangeLight(D3DXCOLOR(COLOR_WHITE.r * fRatio, COLOR_WHITE.g * fRatio, COLOR_WHITE.b * fRatio, 1.0f));
}
//=========================================================
// 全ライトの色を変える
//=========================================================
void CLight::ChangeLight(const D3DXCOLOR& color)
{
	for (int nCnt = 0; nCnt < NUMLIGHT; nCnt++)
	{
		m_aDiffuse[nCnt] = color;
	}
}
//=========================================================
// 初期状態に戻す
//=========================================================
void CLight::Reset(void)
{
	SetDefault();
}
//=========================================================
// 初期値の設定
//=========================================================
void CLight::SetDefault(void)
{
	for (int nCnt = 0; nCnt < NUMLIGHT; nCnt++)
	{
		// 向きは正規化しておく
		D3DXVec3Normalize(&m_aDir[nCnt], &LIGHTINFO::InitDir[nCnt]);

		// 色は白
		m_aDiffuse[nCnt] = COLOR_WHITE;
	}

	// 環境光は無し
	m_ambient = D3DXCOLOR(0.0f, 0.0f, 0.0f, 0.0f);
}
