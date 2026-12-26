// Stand-ins for the game's shaders. Compiled by run_tests.py, which also puts their checksums into the
// hardway_shaders.txt of the test, so the plugin takes them for the real ones.
cbuffer Draw : register(b0)
{
    float2 centre;      // psPaint: where the wound is (0..1).    others: unused
    float radius;
    float amount;
    uint slot;          // psGear, psProbe: where in `seen` to write
    uint value;
    uint frame;
    uint pad;
};
cbuffer Mesh : register(b1) { uint meshNumber; };

// The table at root parameter 5. During a patched draw this must be the plugin's, else the test's own.
RWTexture2D<float4> gravityMaps[64] : register(u0);
RWTexture2D<float4> positionMaps[64] : register(u64);
RWByteAddressBuffer gearHash : register(u128);
RWByteAddressBuffer seen : register(u0, space1);

struct V { float4 pos : SV_Position; float2 uv : TEXCOORD0; };

V vsFull(uint id : SV_VertexID)
{
    V o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

// "liquid 00_ps": the game paints a wound.
float4 psPaint(V i) : SV_Target
{
    float2 d = i.uv - centre;
    float a = amount * saturate(1.3 - length(d) / radius);
    return float4(a, a * 0.5, 0.25 * a, a);
}

// "liquid 01_cs": the game's own blood simulation (does nothing here).
[numthreads(1, 1, 1)] void csSim() {}

// "head 02_ps ... grav": the wrestler. Tells the plugin which way is down on every bit of skin.
float4 psSkin(V i) : SV_Target
{
    uint2 p = uint2(i.pos.xy);
    if (p.x < 256 && p.y < 128)
    {
        float2 f = float2(p) / float2(256, 128);
        float angle = sin(f.x * 9.0) * 1.2 + sin(f.y * 5.0 + frame * 0.002) * 0.6;
        float steep = 0.35 + 0.65 * abs(cos(f.x * 4.0 + f.y * 3.0));
        bool isSkin = !(p.x % 40 == 39 || p.y % 50 == 49);           // gaps, like between the pieces of a real skin
        float facing = f.x > 0.6 ? -0.8 : 0.3;
        if (facing < 0) steep *= 0.4;
        float3 place = float3(f.x * 60.0 - 30.0, 160.0 - f.y * 60.0, 10.0 * sin(f.x * 6.28));
        for (uint s = 1; s < 8; ++s)
        {
            gravityMaps[s][p] = isSkin ? float4(sin(angle) * steep, cos(angle) * steep, 1, facing) : 0;
            positionMaps[s][p] = isSkin ? float4(place, 1) : 0;
        }
    }
    return float4(0.2, 0.2, 0.2, 1);
}

// "body 02_ps ... grav": hands over the camera (rows of view x projection, then its place).
float4 psCamera(V i) : SV_Target
{
    uint2 p = uint2(i.pos.xy);
    if (p.y == 0 && p.x < 5)
    {
        const float4 rows[5] = { float4(0.02, 0, 0, 0), float4(0, 0.03, 0, -4.2), float4(0, 0, 0.001, 0.4),
                                 float4(0, 0, 0.002, 1), float4(0, 140, -500, 1) };
        positionMaps[0][p] = rows[p.x];
    }
    return float4(0.3, 0.2, 0.2, 1);
}

// "gear 05_ps ... grav": writes down the number the plugin gave this draw.
float4 psGear(V i) : SV_Target
{
    if (all(uint2(i.pos.xy) == 0))
        seen.Store(slot * 4, meshNumber + 0x10000);
    return float4(0.1, 0.1, 0.5, 1);
}

// "mat 0_ps grav": the ring mat. Is the plugin's gear hash bound?
float4 psMat(V i) : SV_Target
{
    if (all(uint2(i.pos.xy) == 0))
    {
        uint size;
        gearHash.GetDimensions(size);
        seen.Store(slot * 4, size);
    }
    return float4(0.5, 0.1, 0.5, 1);
}

// Not a patched shader: must find the test's own table and constants again.
float4 psProbe(V i) : SV_Target
{
    if (all(uint2(i.pos.xy) == 0))
    {
        seen.Store(slot * 4, meshNumber + 0x20000);
        gravityMaps[0][uint2(value, 0)] = float4(value, frame, 0, 1);
    }
    return float4(0.1, 0.4, 0.1, 1);
}

// Copies what the plugin keeps to buffers the test can read.
RWByteAddressBuffer dump : register(u1, space1);
[numthreads(64, 1, 1)]
void csDumpHash(uint3 id : SV_DispatchThreadID)
{
    uint at = (id.x + id.y * 65536) * 4;
    if (at < 0x2080020)
        dump.Store(at, gearHash.Load(at));
}
