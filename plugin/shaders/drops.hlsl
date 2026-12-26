// Falling drops (experimental, off by default: [Pass] Drops in hardway.ini).
// When a drip lets go of the skin, csSpawn starts a drop there; csUpdate lets it fall;
// vsDrop / psDrop draw it as a small glossy streak over the finished frame.
// They need the position map and the camera, which the skin shaders of v1.0 do not write yet: no drops appear.
#include "common.hlsli"

cbuffer D : register(b0)
{
    float dt;
    float grav;        // world units per second^2, negative = down
    float sizeW;       // drop radius in world units
    uint maxDrops;
    uint texW;         // csSpawn: blood map size.  psDrop: 1 = test against the scene depth
    uint texH;
    float pxW;         // screen size.  csSpawn: pxW holds the tick number (as raw bits)
    float pxH;
};

struct Drop
{
    float3 pos;
    float life;        // seconds left, 0 = unused
    float3 vel;
    float size;
};

Texture2D<float4> t0 : register(t0);
Texture2D<float4> t1 : register(t1);
Texture2D<float4> t2 : register(t2);
Texture2D<float4> t3 : register(t3);
RWStructuredBuffer<Drop> drops : register(u0);
RWByteAddressBuffer counter : register(u1);      // [0] = drops ever made, [4] = made this tick

[numthreads(1, 1, 1)]
void csReset()
{
    counter.Store(4, 0);
}

// t0 = drip map, t1 = position map, t2 = state map, t3 = gravity map
[numthreads(8, 8, 1)]
void csSpawn(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= texW || id.y >= texH)
        return;
    float4 drip = t0.Load(int3(id.xy, 0));
    float released = drip.w;                     // negative = a drip let go here (see psF)
    if (released > -0.01)
    {
        // Or: a wet patch that faces the floor drips by itself once in a while.
        uint cell = mapScale(texW, texH) * 4;
        float4 g = t3.Load(int3(id.xy / cell, 0));
        if (g.z < 0.5 || g.w > -0.3 || length(g.xy) > 0.5)
            return;
        float4 state = t2.Load(int3(id.xy, 0));
        float amount = max(state.x, drip.x);
        float fresh = max(state.y, drip.x > 0.01 ? drip.z : 0.0);
        if (amount < 0.4 || fresh < 0.3)
            return;
        if (random01(int2(id.xy), asuint(pxW)) >= amount * 0.02 * fresh * dt)
            return;
        released = -0.5 * amount;
    }

    // Where in the world is this texel? If its own cell is empty, use the nearest one that is not.
    uint cell = mapScale(texW, texH) * 4;
    int2 c = int2(id.xy / cell);
    float4 m = t1.Load(int3(c, 0));
    float3 place = m.xyz;
    if (m.w < 0.5)
    {
        float best = 1e9;
        for (int y = -3; y <= 3; y++)
            for (int x = -3; x <= 3; x++)
            {
                float4 n = t1.Load(int3(c + int2(x, y), 0));
                float d = x * x + y * y;
                if (n.w > 0.5 && d < best)
                {
                    best = d;
                    place = n.xyz;
                }
            }
        if (best > 1e8)
            return;
    }

    uint n;
    counter.InterlockedAdd(4, 1, n);
    if (n > 1)
        return;                                  // at most two new drops per map and tick
    uint slot;
    counter.InterlockedAdd(0, 1, slot);
    Drop d;
    d.pos = place;
    d.life = 2.5;
    d.vel = 0;
    d.size = sizeW * (0.75 + 0.5 * saturate(-released));
    drops[slot % maxDrops] = d;
}

[numthreads(64, 1, 1)]
void csUpdate(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= maxDrops)
        return;
    Drop d = drops[id.x];
    if (d.life <= 0)
        return;
    d.vel.y += grav * dt;
    d.pos += d.vel * dt;
    d.life -= dt;
    drops[id.x] = d;
}

struct DropVertex
{
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
    float stretch : TEXCOORD1;
    nointerpolation float2 depth : TEXCOORD2;    // x = depth, y = 1 when nearer means bigger
};

DropVertex hidden(float2 uv)
{
    DropVertex o;
    o.pos = float4(2, 2, 0.5, 1);                // off the screen
    o.uv = uv;
    o.stretch = 0;
    o.depth = 0;
    return o;
}

// t1 = the camera: texels 0-3 are the rows of the view-projection matrix, texel 4.w = 1 when known
DropVertex vsDrop(uint vid : SV_VertexID, uint iid : SV_InstanceID)
{
    float2 uv = float2((vid & 1) ? 1.0 : -1.0, (vid & 2) ? 1.0 : -1.0);
    Drop d = drops[iid];
    if (d.life <= 0)
        return hidden(uv);
    if (t1.Load(int3(4, 0, 0)).w < 0.5)
        return hidden(uv);

    float4 rowX = t1.Load(int3(0, 0, 0));
    float4 rowY = t1.Load(int3(1, 0, 0));
    float4 rowZ = t1.Load(int3(2, 0, 0));
    float4 rowW = t1.Load(int3(3, 0, 0));
    float4 wp = float4(d.pos, 1);
    float w = dot(rowW, wp);
    if (w <= 0.001)
        return hidden(uv);
    float2 centre = float2(dot(rowX, wp), dot(rowY, wp)) / w;
    float radius = max(length(rowY.xyz) * d.size / w, 3.0 / pxH);     // at least 3 pixels tall

    // Does depth grow or shrink with distance? Compare with a point very far away.
    float4 farPoint = float4(d.pos + normalize(rowW.xyz) * 100000.0, 1);
    float farW = dot(rowW, farPoint);
    float z = dot(rowZ, wp) / w;
    float reversed = 0;
    if (farW > 0.001)
        reversed = dot(rowZ, farPoint) / farW < z ? 1.0 : 0.0;

    // Stretch the drop along the way it moved in the last 5 ms.
    float4 next = float4(d.pos + d.vel * 0.005, 1);
    float nextW = dot(rowW, next);
    float2 move = 0;
    if (nextW > 0.001)
        move = float2(dot(rowX, next), dot(rowY, next)) / nextW - centre;
    float aspect = pxW / pxH;
    move.x *= aspect;
    float len = length(move);
    float2 along = len > 1e-5 ? move / len : float2(0, -1);
    float halfLen = radius + len * 0.5;
    float side = radius * uv.x;
    float front = halfLen * uv.y - len * 0.5;

    DropVertex o;
    float2 corner = float2(along.x * front - along.y * side, along.x * side + along.y * front);
    o.pos = float4(centre + float2(corner.x * (pxH / pxW), corner.y), 0.5, 1);
    o.uv = uv;
    o.stretch = halfLen / radius;
    o.depth = float2(z, reversed);
    return o;
}

// t2 = the scene depth
float4 psDrop(DropVertex i) : SV_Target
{
    if (texW == 1)
    {
        uint w, h;
        t2.GetDimensions(w, h);
        uint2 p = min(uint2(i.pos.xy / float2(pxW, pxH) * float2(w, h)), uint2(w - 1, h - 1));
        float scene = t2.Load(int3(p, 0)).x;
        bool behind = i.depth.y > 0.5 ? scene > i.depth.x * 1.01 : i.depth.x > scene + 0.0001;
        if (behind)
            discard;
    }
    float r2 = dot(i.uv, i.uv);
    if (r2 > 1)
        discard;
    float bulge = saturate(1 - r2);
    float2 g = i.uv + float2(0.35, 0.4);
    float shine = exp(-14.0 * dot(g, g));
    float3 colour = float3(0.12, 0.004, 0.006) + float3(0.2, 0.011, 0.014) * bulge +
                    float3(0.85, 0.75, 0.75) * shine;
    return float4(colour, saturate((1 - sqrt(r2)) * 4));
}
