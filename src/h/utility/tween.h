//=========================================================
//
// アニメーションの共通処理 [ tween.h ]
// Author : Asuma Nishio
//
// NOTE : 開始値と目標値を決めて、フレーム数とイージングで間を埋める
//        値をどこへ入れるかは各アニメーションコンポーネントが決める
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

//*********************************************************
// アニメーションの共通処理の名前空間
//*********************************************************
namespace Tween
{
	//*************************
	// イージングの種類
	//*************************
	enum EASE
	{
		EASE_LINEAR = 0,		// 一定の速さ
		EASE_IN_SINE,			// ゆっくり始まる ( 弱め )
		EASE_OUT_SINE,			// ゆっくり終わる ( 弱め )
		EASE_INOUT_SINE,		// ゆっくり始まってゆっくり終わる ( 弱め )
		EASE_IN_QUAD,			// ゆっくり始まる
		EASE_OUT_QUAD,			// ゆっくり終わる
		EASE_INOUT_QUAD,		// ゆっくり始まってゆっくり終わる
		EASE_IN_CUBIC,			// ゆっくり始まる ( 強め )
		EASE_OUT_CUBIC,			// ゆっくり終わる ( 強め )
		EASE_INOUT_CUBIC,		// ゆっくり始まってゆっくり終わる ( 強め )
		EASE_IN_BACK,			// 一度後ろに下がってから進む
		EASE_OUT_BACK,			// 少し行き過ぎてから戻る
		EASE_INOUT_BACK,		// 下がって進み、行き過ぎて戻る
		EASE_IN_ELASTIC,		// ばねのように揺れてから進む
		EASE_OUT_ELASTIC,		// 着いた後ばねのように揺れる
		EASE_INOUT_ELASTIC,		// 始まりと終わりで揺れる
		EASE_IN_BOUNCE,			// 跳ねながら始まる
		EASE_OUT_BOUNCE,		// 着いた後に跳ねる
		EASE_INOUT_BOUNCE,		// 始まりと終わりで跳ねる
		EASE_MAX
	};

	//*************************
	// くり返しの種類
	//*************************
	enum LOOP
	{
		LOOP_NONE = 0,		// くり返さない
		LOOP_RESTART,		// 終わったら最初から
		LOOP_PINGPONG,		// 行って戻るをくり返す
		LOOP_MAX
	};

	//*************************
	// 再生の設定
	//*************************
	struct Setting
	{
		int nFrame = 60;					// 片道のフレーム数
		int nDelay = 0;						// 始まるまでの待ちフレーム数
		EASE ease = EASE_LINEAR;			// イージング
		LOOP loop = LOOP_NONE;				// くり返し
		int nLoopCount = -1;				// くり返す回数
		std::function<void(void)> onFinish;	// 終わった時に呼ぶ処理
		std::function<void(void)> onLoop;	// くり返す度に呼ぶ処理
	};

	/// <summary>
	/// イージングの計算
	/// </summary>
	/// <param name="ease">種類</param>
	/// <param name="fRate">進んだ割合 ( 0～1 )</param>
	/// <returns>補間に使う割合</returns>
	float Ease(EASE ease, float fRate);

	/// <summary>
	/// 後ろへ滑る時のイージング ( なめらかに動き出して伸び、長めに減速して止まる )
	/// </summary>
	/// <param name="fRate">進んだ割合 ( 0～1 )</param>
	/// <returns>滑った距離の割合</returns>
	inline float EaseSlide(float fRate)
	{
		// なめらかに動き出す形に、終わりへ向けてゆっくりになる形を重ねる
		return Ease(EASE_OUT_QUAD, Ease(EASE_INOUT_SINE, fRate));
	}

	//*************************
	// 値の補間 ( 型ごとに用意 )
	//*************************
	template<class T>
	inline T Lerp(const T& from, const T& to, float fRate)
	{
		return from + (to - from) * fRate;
	}

	// 向きは近い方へ回るように球面で補間する
	template<>
	inline D3DXQUATERNION Lerp(const D3DXQUATERNION& from, const D3DXQUATERNION& to, float fRate)
	{
		D3DXQUATERNION out;
		D3DXQuaternionSlerp(&out, &from, &to, fRate);
		D3DXQuaternionNormalize(&out, &out);
		return out;
	}

	//*********************************************************
	// 値を開始値から目標値へ動かすクラスを定義
	//*********************************************************
	template<class T>
	class CTween
	{
	public:

		CTween() :
			m_from{}, m_to{}, m_value{}, m_setting{},
			m_nCounter(0), m_nDelayCounter(0), m_nLoopNum(0),
			m_isPlaying(false), m_isPaused(false), m_isFinished(false), m_isReverse(false)
		{
		}

		/// <summary>
		/// 再生を始める ( 開始値も目標値も呼ぶ側が決める )
		/// </summary>
		/// <param name="from">開始値</param>
		/// <param name="to">目標値</param>
		/// <param name="setting">再生の設定</param>
		void Start(const T& from, const T& to, const Setting& setting)
		{
			m_from = from;
			m_to = to;
			m_setting = setting;
			if (m_setting.nFrame < 1) m_setting.nFrame = 1;
			if (m_setting.nDelay < 0) m_setting.nDelay = 0;
			Restart();
		}

		/// <summary>
		/// 1フレーム進める
		/// </summary>
		/// <returns>値を入れる必要がある時 true ( 再生中・待ち中 )</returns>
		bool Update(void)
		{
			if (!m_isPlaying || m_isPaused) return false;

			// 始まるまでは開始値のまま待つ
			if (m_nDelayCounter < m_setting.nDelay)
			{
				m_nDelayCounter++;
				m_value = m_from;
				return true;
			}

			m_nCounter++;

			// 片道の途中
			if (m_nCounter < m_setting.nFrame)
			{
				Calc();
				return true;
			}

			// 片道の終わり
			m_nCounter = m_setting.nFrame;
			Calc();
			FinishSegment();
			return true;
		}

		void Pause(void) { m_isPaused = true; }		// 一時停止
		void Resume(void) { m_isPaused = false; }	// 再開

		/// <summary>
		/// 最初からやり直す ( 開始値・目標値・設定はそのまま )
		/// </summary>
		void Restart(void)
		{
			m_nCounter = 0;
			m_nDelayCounter = 0;
			m_nLoopNum = 0;
			m_isPlaying = true;
			m_isPaused = false;
			m_isFinished = false;
			m_isReverse = false;
			m_value = m_from;
		}

		/// <summary>
		/// 止める
		/// </summary>
		/// <param name="isJumpToEnd">true なら目標値にしてから止める ( 終わった時の処理は呼ばない )</param>
		void Stop(bool isJumpToEnd = false)
		{
			if (isJumpToEnd) m_value = m_to;
			m_isPlaying = false;
			m_isPaused = false;
		}

		/// <summary>
		/// 片道の途中へ飛ぶ
		/// </summary>
		/// <param name="fRate">進んだ割合 ( 0～1 )</param>
		void Seek(float fRate)
		{
			if (fRate < 0.0f) fRate = 0.0f;
			if (fRate > 1.0f) fRate = 1.0f;
			m_nDelayCounter = m_setting.nDelay;
			m_nCounter = static_cast<int>(fRate * m_setting.nFrame);
			Calc();
		}

		const T& GetValue(void) const { return m_value; }	// 今の値
		const T& GetFrom(void) const { return m_from; }		// 開始値
		const T& GetTo(void) const { return m_to; }			// 目標値
		const Setting& GetSetting(void) const { return m_setting; }	// 設定

		bool IsPlaying(void) const { return m_isPlaying; }		// 再生中か ( 一時停止中も true )
		bool IsPaused(void) const { return m_isPaused; }		// 一時停止中か
		bool IsFinished(void) const { return m_isFinished; }	// 最後まで終わったか
		bool IsReverse(void) const { return m_isReverse; }		// ピンポンの戻り中か
		int GetLoopNum(void) const { return m_nLoopNum; }		// くり返した回数

		// 片道の進んだ割合 ( 0～1 )
		float GetProgress(void) const { return static_cast<float>(m_nCounter) / static_cast<float>(m_setting.nFrame); }

	private:

		// 今のフレームの値を計算する ( 戻り中は目標値から開始値へ )
		void Calc(void)
		{
			const float fRate = Ease(m_setting.ease, GetProgress());
			m_value = m_isReverse ? Lerp(m_to, m_from, fRate) : Lerp(m_from, m_to, fRate);
		}

		// 片道が終わった時
		void FinishSegment(void)
		{
			// くり返さない
			if (m_setting.loop == LOOP_NONE)
			{
				Finish();
				return;
			}

			// ピンポンの行きが終わったら戻りへ ( 往復で1回と数える )
			if (m_setting.loop == LOOP_PINGPONG && !m_isReverse)
			{
				m_isReverse = true;
				m_nCounter = 0;
				return;
			}

			// 1回分終わった
			m_nLoopNum++;
			if (m_setting.nLoopCount >= 0 && m_nLoopNum >= m_setting.nLoopCount)
			{
				Finish();
				return;
			}

			m_isReverse = false;
			m_nCounter = 0;
			if (m_setting.onLoop) m_setting.onLoop();
		}

		// 最後まで終わった時
		void Finish(void)
		{
			m_isPlaying = false;
			m_isFinished = true;

			// 中で次の再生を始めてもよいように最後に呼ぶ
			if (m_setting.onFinish) m_setting.onFinish();
		}

		T m_from;				// 開始値
		T m_to;					// 目標値
		T m_value;				// 今の値
		Setting m_setting;		// 再生の設定
		int m_nCounter;			// 片道の経過フレーム
		int m_nDelayCounter;	// 待ちの経過フレーム
		int m_nLoopNum;			// くり返した回数
		bool m_isPlaying;		// 再生中か
		bool m_isPaused;		// 一時停止中か
		bool m_isFinished;		// 最後まで終わったか
		bool m_isReverse;		// ピンポンの戻り中か
	};
}
