//=========================================================
//
// D3DX互換数学ライブラリ [ convertmath.h ]
// Author : Asuma Nishio
//
// NOTE : DirectX9 の D3DXVECTOR3 / D3DXMATRIX などを
//        DirectXMath ( XMFLOAT3 / XMFLOAT4X4 ) のラッパーとして再定義する
//        DX9時代のコードをほぼそのまま DX11 で使えるようにするのが目的
//
//        ・型は XMFLOATx を継承しているので x,y,z にそのままアクセスできる
//        ・XMVECTOR / XMMATRIX と相互変換する場合は ToXM() / コンストラクタを使う
//        ・行列は D3DX と同じ「行優先 / 行ベクトル ( v * M )」
//          → シェーダーへ渡す時は転置 ( D3DXMatrixTranspose ) が必要
//        ・d3dx9.h / d3dx11.h とは同じ名前を使うので一緒にインクルードしないこと
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// 定数マクロ定義
//*********************************************************
#define D3DX_PI    (3.14159265358979323846f)					// 円周率
#define D3DX_1BYPI (1.0f / D3DX_PI)								// 円周率の逆数
#define D3DXToRadian(degree) ((degree) * (D3DX_PI / 180.0f))	// 度 → ラジアン
#define D3DXToDegree(radian) ((radian) * (180.0f / D3DX_PI))	// ラジアン → 度

//*********************************************************
// D3DCOLOR ( 32bit ARGB ) 定義
//*********************************************************
#ifndef D3DCOLOR_DEFINED
typedef DWORD D3DCOLOR;
#define D3DCOLOR_DEFINED
#endif

#define D3DCOLOR_ARGB(a,r,g,b) ((D3DCOLOR)((((a)&0xff)<<24)|(((r)&0xff)<<16)|(((g)&0xff)<<8)|((b)&0xff)))
#define D3DCOLOR_RGBA(r,g,b,a) D3DCOLOR_ARGB(a,r,g,b)
#define D3DCOLOR_XRGB(r,g,b)   D3DCOLOR_ARGB(0xff,r,g,b)
#define D3DCOLOR_COLORVALUE(r,g,b,a) D3DCOLOR_RGBA((DWORD)((r)*255.0f),(DWORD)((g)*255.0f),(DWORD)((b)*255.0f),(DWORD)((a)*255.0f))

//*********************************************************
// 2次元ベクトル ( XMFLOAT2 ラッパー )
//*********************************************************
struct D3DXVECTOR2 : public DirectX::XMFLOAT2
{
	D3DXVECTOR2() : DirectX::XMFLOAT2(0.0f, 0.0f) {}
	D3DXVECTOR2(float fx, float fy) : DirectX::XMFLOAT2(fx, fy) {}
	D3DXVECTOR2(const DirectX::XMFLOAT2& v) : DirectX::XMFLOAT2(v) {}
	explicit D3DXVECTOR2(const DirectX::XMVECTOR& v) { DirectX::XMStoreFloat2(this, v); }

	// XMVECTORへ変換
	DirectX::XMVECTOR ToXM(void) const { return DirectX::XMLoadFloat2(this); }

	// 代入演算子
	D3DXVECTOR2& operator += (const D3DXVECTOR2& v) { x += v.x; y += v.y; return *this; }
	D3DXVECTOR2& operator -= (const D3DXVECTOR2& v) { x -= v.x; y -= v.y; return *this; }
	D3DXVECTOR2& operator *= (float f) { x *= f; y *= f; return *this; }
	D3DXVECTOR2& operator /= (float f) { const float inv = 1.0f / f; x *= inv; y *= inv; return *this; }

	// 単項演算子
	D3DXVECTOR2 operator + () const { return *this; }
	D3DXVECTOR2 operator - () const { return D3DXVECTOR2(-x, -y); }

	// 二項演算子
	D3DXVECTOR2 operator + (const D3DXVECTOR2& v) const { return D3DXVECTOR2(x + v.x, y + v.y); }
	D3DXVECTOR2 operator - (const D3DXVECTOR2& v) const { return D3DXVECTOR2(x - v.x, y - v.y); }
	D3DXVECTOR2 operator * (float f) const { return D3DXVECTOR2(x * f, y * f); }
	D3DXVECTOR2 operator / (float f) const { const float inv = 1.0f / f; return D3DXVECTOR2(x * inv, y * inv); }

	// 比較演算子
	bool operator == (const D3DXVECTOR2& v) const { return x == v.x && y == v.y; }
	bool operator != (const D3DXVECTOR2& v) const { return !(*this == v); }
};
inline D3DXVECTOR2 operator * (float f, const D3DXVECTOR2& v) { return v * f; }

//*********************************************************
// 3次元ベクトル ( XMFLOAT3 ラッパー )
//*********************************************************
struct D3DXVECTOR3 : public DirectX::XMFLOAT3
{
	D3DXVECTOR3() : DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f) {}
	D3DXVECTOR3(float fx, float fy, float fz) : DirectX::XMFLOAT3(fx, fy, fz) {}
	D3DXVECTOR3(const DirectX::XMFLOAT3& v) : DirectX::XMFLOAT3(v) {}
	explicit D3DXVECTOR3(const DirectX::XMVECTOR& v) { DirectX::XMStoreFloat3(this, v); }

	// XMVECTORへ変換
	DirectX::XMVECTOR ToXM(void) const { return DirectX::XMLoadFloat3(this); }

	// 代入演算子
	D3DXVECTOR3& operator += (const D3DXVECTOR3& v) { x += v.x; y += v.y; z += v.z; return *this; }
	D3DXVECTOR3& operator -= (const D3DXVECTOR3& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
	D3DXVECTOR3& operator *= (float f) { x *= f; y *= f; z *= f; return *this; }
	D3DXVECTOR3& operator /= (float f) { const float inv = 1.0f / f; x *= inv; y *= inv; z *= inv; return *this; }

	// 単項演算子
	D3DXVECTOR3 operator + () const { return *this; }
	D3DXVECTOR3 operator - () const { return D3DXVECTOR3(-x, -y, -z); }

	// 二項演算子
	D3DXVECTOR3 operator + (const D3DXVECTOR3& v) const { return D3DXVECTOR3(x + v.x, y + v.y, z + v.z); }
	D3DXVECTOR3 operator - (const D3DXVECTOR3& v) const { return D3DXVECTOR3(x - v.x, y - v.y, z - v.z); }
	D3DXVECTOR3 operator * (float f) const { return D3DXVECTOR3(x * f, y * f, z * f); }
	D3DXVECTOR3 operator / (float f) const { const float inv = 1.0f / f; return D3DXVECTOR3(x * inv, y * inv, z * inv); }

	// 比較演算子
	bool operator == (const D3DXVECTOR3& v) const { return x == v.x && y == v.y && z == v.z; }
	bool operator != (const D3DXVECTOR3& v) const { return !(*this == v); }
};
inline D3DXVECTOR3 operator * (float f, const D3DXVECTOR3& v) { return v * f; }

//*********************************************************
// 4次元ベクトル ( XMFLOAT4 ラッパー )
//*********************************************************
struct D3DXVECTOR4 : public DirectX::XMFLOAT4
{
	D3DXVECTOR4() : DirectX::XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f) {}
	D3DXVECTOR4(float fx, float fy, float fz, float fw) : DirectX::XMFLOAT4(fx, fy, fz, fw) {}
	D3DXVECTOR4(const DirectX::XMFLOAT4& v) : DirectX::XMFLOAT4(v) {}
	explicit D3DXVECTOR4(const DirectX::XMVECTOR& v) { DirectX::XMStoreFloat4(this, v); }

	// XMVECTORへ変換
	DirectX::XMVECTOR ToXM(void) const { return DirectX::XMLoadFloat4(this); }

	// 代入演算子
	D3DXVECTOR4& operator += (const D3DXVECTOR4& v) { x += v.x; y += v.y; z += v.z; w += v.w; return *this; }
	D3DXVECTOR4& operator -= (const D3DXVECTOR4& v) { x -= v.x; y -= v.y; z -= v.z; w -= v.w; return *this; }
	D3DXVECTOR4& operator *= (float f) { x *= f; y *= f; z *= f; w *= f; return *this; }
	D3DXVECTOR4& operator /= (float f) { const float inv = 1.0f / f; x *= inv; y *= inv; z *= inv; w *= inv; return *this; }

	// 単項演算子
	D3DXVECTOR4 operator + () const { return *this; }
	D3DXVECTOR4 operator - () const { return D3DXVECTOR4(-x, -y, -z, -w); }

	// 二項演算子
	D3DXVECTOR4 operator + (const D3DXVECTOR4& v) const { return D3DXVECTOR4(x + v.x, y + v.y, z + v.z, w + v.w); }
	D3DXVECTOR4 operator - (const D3DXVECTOR4& v) const { return D3DXVECTOR4(x - v.x, y - v.y, z - v.z, w - v.w); }
	D3DXVECTOR4 operator * (float f) const { return D3DXVECTOR4(x * f, y * f, z * f, w * f); }
	D3DXVECTOR4 operator / (float f) const { const float inv = 1.0f / f; return D3DXVECTOR4(x * inv, y * inv, z * inv, w * inv); }

	// 比較演算子
	bool operator == (const D3DXVECTOR4& v) const { return x == v.x && y == v.y && z == v.z && w == v.w; }
	bool operator != (const D3DXVECTOR4& v) const { return !(*this == v); }
};
inline D3DXVECTOR4 operator * (float f, const D3DXVECTOR4& v) { return v * f; }

//*********************************************************
// カラー ( r,g,b,a の float4 )
//*********************************************************
struct D3DXCOLOR
{
	float r, g, b, a;

	D3DXCOLOR() : r(0.0f), g(0.0f), b(0.0f), a(0.0f) {}
	D3DXCOLOR(float fr, float fg, float fb, float fa) : r(fr), g(fg), b(fb), a(fa) {}
	D3DXCOLOR(const DirectX::XMFLOAT4& v) : r(v.x), g(v.y), b(v.z), a(v.w) {}
	D3DXCOLOR(D3DCOLOR argb);						// D3DCOLOR ( 0xAARRGGBB ) から生成

	// 変換
	operator D3DCOLOR () const;						// D3DCOLOR へ変換
	operator float* () { return &r; }				// float配列へ変換 ( ClearRenderTargetView などにそのまま渡せる )
	operator const float* () const { return &r; }
	DirectX::XMFLOAT4 ToFloat4(void) const { return DirectX::XMFLOAT4(r, g, b, a); }	// 定数バッファに詰める時など
	DirectX::XMVECTOR ToXM(void) const { return DirectX::XMVectorSet(r, g, b, a); }

	// 代入演算子
	D3DXCOLOR& operator += (const D3DXCOLOR& c) { r += c.r; g += c.g; b += c.b; a += c.a; return *this; }
	D3DXCOLOR& operator -= (const D3DXCOLOR& c) { r -= c.r; g -= c.g; b -= c.b; a -= c.a; return *this; }
	D3DXCOLOR& operator *= (float f) { r *= f; g *= f; b *= f; a *= f; return *this; }
	D3DXCOLOR& operator /= (float f) { const float inv = 1.0f / f; r *= inv; g *= inv; b *= inv; a *= inv; return *this; }

	// 二項演算子
	D3DXCOLOR operator + (const D3DXCOLOR& c) const { return D3DXCOLOR(r + c.r, g + c.g, b + c.b, a + c.a); }
	D3DXCOLOR operator - (const D3DXCOLOR& c) const { return D3DXCOLOR(r - c.r, g - c.g, b - c.b, a - c.a); }
	D3DXCOLOR operator * (float f) const { return D3DXCOLOR(r * f, g * f, b * f, a * f); }
	D3DXCOLOR operator / (float f) const { const float inv = 1.0f / f; return D3DXCOLOR(r * inv, g * inv, b * inv, a * inv); }

	// 比較演算子
	bool operator == (const D3DXCOLOR& c) const { return r == c.r && g == c.g && b == c.b && a == c.a; }
	bool operator != (const D3DXCOLOR& c) const { return !(*this == c); }
};
inline D3DXCOLOR operator * (float f, const D3DXCOLOR& c) { return c * f; }

//*********************************************************
// 4x4行列 ( XMFLOAT4X4 ラッパー )
//*********************************************************
struct D3DXMATRIX : public DirectX::XMFLOAT4X4
{
	// NOTE : D3DXは未初期化だったが、事故防止のため単位行列で初期化する
	D3DXMATRIX() { DirectX::XMStoreFloat4x4(this, DirectX::XMMatrixIdentity()); }
	D3DXMATRIX(const DirectX::XMFLOAT4X4& m) : DirectX::XMFLOAT4X4(m) {}
	explicit D3DXMATRIX(const DirectX::XMMATRIX& m) { DirectX::XMStoreFloat4x4(this, m); }
	D3DXMATRIX(float f11, float f12, float f13, float f14,
		float f21, float f22, float f23, float f24,
		float f31, float f32, float f33, float f34,
		float f41, float f42, float f43, float f44)
		: DirectX::XMFLOAT4X4(f11, f12, f13, f14, f21, f22, f23, f24, f31, f32, f33, f34, f41, f42, f43, f44) {}

	// XMMATRIXへ変換
	DirectX::XMMATRIX ToXM(void) const { return DirectX::XMLoadFloat4x4(this); }

	// 行列の積 ( D3DXと同じく this * m の順 )
	D3DXMATRIX& operator *= (const D3DXMATRIX& m)
	{
		DirectX::XMStoreFloat4x4(this, DirectX::XMMatrixMultiply(ToXM(), m.ToXM()));
		return *this;
	}
	D3DXMATRIX operator * (const D3DXMATRIX& m) const
	{
		return D3DXMATRIX(DirectX::XMMatrixMultiply(ToXM(), m.ToXM()));
	}
};

//*********************************************************
// クォータニオン ( XMFLOAT4 ラッパー )
//*********************************************************
struct D3DXQUATERNION : public DirectX::XMFLOAT4
{
	// NOTE : 事故防止のため単位クォータニオンで初期化する
	D3DXQUATERNION() : DirectX::XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f) {}
	D3DXQUATERNION(float fx, float fy, float fz, float fw) : DirectX::XMFLOAT4(fx, fy, fz, fw) {}
	D3DXQUATERNION(const DirectX::XMFLOAT4& q) : DirectX::XMFLOAT4(q) {}
	explicit D3DXQUATERNION(const DirectX::XMVECTOR& q) { DirectX::XMStoreFloat4(this, q); }

	// XMVECTORへ変換
	DirectX::XMVECTOR ToXM(void) const { return DirectX::XMLoadFloat4(this); }

	// 積 ( D3DXと同じく「this の回転の後に q の回転」 )
	D3DXQUATERNION operator * (const D3DXQUATERNION& q) const
	{
		return D3DXQUATERNION(DirectX::XMQuaternionMultiply(ToXM(), q.ToXM()));
	}
	D3DXQUATERNION& operator *= (const D3DXQUATERNION& q) { *this = *this * q; return *this; }

	// 比較演算子
	bool operator == (const D3DXQUATERNION& q) const { return x == q.x && y == q.y && z == q.z && w == q.w; }
	bool operator != (const D3DXQUATERNION& q) const { return !(*this == q); }
};

//=========================================================
// D3DX 互換関数
//=========================================================

//---------------------------------------------------------
// 2Dベクトル
//---------------------------------------------------------
float D3DXVec2Length(const D3DXVECTOR2* pV);
float D3DXVec2LengthSq(const D3DXVECTOR2* pV);
float D3DXVec2Dot(const D3DXVECTOR2* pV1, const D3DXVECTOR2* pV2);
D3DXVECTOR2* D3DXVec2Normalize(D3DXVECTOR2* pOut, const D3DXVECTOR2* pV);

//---------------------------------------------------------
// 3Dベクトル
//---------------------------------------------------------
float D3DXVec3Length(const D3DXVECTOR3* pV);
float D3DXVec3LengthSq(const D3DXVECTOR3* pV);
float D3DXVec3Dot(const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2);
D3DXVECTOR3* D3DXVec3Cross(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2);
D3DXVECTOR3* D3DXVec3Normalize(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV);
D3DXVECTOR3* D3DXVec3Add(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2);
D3DXVECTOR3* D3DXVec3Subtract(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2);
D3DXVECTOR3* D3DXVec3Scale(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV, float s);
D3DXVECTOR3* D3DXVec3Lerp(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2, float s);
D3DXVECTOR3* D3DXVec3TransformCoord(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV, const D3DXMATRIX* pM);
D3DXVECTOR3* D3DXVec3TransformNormal(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV, const D3DXMATRIX* pM);

//---------------------------------------------------------
// 行列
//---------------------------------------------------------
D3DXMATRIX* D3DXMatrixIdentity(D3DXMATRIX* pOut);
D3DXMATRIX* D3DXMatrixMultiply(D3DXMATRIX* pOut, const D3DXMATRIX* pM1, const D3DXMATRIX* pM2);
D3DXMATRIX* D3DXMatrixTranslation(D3DXMATRIX* pOut, float x, float y, float z);
D3DXMATRIX* D3DXMatrixScaling(D3DXMATRIX* pOut, float sx, float sy, float sz);
D3DXMATRIX* D3DXMatrixRotationX(D3DXMATRIX* pOut, float angle);
D3DXMATRIX* D3DXMatrixRotationY(D3DXMATRIX* pOut, float angle);
D3DXMATRIX* D3DXMatrixRotationZ(D3DXMATRIX* pOut, float angle);
D3DXMATRIX* D3DXMatrixRotationYawPitchRoll(D3DXMATRIX* pOut, float yaw, float pitch, float roll);
D3DXMATRIX* D3DXMatrixRotationAxis(D3DXMATRIX* pOut, const D3DXVECTOR3* pV, float angle);
D3DXMATRIX* D3DXMatrixRotationQuaternion(D3DXMATRIX* pOut, const D3DXQUATERNION* pQ);
D3DXMATRIX* D3DXMatrixTranspose(D3DXMATRIX* pOut, const D3DXMATRIX* pM);
D3DXMATRIX* D3DXMatrixInverse(D3DXMATRIX* pOut, float* pDeterminant, const D3DXMATRIX* pM);
D3DXMATRIX* D3DXMatrixLookAtLH(D3DXMATRIX* pOut, const D3DXVECTOR3* pEye, const D3DXVECTOR3* pAt, const D3DXVECTOR3* pUp);
D3DXMATRIX* D3DXMatrixPerspectiveFovLH(D3DXMATRIX* pOut, float fovy, float aspect, float zn, float zf);
D3DXMATRIX* D3DXMatrixOrthoLH(D3DXMATRIX* pOut, float w, float h, float zn, float zf);
D3DXMATRIX* D3DXMatrixOrthoOffCenterLH(D3DXMATRIX* pOut, float l, float r, float b, float t, float zn, float zf);

//---------------------------------------------------------
// クォータニオン
//---------------------------------------------------------
D3DXQUATERNION* D3DXQuaternionIdentity(D3DXQUATERNION* pOut);
D3DXQUATERNION* D3DXQuaternionRotationAxis(D3DXQUATERNION* pOut, const D3DXVECTOR3* pV, float angle);
D3DXQUATERNION* D3DXQuaternionRotationYawPitchRoll(D3DXQUATERNION* pOut, float yaw, float pitch, float roll);
D3DXQUATERNION* D3DXQuaternionRotationMatrix(D3DXQUATERNION* pOut, const D3DXMATRIX* pM);
D3DXQUATERNION* D3DXQuaternionMultiply(D3DXQUATERNION* pOut, const D3DXQUATERNION* pQ1, const D3DXQUATERNION* pQ2);
D3DXQUATERNION* D3DXQuaternionNormalize(D3DXQUATERNION* pOut, const D3DXQUATERNION* pQ);
D3DXQUATERNION* D3DXQuaternionSlerp(D3DXQUATERNION* pOut, const D3DXQUATERNION* pQ1, const D3DXQUATERNION* pQ2, float t);
