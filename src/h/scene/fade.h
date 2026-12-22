//=========================================================
//
// 画面切り替え処理 [ fade.h ]
// Author : Asuma Nishio
//
// NOTE : 斬撃で画面を割って、次のシーンに切り替える
//        使い方 : SetFade に次のシーンを渡すだけ
//        流れ   : 閉じる ( FADE_OUT ) → ロード画面 ( FADE_LOAD ) → シーン切り替え → 開く ( FADE_IN )
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/renderer.h"
#include "scene/load_list.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CScene;
class CShader;
class CLoadingScreen;

//*********************************************************
// 画面切り替えクラスを定義
//*********************************************************
class CFade final
{
public:

	//**********************
	// 切り替えの状態
	//**********************
	enum FADE
	{
		FADE_NONE,	// 何もしていない ( 普通に画面が見えている )
		FADE_IN,	// 画面を開いている ( 次のシーンが見えてくる )
		FADE_OUT,	// 画面を閉じている ( 今のシーンが割れていく )
		FADE_LOAD,	// ロード画面を出している
		FADE_MAX
	};

	//**********************
	// 斬撃の見た目と時間
	//**********************
	struct Desc
	{
		int nCutFrame = 20;											// 光の線が走る時間 ( フレーム数 )
		int nOutFrame = 80;											// 閉じる時に、画面が割れて離れる時間 ( フレーム数 )
		int nInFrame = 110;											// 開く時に、黒が割れて離れる時間 ( フレーム数 )
		float fOutAngle = -25.0f;									// 閉じる時の線の角度 ( 度。マイナスで右上がり )
		float fInAngle = 25.0f;										// 開く時の線の角度 ( 度 )
		float fLineWidth = 0.02f;									// 線の太さ ( 画面の高さを1とした長さ )
		float fSlide = 0.35f;										// 割れた画面が線に沿ってずれる長さ
		D3DXCOLOR lineCol = D3DXCOLOR(0.45f, 0.8f, 1.0f, 1.0f);		// 線の光の色
		D3DXCOLOR backCol = D3DXCOLOR(0.01f, 0.015f, 0.03f, 1.0f);	// 閉じた時の背景の色
	};

	CFade();
	~CFade();

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	/// <summary>
	/// 画面を閉じてからシーンを切り替える ( 切り替え中に呼んでも無視する )
	/// </summary>
	/// <param name="pNewScene">次のシーン</param>
	void SetFade(std::unique_ptr<CScene> pNewScene);

	void SetDesc(const Desc& desc) { m_desc = desc; }	// 見た目と時間の変更

	FADE GetFade(void) const { return m_fade; }			// 今の状態の取得
	bool IsLoading(void) const { return m_fade == FADE_LOAD; }	// ロード画面を出しているか
	const Desc& GetDesc(void) const { return m_desc; }	// 見た目と時間の取得

private:

	//**********************
	// シェーダーへ渡す値
	//**********************
	struct SlashBuffer
	{
		D3DXCOLOR lineCol;		// 光の線の色
		D3DXCOLOR backCol;		// 背景の色
		D3DXVECTOR2 lineDir;	// 線の向き
		float fCutRate;			// 斬る段階の進み具合
		float fOpenRate;		// 割る段階の進み具合
		float fLineWidth;		// 線の太さ
		float fSlide;			// ずれる長さ
		float fIsOpen;			// 0 : 閉じる / 1 : 開く
		float fPadding;			// 16バイトに合わせる
	};
	static_assert(sizeof(SlashBuffer) % 16 == 0, "定数バッファのサイズは16の倍数にする");

	bool CopyBackBuffer(void);										// 今の画面をテクスチャに写し取る
	void StartLoad(void);											// 次のシーンの読み込みを始める
	void UpdateLoad(void);											// 少しずつ読み込む
	void ChangeScene(void);											// シーンを切り替えて、画面を開き始める
	int GetSplitFrame(void) const { return m_fade == FADE_IN ? m_desc.nInFrame : m_desc.nOutFrame; }	// 割れて離れる時間
	int GetEndFrame(void) const { return m_desc.nCutFrame + GetSplitFrame(); }		// 斬り始めてから終わるまでの時間

	std::unique_ptr<CShader> m_pShader;		// 斬撃のシェーダー
	ComPtr<ID3D11Buffer> m_pSlashBuffer;	// シェーダーへ渡す値のバッファ
	CRenderer::ScreenTarget m_screen;		// 写し取った画面
	std::unique_ptr<CLoadingScreen> m_pLoading;	// ロード画面
	CLoadList m_loadList;					// 次のシーンの読み込みリスト
	std::unique_ptr<CScene> m_pScene;		// 次のシーン ( 閉じ終わるまで預かる )
	Desc m_desc;							// 見た目と時間
	FADE m_fade;							// 今の状態
	int m_nTime;							// 今の状態になってからのフレーム数
	bool m_isFirst;							// 起動してから最初の切り替えか
};
