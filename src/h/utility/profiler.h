//=========================================================
//
// 処理時間の計測 [ profiler.h ]
// Author : Asuma Nishio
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
#include <vector>

//*********************************************************
// 処理時間の計測クラスを定義
// ( 区間ごとの時間をためて、なめらかにした値を F1 に出す )
//*********************************************************
class CProfiler final
{
public:

	//*************************
	// 区間の計測 ( 作ってから消えるまでの時間を測る )
	//*************************
	class CScope
	{
	public:
		explicit CScope(const char* pName);
		~CScope();

		// コピー禁止
		CScope(const CScope&) = delete;
		CScope& operator=(const CScope&) = delete;

	private:
		const char* m_pName;	// 区間の名前
		LARGE_INTEGER m_start;	// 測り始めた時刻
	};

	void NewFrame(void);							// 1フレームの区切り ( 毎フレーム最初に呼ぶ )
	void Add(const char* pName, double dTimeMs);	// 区間の時間を足す
	void Print(void) const;							// デバッグ表示に出す

	double GetTime(void) const;						// 今の時刻 ( ms )

	static CProfiler* GetInstance(void)
	{
		static CProfiler Instance;
		return &Instance;
	}

private:

	CProfiler();
	~CProfiler();

	// コピー禁止
	CProfiler(const CProfiler&) = delete;
	CProfiler& operator=(const CProfiler&) = delete;

	//*************************
	// 区間の情報
	//*************************
	struct SECTION
	{
		std::string name;		// 名前
		double dCurrent;		// このフレームの時間
		double dAverage;		// なめらかにした時間
		double dPeak;			// 今の区切りで一番重かった時間
		double dShowPeak;		// 前の区切りで一番重かった時間 ( 表示用 )
	};

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr double SMOOTH = 0.1;	// 新しい値をどれだけ混ぜるか ( 小さいほど落ち着く )
		static constexpr int PEAK_FRAME = 60;	// 一番重かった時間をとるフレーム数 ( 約1秒 )
	};

	std::vector<SECTION> m_sections;	// 区間の一覧 ( 最初に測った順 )
	double m_dFrequency;				// 1msあたりのカウント
	double m_dLastFrame;				// 前のフレームの区切りの時刻
	double m_dFrameAverage;				// なめらかにした1フレームの時間
	double m_dFramePeak;				// 今の区切りで一番重かった1フレーム
	double m_dShowFramePeak;			// 前の区切りで一番重かった1フレーム ( 表示用 )
	int m_nPeakCounter;					// 区切りまでのフレーム数
};
