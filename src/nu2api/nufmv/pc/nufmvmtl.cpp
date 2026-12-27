// from matohero src/nu2api/nufmv/pc/Bink/dsplay_bink.cpp
struct binkplayer_s;

void BinkPlayerLostDevice(struct binkplayer_s *player);
void BinkPlayerResetDevice(struct binkplayer_s *player);
void NuFmvMtlLostDevice(void);
void NuFmvMtlResetDevice(void);

/* The movie of a material, and whether there is one. */
extern int g_unk036f6044;
extern struct binkplayer_s g_unk03898794;

void NuFmvMtlLostDevice(void) {
    if (g_unk036f6044) {
        BinkPlayerLostDevice(&g_unk03898794);
    }
}

void NuFmvMtlResetDevice(void) {
    if (g_unk036f6044) {
        BinkPlayerResetDevice(&g_unk03898794);
    }
}
