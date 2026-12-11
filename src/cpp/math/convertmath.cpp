//=========================================================
//
// D3DX互換数学ライブラリ [ convertmath.cpp ]
// Author : Asuma Nishio
//
// NOTE : D3DX の関数と同じ形 ( 出力先ポインタを最初に渡し、同じポインタを返す ) で
//        中身を DirectXMath に置き換えている
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "math/convertmath.h"

//*********************************************************
// 名前空間
//*********************************************************
using namespace DirectX;

//=========================================================
// D3DXCOLOR : D3DCOLOR ( 0xAARRGGBB ) から生成
//=========================================================
D3DXCOLOR::D3DXCOLOR(D3DCOLOR argb)
{
	const float f = 1.0f / 255.0f;
	r = f * static_cast<float>(static_cast<unsigned char>(argb >> 16));
	g = f * static_cast<float>(static_cast<unsigned char>(argb >> 8));
	b = f * static_cast<float>(static_cast<unsigned char>(argb >> 0));
	a = f * static_cast<float>(static_cast<unsigned char>(argb >> 24));
}
//=========================================================
// D3DXCOLOR : D3DCOLOR へ変換
//=========================================================
D3DXCOLOR::operator D3DCOLOR () const
{
	// 0.0 ～ 1.0 を 0 ～ 255 に変換
	auto toByte = [](float v) -> DWORD {
		if (v >= 1.0f) return 0xff;
		if (v <= 0.0f) return 0x00;
		return static_cast<DWORD>(v * 255.0f + 0.5f);
		};

	return D3DCOLOR_ARGB(toByte(a), toByte(r), toByte(g), toByte(b));
}

//=========================================================
// 2Dベクトル
//=========================================================

//---------------------------------------------------------
// 長さ
//---------------------------------------------------------
float D3DXVec2Length(const D3DXVECTOR2* pV)
{
	return XMVectorGetX(XMVector2Length(pV->ToXM()));
}
//---------------------------------------------------------
// 長さの2乗
//---------------------------------------------------------
float D3DXVec2LengthSq(const D3DXVECTOR2* pV)
{
	return pV->x * pV->x + pV->y * pV->y;
}
//---------------------------------------------------------
// 内積
//---------------------------------------------------------
float D3DXVec2Dot(const D3DXVECTOR2* pV1, const D3DXVECTOR2* pV2)
{
	return pV1->x * pV2->x + pV1->y * pV2->y;
}
//---------------------------------------------------------
// 正規化
//---------------------------------------------------------
D3DXVECTOR2* D3DXVec2Normalize(D3DXVECTOR2* pOut, const D3DXVECTOR2* pV)
{
	XMStoreFloat2(pOut, XMVector2Normalize(pV->ToXM()));
	return pOut;
}

//=========================================================
// 3Dベクトル
//=========================================================

//---------------------------------------------------------
// 長さ
//---------------------------------------------------------
float D3DXVec3Length(const D3DXVECTOR3* pV)
{
	return XMVectorGetX(XMVector3Length(pV->ToXM()));
}
//---------------------------------------------------------
// 長さの2乗
//---------------------------------------------------------
float D3DXVec3LengthSq(const D3DXVECTOR3* pV)
{
	return pV->x * pV->x + pV->y * pV->y + pV->z * pV->z;
}
//---------------------------------------------------------
// 内積
//---------------------------------------------------------
float D3DXVec3Dot(const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2)
{
	return pV1->x * pV2->x + pV1->y * pV2->y + pV1->z * pV2->z;
}
//---------------------------------------------------------
// 外積
//---------------------------------------------------------
D3DXVECTOR3* D3DXVec3Cross(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2)
{
	XMStoreFloat3(pOut, XMVector3Cross(pV1->ToXM(), pV2->ToXM()));
	return pOut;
}
//---------------------------------------------------------
// 正規化 ( 長さ0のベクトルは0ベクトルが返る )
//---------------------------------------------------------
D3DXVECTOR3* D3DXVec3Normalize(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV)
{
	XMStoreFloat3(pOut, XMVector3Normalize(pV->ToXM()));
	return pOut;
}
//---------------------------------------------------------
// 加算
//---------------------------------------------------------
D3DXVECTOR3* D3DXVec3Add(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2)
{
	*pOut = *pV1 + *pV2;
	return pOut;
}
//---------------------------------------------------------
// 減算
//---------------------------------------------------------
D3DXVECTOR3* D3DXVec3Subtract(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2)
{
	*pOut = *pV1 - *pV2;
	return pOut;
}
//---------------------------------------------------------
// スケーリング
//---------------------------------------------------------
D3DXVECTOR3* D3DXVec3Scale(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV, float s)
{
	*pOut = *pV * s;
	return pOut;
}
//---------------------------------------------------------
// 線形補間
//---------------------------------------------------------
D3DXVECTOR3* D3DXVec3Lerp(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2, float s)
{
	*pOut = *pV1 + (*pV2 - *pV1) * s;
	return pOut;
}
//---------------------------------------------------------
// 座標変換 ( w = 1 として変換し、w で割る )
//---------------------------------------------------------
D3DXVECTOR3* D3DXVec3TransformCoord(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV, const D3DXMATRIX* pM)
{
	XMStoreFloat3(pOut, XMVector3TransformCoord(pV->ToXM(), pM->ToXM()));
	return pOut;
}
//---------------------------------------------------------
// 法線変換 ( 平行移動を無視する )
//---------------------------------------------------------
D3DXVECTOR3* D3DXVec3TransformNormal(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV, const D3DXMATRIX* pM)
{
	XMStoreFloat3(pOut, XMVector3TransformNormal(pV->ToXM(), pM->ToXM()));
	return pOut;
}

//=========================================================
// 行列
//=========================================================

//---------------------------------------------------------
// 単位行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixIdentity(D3DXMATRIX* pOut)
{
	XMStoreFloat4x4(pOut, XMMatrixIdentity());
	return pOut;
}
//---------------------------------------------------------
// 行列の積 ( pM1 * pM2 )
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixMultiply(D3DXMATRIX* pOut, const D3DXMATRIX* pM1, const D3DXMATRIX* pM2)
{
	XMStoreFloat4x4(pOut, XMMatrixMultiply(pM1->ToXM(), pM2->ToXM()));
	return pOut;
}
//---------------------------------------------------------
// 平行移動行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixTranslation(D3DXMATRIX* pOut, float x, float y, float z)
{
	XMStoreFloat4x4(pOut, XMMatrixTranslation(x, y, z));
	return pOut;
}
//---------------------------------------------------------
// 拡大縮小行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixScaling(D3DXMATRIX* pOut, float sx, float sy, float sz)
{
	XMStoreFloat4x4(pOut, XMMatrixScaling(sx, sy, sz));
	return pOut;
}
//---------------------------------------------------------
// X軸回転行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixRotationX(D3DXMATRIX* pOut, float angle)
{
	XMStoreFloat4x4(pOut, XMMatrixRotationX(angle));
	return pOut;
}
//---------------------------------------------------------
// Y軸回転行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixRotationY(D3DXMATRIX* pOut, float angle)
{
	XMStoreFloat4x4(pOut, XMMatrixRotationY(angle));
	return pOut;
}
//---------------------------------------------------------
// Z軸回転行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixRotationZ(D3DXMATRIX* pOut, float angle)
{
	XMStoreFloat4x4(pOut, XMMatrixRotationZ(angle));
	return pOut;
}
//---------------------------------------------------------
// ヨー・ピッチ・ロール回転行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixRotationYawPitchRoll(D3DXMATRIX* pOut, float yaw, float pitch, float roll)
{
	// NOTE : XMの引数順は ( Pitch, Yaw, Roll ) なので並びに注意
	XMStoreFloat4x4(pOut, XMMatrixRotationRollPitchYaw(pitch, yaw, roll));
	return pOut;
}
//---------------------------------------------------------
// 任意軸回転行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixRotationAxis(D3DXMATRIX* pOut, const D3DXVECTOR3* pV, float angle)
{
	XMStoreFloat4x4(pOut, XMMatrixRotationAxis(pV->ToXM(), angle));
	return pOut;
}
//---------------------------------------------------------
// クォータニオンから回転行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixRotationQuaternion(D3DXMATRIX* pOut, const D3DXQUATERNION* pQ)
{
	XMStoreFloat4x4(pOut, XMMatrixRotationQuaternion(pQ->ToXM()));
	return pOut;
}
//---------------------------------------------------------
// 転置行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixTranspose(D3DXMATRIX* pOut, const D3DXMATRIX* pM)
{
	XMStoreFloat4x4(pOut, XMMatrixTranspose(pM->ToXM()));
	return pOut;
}
//---------------------------------------------------------
// 逆行列 ( 存在しない場合は nullptr を返す : D3DXと同じ )
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixInverse(D3DXMATRIX* pOut, float* pDeterminant, const D3DXMATRIX* pM)
{
	XMVECTOR det;
	XMMATRIX inv = XMMatrixInverse(&det, pM->ToXM());
	const float fDet = XMVectorGetX(det);

	if (pDeterminant) *pDeterminant = fDet;

	if (fDet == 0.0f) return nullptr;

	XMStoreFloat4x4(pOut, inv);
	return pOut;
}
//---------------------------------------------------------
// ビュー行列 ( 左手座標系 )
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixLookAtLH(D3DXMATRIX* pOut, const D3DXVECTOR3* pEye, const D3DXVECTOR3* pAt, const D3DXVECTOR3* pUp)
{
	XMStoreFloat4x4(pOut, XMMatrixLookAtLH(pEye->ToXM(), pAt->ToXM(), pUp->ToXM()));
	return pOut;
}
//---------------------------------------------------------
// 透視投影行列 ( 左手座標系 )
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixPerspectiveFovLH(D3DXMATRIX* pOut, float fovy, float aspect, float zn, float zf)
{
	XMStoreFloat4x4(pOut, XMMatrixPerspectiveFovLH(fovy, aspect, zn, zf));
	return pOut;
}
//---------------------------------------------------------
// 平行投影行列 ( 左手座標系 )
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixOrthoLH(D3DXMATRIX* pOut, float w, float h, float zn, float zf)
{
	XMStoreFloat4x4(pOut, XMMatrixOrthographicLH(w, h, zn, zf));
	return pOut;
}
//---------------------------------------------------------
// 平行投影行列 ( 範囲指定・左手座標系 / 2D描画で使う )
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixOrthoOffCenterLH(D3DXMATRIX* pOut, float l, float r, float b, float t, float zn, float zf)
{
	XMStoreFloat4x4(pOut, XMMatrixOrthographicOffCenterLH(l, r, b, t, zn, zf));
	return pOut;
}

//=========================================================
// クォータニオン
//=========================================================

//---------------------------------------------------------
// 単位クォータニオン
//---------------------------------------------------------
D3DXQUATERNION* D3DXQuaternionIdentity(D3DXQUATERNION* pOut)
{
	XMStoreFloat4(pOut, XMQuaternionIdentity());
	return pOut;
}
//---------------------------------------------------------
// 任意軸回転
//---------------------------------------------------------
D3DXQUATERNION* D3DXQuaternionRotationAxis(D3DXQUATERNION* pOut, const D3DXVECTOR3* pV, float angle)
{
	XMStoreFloat4(pOut, XMQuaternionRotationAxis(pV->ToXM(), angle));
	return pOut;
}
//---------------------------------------------------------
// ヨー・ピッチ・ロール回転
//---------------------------------------------------------
D3DXQUATERNION* D3DXQuaternionRotationYawPitchRoll(D3DXQUATERNION* pOut, float yaw, float pitch, float roll)
{
	XMStoreFloat4(pOut, XMQuaternionRotationRollPitchYaw(pitch, yaw, roll));
	return pOut;
}
//---------------------------------------------------------
// 回転行列からクォータニオン
//---------------------------------------------------------
D3DXQUATERNION* D3DXQuaternionRotationMatrix(D3DXQUATERNION* pOut, const D3DXMATRIX* pM)
{
	XMStoreFloat4(pOut, XMQuaternionRotationMatrix(pM->ToXM()));
	return pOut;
}
//---------------------------------------------------------
// 積 ( pQ1 の回転の後に pQ2 の回転 )
//---------------------------------------------------------
D3DXQUATERNION* D3DXQuaternionMultiply(D3DXQUATERNION* pOut, const D3DXQUATERNION* pQ1, const D3DXQUATERNION* pQ2)
{
	XMStoreFloat4(pOut, XMQuaternionMultiply(pQ1->ToXM(), pQ2->ToXM()));
	return pOut;
}
//---------------------------------------------------------
// 正規化
//---------------------------------------------------------
D3DXQUATERNION* D3DXQuaternionNormalize(D3DXQUATERNION* pOut, const D3DXQUATERNION* pQ)
{
	XMStoreFloat4(pOut, XMQuaternionNormalize(pQ->ToXM()));
	return pOut;
}
//---------------------------------------------------------
// 球面線形補間
//---------------------------------------------------------
D3DXQUATERNION* D3DXQuaternionSlerp(D3DXQUATERNION* pOut, const D3DXQUATERNION* pQ1, const D3DXQUATERNION* pQ2, float t)
{
	XMStoreFloat4(pOut, XMQuaternionSlerp(pQ1->ToXM(), pQ2->ToXM(), t));
	return pOut;
}
