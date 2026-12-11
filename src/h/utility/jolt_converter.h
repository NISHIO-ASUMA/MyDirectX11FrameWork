//=========================================================
//
// JoltPhysicsとの型変換処理 [ jolt_converter.h ]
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
#include <Jolt/Jolt.h>
#include <Jolt/Math/Vec3.h>
#include <Jolt/Math/Quat.h>
#include <Jolt/Math/Mat44.h>
#include <Jolt/Math/Real.h>

//*********************************************************
// 変換関数の空間定義
//*********************************************************
namespace JoltConverter
{
	//=====================================================
	// D3DX → Jolt
	//=====================================================

	// 方向と速度など
	inline JPH::Vec3 ToJolt(const D3DXVECTOR3& v)
	{
		return JPH::Vec3(v.x, v.y, v.z);
	}

	// 位置
	inline JPH::RVec3 ToJoltPos(const D3DXVECTOR3& v)
	{
		return JPH::RVec3(v.x, v.y, v.z);
	}

	// 回転
	inline JPH::Quat ToJolt(const D3DXQUATERNION& q)
	{
		return JPH::Quat(q.x, q.y, q.z, q.w).Normalized();
	}

	//=====================================================
	// Jolt → D3DX
	//=====================================================

	// 方向と速度など
	inline D3DXVECTOR3 ToD3DX(const JPH::Vec3& v)
	{
		return D3DXVECTOR3(v.GetX(), v.GetY(), v.GetZ());
	}

#ifdef JPH_DOUBLE_PRECISION
	// 位置
	inline D3DXVECTOR3 ToD3DX(const JPH::RVec3& v)
	{
		return D3DXVECTOR3(static_cast<float>(v.GetX()), static_cast<float>(v.GetY()), static_cast<float>(v.GetZ()));
	}
#endif

	// 回転
	inline D3DXQUATERNION ToD3DX(const JPH::Quat& q)
	{
		return D3DXQUATERNION(q.GetX(), q.GetY(), q.GetZ(), q.GetW());
	}

	// 行列
	inline D3DXMATRIX ToD3DX(const JPH::RMat44& m)
	{
		const JPH::Mat44 rot = m.GetRotation();
		const D3DXVECTOR3 pos = ToD3DX(m.GetTranslation());

		D3DXMATRIX out;
		for (JPH::uint nRow = 0; nRow < 3; nRow++)
		{
			const JPH::Vec4 axis = rot.GetColumn4(nRow);
			out.m[nRow][0] = axis.GetX();
			out.m[nRow][1] = axis.GetY();
			out.m[nRow][2] = axis.GetZ();
			out.m[nRow][3] = 0.0f;
		}

		out.m[3][0] = pos.x;
		out.m[3][1] = pos.y;
		out.m[3][2] = pos.z;
		out.m[3][3] = 1.0f;

		return out;
	}
}