//=========================================================
//
// 処理時間の計測 [ profiler.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "utility/profiler.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/debugproc.h"
#include <algorithm>

//=========================================================
// 区間の計測開始
//=========================================================
CProfiler::CScope::CScope(const char* pName) : m_pName(pName), m_start{}
{
	QueryPerformanceCounter(&m_start);
}
//=========================================================
// 区間の計測終了
//=========================================================
CProfiler::CScope::~CScope()
{
	LARGE_INTEGER end;
	QueryPerformanceCounter(&end);

	CProfiler* pProfiler = CProfiler::GetInstance();
	pProfiler->Add(m_pName, static_cast<double>(end.QuadPart - m_start.QuadPart) / pProfiler->m_dFrequency);
}
//=========================================================
// コンストラクタ
//=========================================================
CProfiler::CProfiler() :
	m_sections{},
	m_dFrequency(1.0),
	m_dLastFrame(0.0),
	m_dFrameAverage(0.0),
	m_dFramePeak(0.0),
	m_dShowFramePeak(0.0),
	m_nPeakCounter(0)
{
	LARGE_INTEGER freq;
	QueryPerformanceFrequency(&freq);
	m_dFrequency = static_cast<double>(freq.QuadPart) / 1000.0;

	m_dLastFrame = GetTime();
}
//=========================================================
// デストラクタ
//=========================================================
CProfiler::~CProfiler()
{

}
//=========================================================
// 1フレームの区切り
//=========================================================
void CProfiler::NewFrame(void)
{
	// 前の区切りからの時間 ( 垂直同期の待ちも含む )
	const double dNow = GetTime();
	const double dFrame = dNow - m_dLastFrame;
	m_dLastFrame = dNow;

	m_dFrameAverage += (dFrame - m_dFrameAverage) * Config::SMOOTH;
	m_dFramePeak = (std::max)(m_dFramePeak, dFrame);

	// 区間の時間をなめらかにして、一番重かった時間を残し、次のフレーム用に0にする
	for (auto& section : m_sections)
	{
		section.dAverage += (section.dCurrent - section.dAverage) * Config::SMOOTH;
		section.dPeak = (std::max)(section.dPeak, section.dCurrent);
		section.dCurrent = 0.0;
	}

	// 区切りごとに一番重かった時間を表示用へ移す ( 一瞬の引っかかりを見つける )
	m_nPeakCounter++;
	if (m_nPeakCounter >= Config::PEAK_FRAME)
	{
		m_nPeakCounter = 0;
		m_dShowFramePeak = m_dFramePeak;
		m_dFramePeak = 0.0;

		for (auto& section : m_sections)
		{
			section.dShowPeak = section.dPeak;
			section.dPeak = 0.0;
		}
	}
}
//=========================================================
// 区間の時間を足す
//=========================================================
void CProfiler::Add(const char* pName, double dTimeMs)
{
	if (pName == nullptr) return;

	// 同じ名前があれば足す ( 1フレームに何回測ってもよい )
	for (auto& section : m_sections)
	{
		if (section.name == pName)
		{
			section.dCurrent += dTimeMs;
			return;
		}
	}

	m_sections.push_back(SECTION{ pName, dTimeMs, dTimeMs, 0.0, 0.0 });
}
//=========================================================
// デバッグ表示に出す
//=========================================================
void CProfiler::Print(void) const
{
	CDebugproc* pDebug = CDebugproc::GetInstance();

	const double dFps = (m_dFrameAverage > 0.0) ? 1000.0 / m_dFrameAverage : 0.0;
	pDebug->Print("[TIME] 1フレーム:%.2fms ( %.1f FPS ) 最大:%.2fms\n", m_dFrameAverage, dFps, m_dShowFramePeak);

	for (const auto& section : m_sections)
	{
		pDebug->Print("  %s : %.2fms 最大:%.2fms\n", section.name.c_str(), section.dAverage, section.dShowPeak);
	}
}
//=========================================================
// 今の時刻
//=========================================================
double CProfiler::GetTime(void) const
{
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	return static_cast<double>(now.QuadPart) / m_dFrequency;
}