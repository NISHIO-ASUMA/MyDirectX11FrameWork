//=========================================================
//
// 連番画像のコマ送りコンポーネント [ sprite_anim_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/sprite_anim_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "component/billboard_component.h"

//=========================================================
// コンストラクタ
//=========================================================
CSpriteAnimComponent::CSpriteAnimComponent(int nDivX, int nDivY, int nInterval, END end, int nNumFrame) : CComponent(),
m_onFinish(nullptr),
m_pBillboard(nullptr),
m_end(end),
m_nDivX(nDivX),
m_nDivY(nDivY),
m_nNumFrame(nNumFrame),
m_nInterval((std::max)(1, nInterval)),
m_nFrame(0),
m_nCounter(0),
m_isPlaying(true),
m_isFinished(false)
{
	// 描画より前に UV を決める
	SetPriority(PRIORITY_PRETRANSFORM);
}
//=========================================================
// デストラクタ
//=========================================================
CSpriteAnimComponent::~CSpriteAnimComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CSpriteAnimComponent::Init(void)
{
	if (!GetOwner()->TryGetComponent(m_pBillboard))
	{
		OutputDebugStringA("[CSpriteAnimComponent] CBillboardComponent を先に付けてください\n");
		return E_FAIL;
	}

	if (m_nDivX <= 0 || m_nDivY <= 0)
	{
		OutputDebugStringA("[CSpriteAnimComponent] マスの数は1以上にしてください\n");
		return E_FAIL;
	}

	// コマの数 ( 0 や多すぎる時は全部のマス )
	const int nMax = m_nDivX * m_nDivY;
	if (m_nNumFrame <= 0 || m_nNumFrame > nMax) m_nNumFrame = nMax;

	// 最初のコマを出しておく
	Apply();

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CSpriteAnimComponent::Uninit(void)
{
	m_onFinish = nullptr;
	m_pBillboard = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CSpriteAnimComponent::Update(void)
{
	if (!m_isPlaying) return;

	// 1コマの時間が経つまで待つ
	m_nCounter++;
	if (m_nCounter < m_nInterval) return;
	m_nCounter = 0;

	// 次のコマへ
	if (m_nFrame + 1 < m_nNumFrame)
	{
		m_nFrame++;
		Apply();
		return;
	}

	// 最後のコマまで行った
	if (m_onFinish) m_onFinish();

	switch (m_end)
	{
	case END_LOOP:
		m_nFrame = 0;
		Apply();
		break;

	case END_DEATH:
		GetOwner()->SetDeath();
		[[fallthrough]];

	case END_STOP:
	default:
		m_isPlaying = false;
		m_isFinished = true;
		break;
	}
}
//=========================================================
// 最初のコマから再生し直す
//=========================================================
void CSpriteAnimComponent::Restart(void)
{
	m_nFrame = 0;
	m_nCounter = 0;
	m_isPlaying = true;
	m_isFinished = false;
	Apply();
}
//=========================================================
// 表示するコマを決める
//=========================================================
void CSpriteAnimComponent::SetFrame(int nFrame)
{
	if (m_nNumFrame <= 0) return;

	// コマの数で回す ( マイナスも後ろから数える )
	m_nFrame = ((nFrame % m_nNumFrame) + m_nNumFrame) % m_nNumFrame;
	m_nCounter = 0;
	Apply();
}
//=========================================================
// 1コマを表示するフレーム数の設定
//=========================================================
void CSpriteAnimComponent::SetInterval(int nInterval)
{
	m_nInterval = (std::max)(1, nInterval);
}
//=========================================================
// 今のコマをビルボードへ書き込む
//=========================================================
void CSpriteAnimComponent::Apply(void)
{
	if (m_pBillboard) m_pBillboard->SetSprite(m_nDivX, m_nDivY, m_nFrame);
}
