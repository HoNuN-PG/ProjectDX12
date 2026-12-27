
/*
* 処理の流れ
* RayGeneration（ピクセルごと） → TraceRay → 当たった  ：ClosestHit → 影のレイをTraceRay → 当たらなければMissShadow
*                                          → 外れた    ：Miss
*/

// =====================================
// グローバルルートシグネチャ（全シェーダー共通）
RWTexture2D<float4> Output : register(u0);
RaytracingAccelerationStructure Scene : register(t0);

cbuffer Frame : register(b0)
{
    float3 CameraPos;
    float pad0;
    float3 CameraRight;
    float pad1;
    float3 CameraUp;
    float pad2;
    float3 CameraForward;
    float pad3;
    float3 LightDir;
    float LightPower;
    float3 LightColor;
    float Ambient;
};

// =====================================
// ローカルルートシグネチャ（当たった物体ごとに変わる。値はシェーダーテーブルのレコードにある）
struct Vertex // ModelLoader::Vertexと一致させる
{
    float3 pos;
    float3 normal;
    float2 uv;
    float4 color;
};

StructuredBuffer<Vertex> Vertices : register(t0, space1);
StructuredBuffer<uint> Indices : register(t1, space1);

cbuffer Material : register(b0, space1)
{
    float3 MaterialColor;
    uint IsChecker;
};

// =====================================
// ペイロード（レイが運ぶデータ。TraceRayの呼び出し元とヒット・ミスシェーダーの間で受け渡す）
struct RadiancePayload
{
    float3 color;
};

struct ShadowPayload
{
    float visibility; // 1=光が届く、0=遮られている
};

// ミスシェーダーの番号（シェーダーテーブルに追加した順番）
static const uint MISS_RADIANCE = 0;
static const uint MISS_SHADOW = 1;

static const float RAY_MAX = 10000.0f;

// =====================================
// レイ生成シェーダー：カメラからピクセルに向けてレイを飛ばす
[shader("raygeneration")]
void RayGeneration()
{
    // ピクセルの中心を-1～1の座標に変換（上が+）
    float2 pixel = DispatchRaysIndex().xy + 0.5f; // レイ生成スレッドの位置（ピクセルの位置）
    float2 screen = pixel / DispatchRaysDimensions().xy * 2.0f - 1.0f; // (pixel/グリッドサイズ=uv)
    screen.y = -screen.y;

    RayDesc ray;
    ray.Origin = CameraPos;
    ray.Direction = normalize(CameraForward + CameraRight * screen.x + CameraUp * screen.y); // カメラからピクセル方向にレイを飛ばす
    ray.TMin = 0.01f;
    ray.TMax = RAY_MAX;

    RadiancePayload payload;
    payload.color = float3(0, 0, 0);
    TraceRay(
        Scene,
        RAY_FLAG_NONE,
        0xFF,           // インスタンスマスク
        0,              // ヒットグループの番号に足す値（レイの種類ごとにヒットグループを分ける場合に使う）
        0,              // BLAS内のジオメトリ番号に掛ける値（1つのBLASに1ジオメトリなので使わない）
        MISS_RADIANCE,  // ミスシェーダーの番号
        ray,
        payload);

    Output[DispatchRaysIndex().xy] = float4(payload.color, 1.0f);
}

// =====================================
// ミスシェーダー：何にも当たらなかった（空の色）
[shader("miss")]
void Miss(inout RadiancePayload payload)
{
    float t = saturate(WorldRayDirection().y * 0.5f + 0.5f); // WorldRayDirection()=レイのワールド空間での方向ベクトル
    payload.color = lerp(float3(0.9f, 0.9f, 0.9f), float3(0.35f, 0.55f, 0.9f), t);
}

// 影のレイが何にも当たらなかった（光が届く）
[shader("miss")]
void MissShadow(inout ShadowPayload payload)
{
    payload.visibility = 1.0f;
}

// =====================================
// 最近接ヒットシェーダー：一番手前の物体に当たった
[shader("closesthit")]
void ClosestHit(inout RadiancePayload payload, in BuiltInTriangleIntersectionAttributes attr)
{
    // 当たった三角形の法線を、重心座標で補間して求める
    float3 bary = float3(1.0f - attr.barycentrics.x - attr.barycentrics.y, attr.barycentrics.x, attr.barycentrics.y); // barycentricsの合計は１
    uint first = PrimitiveIndex() * 3;
    float3 normal =
        Vertices[Indices[first + 0]].normal * bary.x +
        Vertices[Indices[first + 1]].normal * bary.y +
        Vertices[Indices[first + 2]].normal * bary.z;

    // ワールド空間へ変換（法線なので逆転置行列を掛ける。組み込みの行列は列ベクトル用のため、左から掛けると転置したことになる）
    float3 N = normalize(mul(normal, (float3x3) WorldToObject3x4()));
    // 裏面に当たった場合は手前に向ける
    if (dot(N, WorldRayDirection()) > 0.0f)
    {
        N = -N;
    }

    float3 posWS = WorldRayOrigin() + WorldRayDirection() * RayTCurrent();

    float3 albedo = MaterialColor;
    if (IsChecker)
    {
        int2 cell = (int2) floor(posWS.xz);
        albedo *= ((cell.x + cell.y) & 1) ? 1.0f : 0.6f;
    }

    // 光が当たる向きなら、光源に向けて影のレイを飛ばす
    float3 L = -LightDir; // 光源の向き
    float lambert = saturate(dot(N, L));
    ShadowPayload shadow;
    shadow.visibility = 0.0f; // 当たったときは何も実行されないため、遮られている状態で初期化する
    if (lambert > 0.0f)
    {
        RayDesc ray;
        ray.Origin = posWS + N * 0.01f; // 自分自身に当たらないように少し浮かせる
        ray.Direction = L;
        ray.TMin = 0.0f;
        ray.TMax = RAY_MAX;
        TraceRay(
            Scene,
            // 遮蔽の有無だけ分かればよいので、最初の1つで打ち切り、ヒットシェーダーも呼ばない
            RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH | RAY_FLAG_SKIP_CLOSEST_HIT_SHADER,
            0xFF, 0, 0,
            MISS_SHADOW,
            ray,
            shadow);
    }

    payload.color = albedo * (LightColor * (lambert * LightPower * shadow.visibility) + Ambient);
}
