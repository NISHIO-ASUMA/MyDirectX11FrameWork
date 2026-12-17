//=========================================================
//
// 連番画像のコマ送りコンポーネント [ sprite_anim_component.h ]
// Author : Asuma Nishio
//
// NOTE : マス目に並べた画像の表示するマスを順番に切り替える ( ビルボード用 )
//        マスの番号は左上から右へ、端まで行ったら次の段へ進む
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <functional>
#include "component/component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CBillboardComponent;

//*********************************************************
// コマ送りコンポーネントクラスを定義
//*********************************************************
class CSpriteAnimComponent : public CComponent
{
public:

	//*************************
	// 最後のコマの後どうするか
	//*************************
	enum END
	{
		END_LOOP = 0,	// 最初のコマに戻ってくり返す
		END_STOP,		// 最後のコマで止める
		END_DEATH,		// オブジェクトを消す
		END_MAX
	};

	/// <summary>
	/// 生成処理
	/// </summary>
	/// <param name="nDivX">横のマスの数</param>
	/// <param name="nDivY">縦のマスの数</param>
	/// <param name="nInterval">1コマを表示するフレーム数</param>
	/// <param name="end">最後のコマの後どうするか</param>
	/// <param name="nNumFrame">使うコマの数 ( 0 で全部のマス )</param>
	CSpriteAnimComponent(int nDivX, int nDivY, int nInterval = 4, END end = END_LOOP, int nNumFrame = 0);
	~CSpriteAnimComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	void Play(void) { m_isPlaying = true; }			// 今のコマから再生
	void Stop(void) { m_isPlaying = false; }		// 今のコマで止める
	void Restart(void);								// 最初のコマから再生し直す
	void SetFrame(int nFrame);						// 表示するコマを決める
	void SetInterval(int nInterval);				// 1コマを表示するフレーム数の設定
	void SetEnd(END end) { m_end = end; }			// 最後のコマの後どうするかの設定
	void SetOnFinish(std::function<void(void)> onFinish) { m_onFinish = std::move(onFinish); }	// 最後まで行った時の処理

	int GetFrame(void) const { return m_nFrame; }			// 今のコマ
	int GetNumFrame(void) const { return m_nNumFrame; }		// コマの数
	bool IsPlaying(void) const { return m_isPlaying; }		// 再生中か
	bool IsFinished(void) const { return m_isFinished; }	// 最後まで行って止まったか

private:

	void Apply(void);	// 今のコマをビルボードへ書き込む

	std::function<void(void)> m_onFinish;	// 最後まで行った時の処理
	CBillboardComponent* m_pBillboard;		// 書き込む相手
	END m_end;								// 最後のコマの後どうするか
	int m_nDivX;							// 横のマスの数
	int m_nDivY;							// 縦のマスの数
	int m_nNumFrame;						// コマの数
	int m_nInterval;						// 1コマを表示するフレーム数
	int m_nFrame;							// 今のコマ
	int m_nCounter;							// 今のコマを表示しているフレーム数
	bool m_isPlaying;						// 再生中か
	bool m_isFinished;						// 最後まで行って止まったか
};
