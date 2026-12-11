//=========================================================
//
// 当たり判定の形 [ collider_shape.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "physics/collider_shape.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>

//=========================================================
// 箱
//=========================================================
ColliderShape ColliderShape::Box(const D3DXVECTOR3& halfSize, const D3DXVECTOR3& offset)
{
	ColliderShape shape;
	shape.type = TYPE_BOX;
	shape.halfSize = halfSize;
	shape.offset = offset;
	return shape;
}
//=========================================================
// 箱 ( 全体の大きさで指定 )
//=========================================================
ColliderShape ColliderShape::BoxFromSize(const D3DXVECTOR3& size, const D3DXVECTOR3& offset)
{
	return Box(size * 0.5f, offset);
}
//=========================================================
// 球
//=========================================================
ColliderShape ColliderShape::Sphere(float fRadius, const D3DXVECTOR3& offset)
{
	ColliderShape shape;
	shape.type = TYPE_SPHERE;
	shape.fRadius = fRadius;
	shape.offset = offset;
	return shape;
}
//=========================================================
// カプセル
//=========================================================
ColliderShape ColliderShape::Capsule(float fRadius, float fHalfHeight, const D3DXVECTOR3& offset)
{
	ColliderShape shape;
	shape.type = TYPE_CAPSULE;
	shape.fRadius = fRadius;
	shape.fHalfHeight = fHalfHeight;
	shape.offset = offset;
	return shape;
}
//=========================================================
// モデルの大きさに合わせる
//=========================================================
ColliderShape ColliderShape::FitModel(TYPE type)
{
	ColliderShape shape;
	shape.type = type;
	shape.isFitModel = true;
	return shape;
}
//=========================================================
// 頂点の範囲から作る
//=========================================================
ColliderShape ColliderShape::FromBounds(TYPE type, const D3DXVECTOR3& vtxMin, const D3DXVECTOR3& vtxMax, const D3DXVECTOR3& scale)
{
	// 拡大後の大きさと中心 ( 原点がどこにあっても中心に合う )
	const D3DXVECTOR3 size(
		fabsf((vtxMax.x - vtxMin.x) * scale.x),
		fabsf((vtxMax.y - vtxMin.y) * scale.y),
		fabsf((vtxMax.z - vtxMin.z) * scale.z));

	const D3DXVECTOR3 center(
		(vtxMax.x + vtxMin.x) * 0.5f * scale.x,
		(vtxMax.y + vtxMin.y) * 0.5f * scale.y,
		(vtxMax.z + vtxMin.z) * 0.5f * scale.z);

	const D3DXVECTOR3 half = size * 0.5f;

	switch (type)
	{
	case TYPE_SPHERE:
		// 一番長い辺に合わせる
		return Sphere((std::max)({ half.x, half.y, half.z }), center);

	case TYPE_CAPSULE:
	{
		// 半径は横幅、円柱部分は残りの高さ
		const float fRadius = (std::max)(half.x, half.z);
		const float fHalfHeight = half.y - fRadius;

		// 縦が短くて円柱が作れない時は球にする
		if (fHalfHeight <= 0.0f) return Sphere((std::max)(fRadius, half.y), center);

		return Capsule(fRadius, fHalfHeight, center);
	}

	case TYPE_BOX:
	default:
		return Box(half, center);
	}
}
//=========================================================
// Jolt の形を作る
//=========================================================
JPH::ShapeRefC ColliderShape::CreateJoltShape(void) const
{
	JPH::RefConst<JPH::ShapeSettings> pSettings;

	switch (type)
	{
	case TYPE_SPHERE:
		pSettings = new JPH::SphereShapeSettings(fRadius);
		break;

	case TYPE_CAPSULE:
		pSettings = new JPH::CapsuleShapeSettings(fHalfHeight, fRadius);
		break;

	case TYPE_BOX:
	default:
	{
		// 角の丸みは一番短い辺を超えないようにする
		const float fMinHalf = (std::min)({ halfSize.x, halfSize.y, halfSize.z });
		const float fConvexRadius = (std::min)(JPH::cDefaultConvexRadius, fMinHalf);
		pSettings = new JPH::BoxShapeSettings(JoltConverter::ToJolt(halfSize), fConvexRadius);
		break;
	}
	}

	// 中心をずらす場合は包む
	if (offset.x != 0.0f || offset.y != 0.0f || offset.z != 0.0f)
	{
		pSettings = new JPH::RotatedTranslatedShapeSettings(JoltConverter::ToJolt(offset), JPH::Quat::sIdentity(), pSettings);
	}

	JPH::ShapeSettings::ShapeResult result = pSettings->Create();
	if (result.HasError()) return nullptr;

	return result.Get();
}
