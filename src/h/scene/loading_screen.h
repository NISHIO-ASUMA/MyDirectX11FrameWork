//=========================================================
//
// ロード画面処理 [ loading_screen.h ]
// Author : Asuma Nishio
//
// NOTE : 画面が閉じている間に出す画面。CFade が使う
//        流れ : Start → だんだん出る → 表示 → だんだん消える → IsEnd が true
//        消え始めるのは、バーが端まで行って、表示する時間も過ぎた時
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <vector>

//*********************************************************
// 前方宣言
//*********************************************************
class CShader;

//*********************************************************
// ロード画面クラスを定義
//*********************************************************
class CLoadingScreen final
{
public:

	//**********************
	// 表示する時間 ( フレーム数 )
	//**********************
	struct Desc
	{
		int nInFrame = 20;		// だんだん出てくる時間
		int nShowFrame = 120;	// 出ている時間 ( 読み込みが長ければもっと長くなる )
		int nOutFrame = 20;		// だんだん消える時間
		int nBarFrame = 40;		// バーが端から端まで動く一番短い時間 ( 一瞬で読み終わってもなめらかに伸ばす )
		int nTipsFrame = 240;	// tips の画像を次に切り替えるまでの時間
	};

	CLoadingScreen();
	~CLoadingScreen();

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);

	/// <summary>
	/// 更新処理
	/// </summary>
	/// <param name="fLoadRate">本当の読み込みの進み具合 ( 0～1 )</param>
	void Update(float fLoadRate);

	/// <summary>
	/// 描画処理
	/// </summary>
	/// <param name="lineCol">光の線の色</param>
	/// <param name="backCol">背景の色 ( 斬撃の背景と同じにすると、つなぎ目が見えない )</param>
	void Draw(const D3DXCOLOR& lineCol, const D3DXCOLOR& backCol);

	/// <summary>
	/// 最初から表示を始める
	/// </summary>
	/// <param name="isWait">true : nShowFrame の間は必ず出す / false : 読み終わったらすぐ消す</param>
	/// <param name="isTips">tips の画像を出すか ( false なら NOW LOADING とバーだけ )</param>
	void Start(bool isWait, bool isTips);

	bool IsShow(void) const { return m_nTime >= m_desc.nInFrame; }	// 全部出てきたか
	bool IsEnd(void) const;			// 全部消えて、次へ進んでいいか

	void SetDesc(const Desc& desc) { m_desc = desc; }	// 時間の変更

private:

	//**********************
	// シェーダーへ渡す値 ( loading.hlsl の LoadingBuffer と同じ並びにする )
	//**********************
	struct LoadingBuffer
	{
		D3DXCOLOR lineCol;		// 光の線の色
		D3DXCOLOR backCol;		// 背景の色
		float fScreenAlpha;		// 部品全体の濃さ
		float fTipsAlpha;		// tips の画像の濃さ
		float fProgress;		// 進み具合
		float fTime;			// 表示を始めてからの秒数
		float fTipsShow;		// tips を出すか ( 0 で枠ごと出さない )
		float fPadding[3];		// 16バイトに合わせる
	};
	static_assert(sizeof(LoadingBuffer) % 16 == 0, "定数バッファのサイズは16の倍数にする");

	float GetScreenAlpha(void) const;	// 部品全体の濃さを計算
	float GetTipsAlpha(void) const;		// tips の画像の濃さを計算

	std::unique_ptr<CShader> m_pShader;			// ロード画面のシェーダー
	ComPtr<ID3D11Buffer> m_pLoadingBuffer;		// シェーダーへ渡す値のバッファ
	std::vector<int> m_tipsTexIdx;				// tips の画像のテクスチャ番号
	int m_nTextTexIdx;							// NOW LOADING の文字のテクスチャ番号
	Desc m_desc;								// 表示する時間
	int m_nTime;								// 表示を始めてからのフレーム数
	int m_nOutTime;								// 消え始めてからのフレーム数 ( 0 ならまだ消えていない )
	int m_nTipsTime;							// 今の tips を出してからのフレーム数
	int m_nTipsIdx;								// 今出している tips の番号
	float m_fProgress;							// 画面に出しているバーの進み具合 ( 0～1 )
	bool m_isTips;								// tips の画像を出すか
	bool m_isWait;								// nShowFrame の間は必ず出すか
};
