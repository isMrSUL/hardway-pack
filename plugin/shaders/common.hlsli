// Helpers shared by the Hardway Pack shaders.
#ifndef HARDWAY_COMMON_HLSLI
#define HARDWAY_COMMON_HLSLI

// Integer mixer: turns any number into well-scrambled bits.
uint mixBits(uint h)
{
    h ^= h >> 16;
    h *= 0x7feb352d;
    h ^= h >> 15;
    h *= 0x846ca68b;
    h ^= h >> 16;
    return h;
}

// Random 0..1 for a texel, different for every "salt".
float random01(int2 p, uint salt)
{
    uint h = mixBits((uint)p.x * 0x8da6b343u ^ (uint)p.y * 0xd8163841u ^ salt * 0xcb1ab31fu);
    return (h & 0xffffff) / 16777216.0;
}

// The game's blood maps are 512x512 (head) or 1024x512 (body). With HiRes on they are a multiple of
// that; this returns the multiple, so distances stay the same size on the skin.
int mapScale(uint w, uint h)
{
    return max(1, (int)(w >> (w == h ? 9 : 10)));
}

#endif
