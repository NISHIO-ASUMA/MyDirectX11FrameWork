//=========================================================
//
// 物理エンジンのログ・アサート出力 [ physics_report.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "physics/physics_report.h"
#include <cstdarg>

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	//=====================================================
	// ログ出力
	//=====================================================
	void TraceImpl(const char* inFMT, ...)
	{
		va_list list;
		va_start(list, inFMT);

		char buffer[1024];
		vsnprintf(buffer, sizeof(buffer), inFMT, list);

		va_end(list);

		OutputDebugStringA("[Jolt] ");
		OutputDebugStringA(buffer);
		OutputDebugStringA("\n");
	}

#ifdef JPH_ENABLE_ASSERTS
	//=====================================================
	// アサート出力
	//=====================================================
	bool AssertFailedImpl(const char* inExpression, const char* inMessage, const char* inFile, JPH::uint inLine)
	{
		char buffer[1024];
		snprintf(buffer, sizeof(buffer), "[Jolt] %s(%u) : %s %s\n",
			inFile, inLine, inExpression, (inMessage != nullptr) ? inMessage : "");

		OutputDebugStringA(buffer);

		return true;
	}
#endif // JPH_ENABLE_ASSERTS
}

//=========================================================
// 出力先の設定
//=========================================================
void PhysicsReport::Setup(void)
{
	JPH::Trace = TraceImpl;
	JPH_IF_ENABLE_ASSERTS(JPH::AssertFailed = AssertFailedImpl;)
}