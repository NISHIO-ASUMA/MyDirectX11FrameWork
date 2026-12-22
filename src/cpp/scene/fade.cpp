//=========================================================
//
// 画面切り替え処理 [ fade.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "scene/fade.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "core/manager.h"
#include "core/debugproc.h"
#include "core/shader.h"
#include "scene/loading_screen.h"
#include "scene/scene.h"
#include "utility/tween.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace FADEINFO
{
	constexpr UINT SlashSlot = 10;	// シェーダーへ渡す値のスロット ( b10 )
	constexpr float LoadTime = 8.0f;	// 1フレームで読み込みに使っていい時間 ( ミリ秒。1フレームは約16ミリ秒 )
	constexpr const char* ShaderFile = "data/SHADER/slash_transition.hlsl";	// 斬撃のシェーダー
}

//=========================================================
// コンストラクタ
//=========================================================
CFade::CFade() : m_pShader(nullptr),
m_pSlashBuffer(nullptr),
m_screen(),
m_pLoading(nullptr),
m_loadList(),
m_pScene(nullptr),
m_desc(),
m_fade(FADE_NONE),
m_nTime(0),
m_isFirst(true)
{

}
//=========================================================
// デストラクタ
//=========================================================
CFade::~CFade()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CFade::Init(ID3D11Device* pDevice)
{
	// 斬撃のシェーダーの読み込み
	m_pShader = std::make_unique<CShader>();
	if (FAILED(m_pShader->Init(pDevice, FADEINFO::ShaderFile))) return E_FAIL;

	// シェーダーへ渡す値のバッファの生成
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(SlashBuffer);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(pDevice->CreateBuffer(&desc, nullptr, &m_pSlashBuffer))) return E_FAIL;

	// ロード画面の生成
	m_pLoading = std::make_unique<CLoadingScreen>();
	if (FAILED(m_pLoading->Init(pDevice))) return E_FAIL;

	// 今の画面を写し取るテクスチャの生成
	return CManager::GetInstance()->GetRenderer()->CreateScreenTarget(m_screen);
}
//=========================================================
// 終了処理
//=========================================================
void CFade::Uninit(void)
{
	m_loadList.Clear();
	m_pScene.reset();

	if (m_pLoading)
	{
		m_pLoading->Uninit();
		m_pLoading.reset();
	}

	m_screen = CRenderer::ScreenTarget();
	m_pSlashBuffer.Reset();

	if (m_pShader)
	{
		m_pShader->Uninit();
		m_pShader.reset();
	}
}
//=========================================================
// 更新処理
//=========================================================
void CFade::Update(void)
{
	if (m_fade == FADE_NONE) return;

	// ロード画面を出している間
	if (m_fade == FADE_LOAD)
	{
		UpdateLoad();
		return;
	}

	// 時間を進める
	m_nTime++;

	// 最後の1枚 ( 完全に閉じた画面 ) を描いてから次へ進む
	// ( 割れかけのままロード画面に変わらないように )
	if (m_nTime <= GetEndFrame()) return;

	if (m_fade == FADE_OUT)
	{
		// 画面が完全に閉じたので、ロード画面を出して読み込みを始める
		StartLoad();
	}
	else
	{
		// 開き終わったので普通の画面に戻る
		m_fade = FADE_NONE;
	}
}
//=========================================================
// 描画処理
//=========================================================
void CFade::Draw(void)
{
	// 切り替え中だけ描く
	if (m_fade == FADE_NONE) return;

	// ロード画面を出している間は、ロード画面だけ描く
	if (m_fade == FADE_LOAD)
	{
		m_pLoading->Draw(m_desc.lineCol, m_desc.backCol);
		return;
	}

	// 今の画面を写し取る ( これを割って動かす )
	if (!CopyBackBuffer()) return;

	const bool isOpen = (m_fade == FADE_IN);

	// 始めの nCutFrame で斬って、残りの時間で割る ( それぞれ 0～1 にする )
	const float fCut = static_cast<float>(m_nTime) / (std::max)(m_desc.nCutFrame, 1);
	const float fOpen = static_cast<float>(m_nTime - m_desc.nCutFrame) / (std::max)(GetSplitFrame(), 1);

	// 閉じる時はじわっと割れ始めて一気に、開く時はゆっくり割れ始めてゆっくり止まる
	const Tween::EASE ease = isOpen ? Tween::EASE_INOUT_SINE : Tween::EASE_IN_QUAD;
	const float fAngle = D3DXToRadian(isOpen ? m_desc.fInAngle : m_desc.fOutAngle);

	// シェーダーへ渡す値を詰める
	SlashBuffer buffer = {};
	buffer.lineCol = m_desc.lineCol;
	buffer.backCol = m_desc.backCol;
	buffer.lineDir = D3DXVECTOR2(cosf(fAngle), sinf(fAngle));
	buffer.fCutRate = std::clamp(fCut, 0.0f, 1.0f);
	buffer.fOpenRate = Tween::Ease(ease, std::clamp(fOpen, 0.0f, 1.0f));
	buffer.fLineWidth = m_desc.fLineWidth;
	buffer.fSlide = m_desc.fSlide;
	buffer.fIsOpen = isOpen ? 1.0f : 0.0f;

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();
	pContext->UpdateSubresource(m_pSlashBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	// ピクセルシェーダーの b10 へセット
	ID3D11Buffer* pBuffer = m_pSlashBuffer.Get();
	pContext->PSSetConstantBuffers(FADEINFO::SlashSlot, 1, &pBuffer);

	// 画面全体を上書きで描く
	pRenderer->SetBlendState(CRenderer::BLEND_NONE);
	pRenderer->DrawFullScreen(m_screen.pSRV.Get(), m_pShader.get());
	pRenderer->SetBlendState(CRenderer::BLEND_ALPHA);
}
//=========================================================
// 画面を閉じてからシーンを切り替える
//=========================================================
void CFade::SetFade(std::unique_ptr<CScene> pNewScene)
{
	// 切り替え中なら受け付けない
	if (m_fade != FADE_NONE) return;

	// 次のシーンを預かって、画面を閉じ始める
	m_pScene = std::move(pNewScene);
	m_fade = FADE_OUT;
	m_nTime = 0;

	// 起動した時はまだ割る画面が無いので、閉じ終わった所から始める
	if (m_isFirst) m_nTime = GetEndFrame();
}
//=========================================================
// 次のシーンの読み込みを始める
//=========================================================
void CFade::StartLoad(void)
{
	m_fade = FADE_LOAD;

	// 次のシーンに、使う物をリストへ書いてもらう
	m_loadList.Clear();
	if (m_pScene) m_pScene->SetupLoad(m_loadList);

	// 起動した時は tips を出さずに、読み終わったらすぐ始める
	const bool isTips = !m_isFirst;
	const bool isWait = !m_isFirst;
	m_pLoading->Start(isWait, isTips);
	m_isFirst = false;
}
//=========================================================
// 少しずつ読み込む
//=========================================================
void CFade::UpdateLoad(void)
{
	// ロード画面が全部出てから読み始める ( 出てくる動きがカクカクしないように )
	if (m_pLoading->IsShow()) m_loadList.Update(FADEINFO::LoadTime);

	// 読み込みの確認
	CDebugproc::GetInstance()->Print("[LOAD] %d / %d 最後に読んだ物:%s\n",
		m_loadList.GetNumEnd(), m_loadList.GetNumAll(), m_loadList.GetLastName().c_str());

	// ロード画面に本当の進み具合を渡す
	m_pLoading->Update(m_loadList.GetRate());

	// ロード画面が全部消えたら次のシーンへ
	if (m_pLoading->IsEnd()) ChangeScene();
}
//=========================================================
// シーンを切り替えて、画面を開き始める
//=========================================================
void CFade::ChangeScene(void)
{
	// 画面は背景の色だけなので、読み込みで止まっても目立たない
	CManager::GetInstance()->SetScene(std::move(m_pScene));

	m_fade = FADE_IN;
	m_nTime = 0;
}
//=========================================================
// 今の画面をテクスチャに写し取る
//=========================================================
bool CFade::CopyBackBuffer(void)
{
	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	if (pRenderer->GetBackBuffer() == nullptr || m_screen.pTexture.Get() == nullptr) return false;

	// 描画先 ( バックバッファ ) の元のテクスチャを取り出して、丸ごとコピーする
	ComPtr<ID3D11Resource> pBackBuffer;
	pRenderer->GetBackBuffer()->GetResource(&pBackBuffer);
	pRenderer->GetDeviceContext()->CopyResource(m_screen.pTexture.Get(), pBackBuffer.Get());

	return true;
}
