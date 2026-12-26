// The three full-screen steps run on every wrestler blood map, once per tick.
//   psA : remember how fresh each texel's blood is and where the cuts are
//   psF : move the drips (each drop is one texel that walks down the skin)
//   psB : pack the result into the blood map's R, G and B for the skin shaders in hardway.cak
#include "common.hlsli"

cbuffer C : register(b0)
{
    float dt;          // seconds since the last tick
    float rate;        // drying per second (1 / DrySeconds)
    float dir;         // fallback flow direction: +1 or -1 (HeadFlowDir / BodyFlowDir)
    float seed;        // tick counter
    float flowOn;      // psF: 1 = drips on.  psB: 2 = film at half size, 3 = film at full size
    float speedScale;  // FlowSpeedPercent / 100
    float mark;        // this map's gravity slot, or -1
};

Texture2D<float4> t0 : register(t0);
Texture2D<float4> t1 : register(t1);
Texture2D<float4> t2 : register(t2);
Texture2D<float4> t3 : register(t3);

float4 vs(uint id : SV_VertexID) : SV_Position
{
    // One big triangle that covers the whole map; no vertex buffer needed.
    return float4(float2((id << 1) & 2, id & 2) * float2(2, -2) + float2(-1, 1), 0, 1);
}

// ---------------------------------------------------------------------------------------------
// Step A - age.   t0 = the game's blood map (.w = blood amount), t1 = our state from last tick
// Our state map:  .x = blood amount last tick   .y = freshness (1 = just bled, 0 = dry)   .z = a cut
float4 psA(float4 pos : SV_Position) : SV_Target
{
    int2 p = int2(pos.xy);
    float blood = t0.Load(int3(p, 0)).w;
    float4 old = t1.Load(int3(p, 0));

    // More blood than last tick means the game has just bled here, so it is fresh again.
    float fresh = blood > old.x + 0.02 ? 1.0 : max(old.y - rate * dt, 0.0);
    float cut = old.z;

    if (blood < 0.004)
    {
        fresh = 0;
        cut = 0;
    }
    else if (blood > 0.03 && old.z < 0.5)
    {
        // Is this texel a cut (a local peak of blood)? Look around it.
        uint w, h;
        t0.GetDimensions(w, h);
        int k = mapScale(w, h);
        int reach = 4 * k;
        int nearReach = 3 * k;
        bool isPeak = blood > 0.12;
        bool nearCut = false;
        for (int y = -reach; y <= reach; y++)
            for (int x = -reach; x <= reach; x++)
            {
                if (x == 0 && y == 0)
                    continue;
                float other = t0.Load(int3(p + int2(x, y), 0)).w;
                if (other > blood + 0.004 && abs(x) <= nearReach && abs(y) <= nearReach)
                    isPeak = false;
                // A plateau next to a known cut belongs to that cut.
                if (!nearCut && other >= blood - 0.004)
                    nearCut = t1.Load(int3(p + int2(x, y), 0)).z > 0.5;
            }
        if (isPeak || nearCut)
            cut = 1;
    }
    return float4(blood, fresh, cut, 0);
}

// ---------------------------------------------------------------------------------------------
// Step F - drips.  t0 = blood map, t1 = state from step A, t2 = drips last tick, t3 = gravity map
// Drip map:  .x = stain left behind   .y = size of the drop on this texel (0 = none)
//            .z = freshness           .w = progress to the next texel; it moves on at 1.0
// Gravity map:  .xy = which way is down on this patch of skin   .z = 1 when known   .w = facing

static const float DROP_MIN = 0.08;   // a smaller drop has run out

// Unit "down" direction on the skin for texel p. steepness: 0 = lying flat, 1 = straight down.
float2 downAt(int2 p, int cell, out float steepness)
{
    float4 g = t3.Load(int3(p / cell, 0));
    float2 d = g.z > 0.5 ? g.xy : float2(0, dir >= 0 ? 1 : -1);
    float len = length(d);
    steepness = len > 0.0001 ? saturate(len) : 0;
    return len > 0.0001 ? d / len : float2(0, 1);
}

// Which of its 8 neighbours the drop on texel p moves to. Every texel can work this out for its
// neighbours, so a drop is handed over without being lost or doubled.
int2 flowStep(int2 p, int cell)
{
    float steepness;
    float2 d = downAt(p, cell, steepness);

    // Now and then a drop swerves, so the streams are not ruler-straight.
    float r = random01(p, (uint)(seed * 0.033) * 7919 + 13);
    float swerve = r < 0.05 ? -0.35 : r > 0.95 ? 0.35 : 0.0;
    d = normalize(float2(d.x - swerve * d.y, swerve * d.x + d.y));

    // Pick the diagonal with the right probability, so the path follows any angle on average.
    float2 a = abs(d);
    int2 s = int2(d.x >= 0 ? 1 : -1, d.y >= 0 ? 1 : -1);
    float pick = random01(p, (uint)seed * 0x85ebca77u + 3);
    if (a.x > a.y)
        return int2(s.x, pick < a.y / a.x ? s.y : 0);
    return int2(pick < a.x / max(a.y, 0.0001) ? s.x : 0, s.y);
}

// How strongly a drop of this size stains a texel "dist" texels away (soft round edge).
float dropStain(float size, float dist, float k)
{
    float m = saturate(size);
    float radius = (0.7 + 2.6 * m) * k;
    return (0.8 + 0.15 * m) * saturate(radius + 0.5 - dist);
}

float4 psF(float4 pos : SV_Position) : SV_Target
{
    int2 p = int2(pos.xy);
    float4 old = t2.Load(int3(p, 0));
    uint w, h;
    t0.GetDimensions(w, h);
    int k = mapScale(w, h);
    float blood = t0.Load(int3(p, 0)).w;
    float4 state = t1.Load(int3(p, 0));

    // Drips off, or the film simulation is doing the job: only let the old stains dry.
    if (flowOn < 0.5 || flowOn > 1.5)
        return float4(old.x, 0, max(old.z - rate * dt, 0.0), 0);

    int cell = 4 * k;                       // one gravity-map texel covers this many blood texels
    float4 g = t3.Load(int3(p / cell, 0));
    float steepness;
    float2 down = downAt(p, cell, steepness);
    int2 down8 = int2(abs(down.x) > 0.3827 ? (down.x > 0 ? 1 : -1) : 0,
                      abs(down.y) > 0.3827 ? (down.y > 0 ? 1 : -1) : 0);
    float slope = smoothstep(0.15, 0.6, steepness);

    // 1. A drop that has finished crossing this texel leaves it...
    bool leaves = old.y > DROP_MIN && old.w >= 1.0;
    float size = leaves ? 0 : old.y;
    float progress = leaves ? 0 : max(old.w, 0.0);
    float fresh = old.z;

    // ...and drops that finish on a neighbour and point here come in. Drops that meet join up.
    float incoming = 0;
    float incomingFresh = 0;
    [unroll] for (int y = -1; y <= 1; y++)
        [unroll] for (int x = -1; x <= 1; x++)
        {
            if (x == 0 && y == 0)
                continue;
            int2 from = p - int2(x, y);
            float4 n = t2.Load(int3(from, 0));
            if (n.y > DROP_MIN && n.w >= 1.0 && all(flowStep(from, cell) == int2(x, y)))
            {
                incoming += n.y;
                incomingFresh = max(incomingFresh, n.z);
            }
        }
    if (incoming > 0)
    {
        size += max(incoming - 0.006 / k, 0.0);     // a drop wets the skin and so gets smaller
        fresh = max(fresh, incomingFresh);
        progress = 0;
    }

    // 2. New drops start at the lower edge of a fresh, wet patch.
    if (steepness > 0.35 && state.y > 0.4 && blood > 0.5 && size <= 0)
    {
        float ahead4 = t0.Load(int3(p + down8 * cell, 0)).w;
        float ahead3 = t0.Load(int3(p + down8 * (3 * k), 0)).w;
        float ahead2 = t0.Load(int3(p + down8 * (2 * k), 0)).w;
        float ahead1 = t0.Load(int3(p + down8 * k, 0)).w;
        float behind = t0.Load(int3(p - down8 * k, 0)).w;
        float ahead = behind < 0.5 ? 1.0 : max(max(ahead1, ahead2), max(ahead3, ahead4));

        // Not where another drop is close by, or where one has already run.
        bool room = true;
        for (int j = -3; j <= 3; j++)
            for (int i = -3; i <= 3; i++)
            {
                float4 n = t2.Load(int3(p + int2(i, j) * k, 0));
                if (n.y > 0 || (n.x > 0.05 && i * down8.x + j * down8.y > 0))
                    room = false;
            }
        if (room && ahead < 0.25 && random01(p, (uint)seed * 0x9e3779b1u) < state.y * 0.04 * dt / k)
        {
            size = 0.5 + 0.6 * random01(p, (uint)seed + 77);
            fresh = state.y;
            progress = 0;
        }
    }

    // 3. Move the drop, or end it.
    float stain = old.x;
    if (size > 0)
    {
        if (size < DROP_MIN || fresh < 0.2)
        {
            stain = max(old.x, 0.95);               // dried up: leaves a dark end point
            size = 0;
        }
        else if (g.z > 0.5 && g.w < -0.25 && slope < 0.45 && size > 0.3 &&
                 random01(p, (uint)seed * 31 + 9) < 0.35)
        {
            // Underside of the chin, nose...: it lets go of the skin. A negative progress tells
            // drops.hlsl to start a falling drop of this size here.
            stain = max(old.x, 0.6);
            progress = -size;
            size = 0;
        }
        else
        {
            float m = saturate(size);
            stain = max(old.x, 0.75 + 0.2 * m);
            float speed = speedScale * k * slope * dt * (3.0 + 9.0 * m);     // big drops run faster
            progress += speed * (0.6 + 0.8 * random01(p, (uint)seed + 5));
        }
    }

    // 4. Paint the stain: under the drop, around nearby drops, and across the stream's width.
    if (size > 0)
        stain = max(stain, 0.8 + 0.15 * saturate(size));
    [unroll] for (int v = -1; v <= 1; v++)
        [unroll] for (int u = -1; u <= 1; u++)
        {
            if (u == 0 && v == 0)
                continue;
            float near = t2.Load(int3(p + int2(u, v), 0)).y;
            if (near > DROP_MIN)
                stain = max(stain, dropStain(near, length(float2(u, v)), k));
        }
    int widest = (int)ceil(3.3 * k);
    for (int q = 2; q <= widest + 1; q++)
    {
        int2 side = int2(-down8.y, down8.x) * q;
        float near = max(t2.Load(int3(p + side, 0)).y, t2.Load(int3(p - side, 0)).y);
        if (near > DROP_MIN)
            stain = max(stain, dropStain(near, q, k));
    }

    // 5. Dry.
    if (size > 0)
        fresh = max(fresh, old.z);
    else if (!(incoming > 0))
        fresh = max(fresh - rate * dt, 0.0);
    return float4(stain, size, stain < 0.01 ? 0.0 : fresh, progress);
}

// ---------------------------------------------------------------------------------------------
// Step B - pack.  t0 = film stain, t1 = state from step A, t2 = drips from step F
// The game only uses the blood map's alpha, so R, G and B are free to carry our data:
//   R = cut (0 or 0.5)     G = stream stain     B = 0.5 + freshness / 2
// The first texel is special: it carries the map's gravity slot number for the skin shaders.
float4 psB(float4 pos : SV_Position) : SV_Target
{
    int2 p = int2(pos.xy);
    float4 state = t1.Load(int3(p, 0));
    float4 drip = t2.Load(int3(p, 0));
    float stream = drip.x;
    float fresh = max(state.y, drip.x > 0.01 ? drip.z : 0.0);

    if (flowOn > 1.5)
    {
        // The film usually runs at half size: blend its four nearest texels.
        float2 f = pos.xy - 0.5;
        if (!(flowOn > 2.5))
            f = f * 0.5 - 0.25;
        int2 i = int2(floor(f));
        float2 t = f - floor(f);
        float2 a = t0.Load(int3(i, 0)).xy;
        float2 b = t0.Load(int3(i + int2(1, 0), 0)).xy;
        float2 c = t0.Load(int3(i + int2(0, 1), 0)).xy;
        float2 d = t0.Load(int3(i + int2(1, 1), 0)).xy;
        float2 film = lerp(lerp(a, b, t.x), lerp(c, d, t.x), t.y);
        stream = max(stream, film.x);
        if (film.x > 0.05)
            fresh = max(fresh, film.y * 0.9);
    }
    if (p.x == 0 && p.y == 0 && mark >= 0)
        return float4(0.5, (mark * 8 + 4) / 255.0, 42.0 / 255.0, 0);
    return float4(state.z * 0.5, stream, fresh * 0.5 + 0.5, 0);
}
