//=========================================================
//
// GPUパーティクルの計算シェーダー [ particle_gpu_cs.hlsl ]
// Author : Asuma Nishio
//
// NOTE : CSUpdate : 全部の粒を動かす ( 寿命が0の粒は何もしない )
//        CSEmit   : 出す数だけ粒を作る ( 配列を輪のように使い、いっぱいなら古い粒から上書き )
//=========================================================

//*********************************************************
// 粒1つ ( C++ の CGPUParticleEmitterComponent::GPU_PARTICLE と合わせる )
//*********************************************************
struct GPU_PARTICLE
{
    float3 Pos; // 位置
    float Life; // 残りの寿命 ( 0 以下は出ていない )
    float3 Move; // 速度
    float MaxLife; // 最初の寿命
    float Size; // 始まりの大きさ
    float Rot; // 回転
    float Spin; // 1フレームの回転
    uint Frame; // 連番画像のマス ( ランダムの時 )
};

RWStructuredBuffer<GPU_PARTICLE> g_Particles : register(u0); // 粒の配列 ( 読み書き )

//*********************************************************
// 計算の値
//*********************************************************
cbuffer GPUParticleCompute : register(b0)
{
    float4 EmitterPos; // xyz : 出す位置
    float4 AxisX; // エミッターの向き・拡大率 ( 行列の1行目 )
    float4 AxisY; // 2行目
    float4 AxisZ; // 3行目
    float4 EmitDir; // xyz : 出す向き  w : ばらつき
    float4 Gravity; // xyz : 重力  w : 1フレームに残す速さ ( 1 - 減速 )
    float4 ShapeSize; // xyz : 形の大きさ  w : 形の種類 ( 0 点 / 1 球 / 2 箱 )
    float SpeedMin; // 速さの最小
    float SpeedMax; // 速さの最大
    float SizeMin; // 大きさの最小
    float SizeMax; // 大きさの最大
    float SpinMin; // 回転の最小
    float SpinMax; // 回転の最大
    float LifeMin; // 寿命の最小
    float LifeMax; // 寿命の最大
    uint EmitStart; // 書き込み始める番号
    uint EmitCount; // 出す数
    uint MaxParticle; // 配列の大きさ
    uint Seed; // 乱数の種 ( 毎フレーム変える )
    uint RandomRot; // 始めの回転をばらばらにするか
    uint NumFrame; // 連番画像のマスの数
    uint RandomFrame; // マスをランダムに選ぶか
    uint ComputePadding; // 16バイトに合わせる
};

//*********************************************************
// 定数
//*********************************************************
static const float PI = 3.14159265f;

//=========================================================
// 乱数 ( 番号をかき混ぜる )
//=========================================================
uint Hash(uint x)
{
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    x ^= x >> 16;
    return x;
}

// 0～1
float Random01(inout uint state)
{
    state = Hash(state);
    return (state >> 8) * (1.0f / 16777216.0f);
}

// 範囲
float RandomRange(inout uint state, float fMin, float fMax)
{
    return lerp(fMin, fMax, Random01(state));
}

// 球の表面に均等な向き
float3 RandomUnit(inout uint state)
{
    float z = RandomRange(state, -1.0f, 1.0f);
    float around = RandomRange(state, 0.0f, PI * 2.0f);
    float r = sqrt(saturate(1.0f - z * z));
    return float3(r * cos(around), r * sin(around), z);
}

// dir を中心に spread の角度の円すいの中の向き ( C++ の RandomDir と同じ )
// NOTE : 途中で return すると「初期化していないかも」の警告 ( X4000 ) が出るので、最後の1か所で返す
float3 RandomDir(inout uint state, float3 dir, float spread)
{
    float3 result = dir;

    if (spread > 0.0f)
    {
        float cosMin = cos(min(spread, PI));
        float c = RandomRange(state, cosMin, 1.0f);
        float s = sqrt(saturate(1.0f - c * c));
        float around = RandomRange(state, 0.0f, PI * 2.0f);

        float3 helper = abs(dir.y) < 0.99f ? float3(0.0f, 1.0f, 0.0f) : float3(1.0f, 0.0f, 0.0f);
        float3 axisU = normalize(cross(helper, dir));
        float3 axisV = cross(dir, axisU);

        result = axisU * (cos(around) * s) + axisV * (sin(around) * s) + dir * c;
    }

    return result;
}

//=========================================================
// 全部の粒を動かす
//=========================================================
[numthreads(256, 1, 1)]
void CSUpdate(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= MaxParticle) return;

    GPU_PARTICLE particle = g_Particles[id.x];
    if (particle.Life <= 0.0f) return;

    // 寿命
    particle.Life -= 1.0f;
    if (particle.Life <= 0.0f)
    {
        particle.Life = 0.0f;
        g_Particles[id.x] = particle;
        return;
    }

    // 重力・減速・移動・回転
    particle.Move += Gravity.xyz;
    particle.Move *= Gravity.w;
    particle.Pos += particle.Move;
    particle.Rot += particle.Spin;

    g_Particles[id.x] = particle;
}

//=========================================================
// 粒を出す
//=========================================================
[numthreads(64, 1, 1)]
void CSEmit(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= EmitCount) return;

    // 書き込む場所 ( 端まで行ったら最初へ )
    uint index = (EmitStart + id.x) % MaxParticle;

    // 粒ごとに違う乱数
    uint state = Hash(Seed ^ Hash(id.x + 1));

    // 形の中のどこから出すか
    float3 shapePos = float3(0.0f, 0.0f, 0.0f);
    int shape = (int) ShapeSize.w;
    if (shape == 1)
    {
        // 球の中に均等
        shapePos = RandomUnit(state) * ShapeSize.x * pow(Random01(state), 1.0f / 3.0f);
    }
    else if (shape == 2)
    {
        shapePos = float3(
            RandomRange(state, -ShapeSize.x, ShapeSize.x),
            RandomRange(state, -ShapeSize.y, ShapeSize.y),
            RandomRange(state, -ShapeSize.z, ShapeSize.z));
    }

    // エミッターの向き・拡大率で回す
    float3 offset = AxisX.xyz * shapePos.x + AxisY.xyz * shapePos.y + AxisZ.xyz * shapePos.z;

    GPU_PARTICLE particle;
    particle.Pos = EmitterPos.xyz + offset;
    particle.Move = RandomDir(state, EmitDir.xyz, EmitDir.w) * RandomRange(state, SpeedMin, SpeedMax);
    particle.Size = RandomRange(state, SizeMin, SizeMax);
    particle.Rot = RandomRot ? RandomRange(state, 0.0f, PI * 2.0f) : 0.0f;
    particle.Spin = RandomRange(state, SpinMin, SpinMax);
    particle.Life = min(floor(RandomRange(state, LifeMin, LifeMax + 1.0f)), LifeMax);
    particle.MaxLife = particle.Life;
    particle.Frame = RandomFrame ? min((uint) (Random01(state) * NumFrame), NumFrame - 1) : 0;

    g_Particles[index] = particle;
}
