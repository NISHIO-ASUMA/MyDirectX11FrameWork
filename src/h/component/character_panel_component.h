//=========================================================
//
// キャラクターパネルのコンポーネント [ character_panel_component.h ]
// Author : Asuma Nishio
//
// NOTE : 2D ポリゴンを、斜めに切り抜いた光る枠のパネルにする
//        CModelViewComponent と一緒に付けると、パネルの中にモデルが映る
//        ( パネルの色 → 後ろの文字 → モデル → 名前の帯 → 枠 の順に重なる )
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <string>
#include "component/component.h"

//*********************************************************
// キャラクターパネルコンポーネントクラスを定義
//*********************************************************
class CCharacterPanelComponent : public CComponent
{
public:

	//*************************
	// 見た目の設定
	//*************************
	struct Desc
	{
		D3DXCOLOR topCol = D3DXCOLOR(0.05f, 0.14f, 0.30f, 1.0f);		// パネルの上の色
		D3DXCOLOR bottomCol = D3DXCOLOR(0.015f, 0.03f, 0.07f, 1.0f);	// パネルの下の色
		D3DXCOLOR lineCol = D3DXCOLOR(0.45f, 0.8f, 1.0f, 1.0f);			// 枠と光の色
		float fSlant = 110.0f;		// 上と下で横にずれる長さ ( 大きいほど斜め。0 でまっすぐ )
		float fCut = 34.0f;			// 左上と右下の角を切り落とす長さ
		float fLineWidth = 2.5f;	// 枠の線の太さ
		float fNameHeight = 84.0f;	// 下の名前の帯の高さ ( 0 で帯なし )
		float fBackAlpha = 0.14f;	// 後ろの大きい文字の濃さ
		int nSelectFrame = 16;		// 選んだ・外した時に、見た目が変わりきるまでの時間
		float fSelectZoom = 1.12f;	// 選んだ時にモデルへ寄る強さ ( 1 で寄らない )
		bool isSelect = true;		// 最初から選ばれた見た目にするか
		std::string backTexName;	// 後ろの大きい文字の画像 ( 黒い背景に白い文字。空なら無し )
	};

	CCharacterPanelComponent();
	explicit CCharacterPanelComponent(const Desc& desc);
	~CCharacterPanelComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	void SetSelect(bool isSelect) { m_isSelect = isSelect; }			// 選んでいるかの設定 ( 選ぶと明るくなって、モデルに少し寄る )
	bool IsSelect(void) const { return m_isSelect; }					// 選んでいるか
	void SetLineColor(const D3DXCOLOR& col) { m_desc.lineCol = col; }	// 枠と光の色の設定
	const Desc& GetDesc(void) const { return m_desc; }					// 見た目の取得

private:

	//*************************
	// シェーダーへ渡す値
	//*************************
	struct PanelBuffer
	{
		D3DXCOLOR topCol;		// パネルの上の色
		D3DXCOLOR bottomCol;	// パネルの下の色
		D3DXCOLOR lineCol;		// 枠と光の色
		D3DXVECTOR2 size;		// 四角形の大きさ
		float fSlant;			// 斜めの長さ
		float fCut;				// 角を切り落とす長さ
		float fLineWidth;		// 枠の線の太さ
		float fNameHeight;		// 名前の帯の高さ
		float fBackAlpha;		// 後ろの文字の濃さ
		float fTime;			// 経った秒数
		float fSelect;			// 選んだ見た目の割合
		float fPadding[3];		// 16バイトに合わせる
	};
	static_assert(sizeof(PanelBuffer) % 16 == 0, "定数バッファのサイズは16の倍数にする");

	void SetShaderValue(ID3D11DeviceContext* pContext);	// パネルの値と後ろの文字をシェーダーへセット

	ComPtr<ID3D11Buffer> m_pPanelBuffer;	// シェーダーへ渡す値のバッファ
	Desc m_desc;							// 見た目の設定
	int m_nBackTexIdx;						// 後ろの文字のテクスチャ番号
	bool m_isSelect;						// 選んでいるか
	float m_fSelect;						// 選んだ見た目の割合 ( 0:選んでいない ～ 1:選んでいる )
	int m_nTime;							// 作ってからのフレーム数 ( 枠の光を流すのに使う )
};
