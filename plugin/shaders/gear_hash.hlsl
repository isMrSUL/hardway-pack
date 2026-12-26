// One-line jobs on the "gear hash", the buffer the game shaders share blood through.
RWByteAddressBuffer g_hashStamp : register(u0);

// The clock: +1 every tick.
[numthreads(1, 1, 1)]
void csStamp()
{
    g_hashStamp.InterlockedAdd(0, 1);
}

// +1 every new match: older stains no longer count, and the mat starts clean.
[numthreads(1, 1, 1)]
void csGen()
{
    g_hashStamp.InterlockedAdd(4, 1);
}

// Remember the time the match started (the mat gets dirty from here on).
[numthreads(1, 1, 1)]
void csMark()
{
    g_hashStamp.Store(0x2080010, g_hashStamp.Load(0));
}
