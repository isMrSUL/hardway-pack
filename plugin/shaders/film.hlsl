// Thin-film blood: a sheet of liquid on the skin, simulated as a height map. Gravity pulls it down,
// surface tension pulls it into streams with a rounded front.
//
// Each step runs csLap -> csFlux -> csUpdate; csSeam, csNeck, csBleed and csStainDry run around it.
// Build twice: FILM_SCALE=2 (film at half the blood map's size) and FILM_SCALE=1 (same size).
#ifndef FILM_SCALE
#define FILM_SCALE 2
#endif

cbuffer C : register(b0)
{
    uint W;            // film size
    uint Hh;
    float dt;          // step length
    float A;           // surface tension
    float Dsp;         // spreading (smooths height differences)
    float Gs;          // gravity strength
    float b;           // thickness of the always-wet layer the film slides on
    float hmax;        // most liquid a texel can hold
    float srcRate;     // how fast cuts feed the film
    int gravScale;     // film texels per gravity-map texel, 0 = no gravity map
    float gx;          // gravity direction when there is no map
    float gy;
};

Texture2D<float4> G : register(t0);          // gravity map: .xy = down, .z = 1 when known
Texture2D<float4> S : register(t1);          // state from psA: .x blood, .y freshness, .z cut
Texture2D<float4> PM : register(t2);         // position map: .xyz place in the world, .w = 1 when known
RWTexture2D<float> H : register(u0);         // liquid height
RWTexture2D<float> L : register(u1);         // curvature (Laplacian) of H
RWTexture2D<float2> F : register(u2);        // flow to the right and downwards
RWByteAddressBuffer NB : register(u3);       // the "gear hash": [0] = clock, then a table by position
RWTexture2D<float2> ST : register(u4);       // stain: .x = strength, .y = wetness

float hash01(int2 p)
{
    uint h = (uint)(p.x * 1973) ^ 0x5bd1e995u ^ (uint)(p.y * 9277);
    h ^= h >> 16;
    h *= 0x7feb352d;
    h ^= h >> 15;
    h *= 0x846ca68b;
    h ^= h >> 16;
    return (h & 0xffff) / 65535.0;
}

// Smooth random bumps.
float noise(float2 p)
{
    int2 i = int2(floor(p));
    float2 f = p - floor(p);
    f = f * f * (3 - 2 * f);
    return lerp(lerp(hash01(i), hash01(i + int2(1, 0)), f.x),
                lerp(hash01(i + int2(0, 1)), hash01(i + int2(1, 1)), f.x), f.y);
}

int2 clampToFilm(int2 p)
{
    return clamp(p, int2(0, 0), int2(W - 1, Hh - 1));
}

float height(int2 p)
{
    return H[clampToFilm(p)];
}

bool outside(uint2 id)
{
    return any(id >= uint2(W, Hh));
}

[numthreads(8, 8, 1)]
void csLap(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= W || id.y >= Hh)
        return;
    int2 p = int2(id.xy);
    float h = height(p);
    L[id.xy] = height(p + int2(1, 0)) + height(p + int2(-1, 0)) + height(p + int2(0, 1)) +
               height(p + int2(0, -1)) - 4 * h;
}

// False on parts of the map that are not skin: nothing may flow there.
bool isSkin(int2 p)
{
    return gravScale <= 0 || G.Load(int3(p / gravScale, 0)).z >= 0.5;
}

// Liquid that moves from texel p to its neighbour q in this step (negative = the other way).
float flow(int2 p, int2 q, float pull)
{
    float h0 = height(p);
    float h1 = height(q);
    if (h0 + h1 < 1e-5 || !isSkin(p) || !isSkin(q))
        return 0;

    float thick = b + 0.5 * (h0 + h1);
    float up = pull >= 0 ? h0 : h1;                 // the side the liquid comes from
    float mobile = b + up;
    float awake = smoothstep(0.08, 0.16, up);       // a very thin film sticks to the skin
    float l1 = L[clampToFilm(q)];
    float l0 = L[clampToFilm(p)];
    float move = (thick * thick * thick * ((l1 - l0) * A - Dsp * (h1 - h0)) +
                  Gs * pull * mobile * mobile * mobile * awake) * dt;

    // Never more than a quarter of what there is, or of the room on the other side.
    if (move > 0)
        return min(move, min(h0 * 0.25, max(hmax - h1, 0) * 0.25));
    return max(move, -min(h1 * 0.25, max(hmax - h0, 0) * 0.25));
}

[numthreads(8, 8, 1)]
void csFlux(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= W || id.y >= Hh)
        return;
    int2 p = int2(id.xy);

    float2 g = float2(gx, gy);
    if (gravScale > 0)
    {
        float4 m = G.Load(int3(p / gravScale, 0));
        g = m.z >= 0.5 ? m.xy : float2(0, 1);
    }

    // Skin is uneven: vary the pull and turn it a little, so streams wander and split.
    float2 fp = float2(p);
    float strength = 0.5 + 0.6 * noise(fp / 7.0) + 0.4 * noise(fp * 0.4 + 31.0);
    float sideways = 0.4 * noise(fp / 9.0 + 77.0) - 0.2;
    float2 pull = float2(g.x * strength - g.y * sideways, g.x * sideways + g.y * strength);

    float2 f = 0;
    if (id.x + 1 < W)
        f.x = flow(p, p + int2(1, 0), pull.x);
    if (id.y + 1 < Hh)
        f.y = flow(p, p + int2(0, 1), pull.y);
    F[id.xy] = f;
}

[numthreads(8, 8, 1)]
void csUpdate(uint3 id : SV_DispatchThreadID)
{
    if (outside(id.xy))
        return;
    uint2 p = id.xy;
    float fromLeft = p.x > 0 ? F[p - uint2(1, 0)].x : 0;
    float fromAbove = p.y > 0 ? F[p - uint2(0, 1)].y : 0;
    float2 leaving = F[p];
    float h = max(H[p] + fromLeft + fromAbove - leaving.x - leaving.y, 0);
    H[p] = h;

    float stain = saturate((h - 0.09) / 0.15);
    if (stain > 0.35)
        ST[p] = float2(max(ST[p].x, stain), 1);
}

[numthreads(8, 8, 1)]
void csStainDry(uint3 id : SV_DispatchThreadID)
{
    if (outside(id.xy))
        return;
    float2 s = ST[id.xy];
    if (s.y > 0)
        ST[id.xy] = float2(s.x, max(0, s.y - 1.0 / 900.0));
}

// --- Crossing from one body part to another ---------------------------------------------------
// Head and body have separate maps, and each map is cut into pieces. A stream that reaches the edge
// of a piece writes "blood was here" in a hash table, looked up by its place in the world. Whichever
// texel is on the other side of the cut finds it there and carries on with the stream.
// This needs the position map. The skin shaders of v1.0 do not fill it yet, so nothing crosses in the real game.

static const uint HASH_BASE = 0x2000010;

uint cellKey(int3 c)
{
    uint3 k = (uint3)(c + 512) & 1023;
    return k.x | (k.y << 10) | (k.z << 20) | 0x40000000;
}

uint cellAddress(uint key)
{
    return HASH_BASE + ((key * 0x9e3779b1u) >> 16) * 8;
}

// Out: a stream runs off the edge of its piece.
[numthreads(8, 8, 1)]
void csSeam(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= W || id.y >= Hh || gravScale <= 0)
        return;
    int2 p = int2(id.xy);
    float h = H[id.xy];
    if (h < 0.12)
        return;

    float4 m = G.Load(int3(p / gravScale, 0));
    float2 g = m.z >= 0.5 ? m.xy : float2(0, 1);
    float len = length(g);
    if (len < 0.15)
        return;
    int2 ahead = p + int2(round(g / len * 2));
    bool edge = true;
    if (ahead.x >= 0 && ahead.y >= 0 && ahead.x < (int)W && ahead.y < (int)Hh)
        edge = G.Load(int3(ahead / gravScale, 0)).z < 0.5;
    if (!edge)
        return;

    float4 place = PM.Load(int3(p / gravScale, 0));
    if (place.w < 0.5)
        return;
    uint key = cellKey(int3(floor(place.xyz + float3(0, 1.5, 0))));
    uint amount = max((uint)(saturate(h * 5) * 255), 140);
    NB.Store2(cellAddress(key), uint2(key, (NB.Load(0) << 8) | amount));
    H[id.xy] = h * 0.8;
}

float bloodAt(int3 cell, uint now)
{
    uint key = cellKey(cell);
    uint2 e = NB.Load2(cellAddress(key));
    if (e.x == key && now - (e.y >> 8) < 4)         // only if it was written in the last 4 ticks
        return (e.y & 255) / 255.0;
    return 0;
}

// In: pick up a stream that ran off another piece close to this spot.
[numthreads(8, 8, 1)]
void csNeck(uint3 id : SV_DispatchThreadID)
{
    if (outside(id.xy) || gravScale <= 0)
        return;
    int2 p = int2(id.xy);
    float h = H[id.xy];
    if (h >= 0.2)
        return;
    float4 place = PM.Load(int3(p / gravScale, 0));
    if (place.w < 0.5)
        return;

    uint now = NB.Load(0);
    int3 c = int3(floor(place.xyz));
    float found = 0;
    found = max(found, bloodAt(c, now));
    found = max(found, bloodAt(c + int3(1, 0, 0), now));
    found = max(found, bloodAt(c + int3(-1, 0, 0), now));
    found = max(found, bloodAt(c + int3(0, 1, 0), now));
    found = max(found, bloodAt(c + int3(0, -1, 0), now));
    found = max(found, bloodAt(c + int3(0, 0, 1), now));
    found = max(found, bloodAt(c + int3(0, 0, -1), now));
    if (found > 0.5)
        H[id.xy] = min(0.16, h + found * 0.4 * srcRate * dt);
}

// Cuts feed the film. A cut bleeds hard while it is fresh, then in pulses for the rest of the match.
[numthreads(8, 8, 1)]
void csBleed(uint3 id : SV_DispatchThreadID)
{
    if (outside(id.xy))
        return;
    int2 p = int2(id.xy) * FILM_SCALE;
    float4 s = S.Load(int3(p, 0));
    if (s.x < 0.3 || s.z < 0.5)
        return;

    // Each cut (24-texel cell) has its own rhythm: 2.5 s of bleeding every 18 to 32 s.
    float seconds = NB.Load(0) * 0.1;
    int2 cell = p / 24;
    float period = 18 + 14 * hash01(cell + int2(311, 17));
    float phase = frac(hash01(cell + int2(5, 911)) + seconds / period) * period;
    bool justHit = s.y > 0.97;
    if (phase > 2.5 && !justHit)
        return;

    // Only the middle of the cut bleeds: no texel nearby may have more blood...
    for (int y = -3; y <= 3; y++)
        for (int x = -3; x <= 3; x++)
            if (S.Load(int3(p + int2(x, y) * FILM_SCALE, 0)).x > s.x + 0.004)
                return;

    // ...and it has to stand out from the ring around it.
    static const int2 ring[8] = { int2(8, 0), int2(6, 6), int2(0, 8), int2(-6, 6),
                                  int2(-8, 0), int2(-6, -6), int2(0, -8), int2(6, -6) };
    float around = 0;
    [unroll] for (int i = 0; i < 8; i++)
        around += S.Load(int3(p + ring[i] * FILM_SCALE, 0)).x;
    if (around / 8 > s.x - 0.12)
        return;

    float power = justHit ? 1.0 : max(0.35, saturate(s.y * 1.5));
    float h = H[id.xy];
    H[id.xy] = max(h, min(power * 0.2, h + power * 2 * srcRate * dt));
}
