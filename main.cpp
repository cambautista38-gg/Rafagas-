// M4 + Pistol burst fire mod for GTA SA Android (AML, ARM64).
// Hold fire: shoots N rounds, pauses, shoots again while held (per weapon below).
// Safe by design: if a symbol is not found, the mod logs it and does nothing.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <time.h>
#include <stdint.h>

MYMOD(net.copamor.m16burst, M16Burst, 1.0, Copamor)

// ---- Settings (edit these) ----
struct BurstCfg { int type; int size; int pauseMs; };
static const BurstCfg CFG[] = {
    { 31, 5, 250 },   // M4:     5 rounds, 250 ms pause
    { 22, 3, 180 },   // Pistol: 3 rounds, 180 ms pause
};
static const int RESET_MS = 400;  // no shot for this long -> burst resets

// ---- Game types (opaque) ----
struct CPed; struct CVector; struct CEntity; struct CPad;

typedef bool  (*FireFn)(void* weapon, CPed* owner, CVector* a, CVector* b, CEntity* c, CVector* d, CVector* e);
typedef short (*GetWeaponFn)(CPad* pad, CPed* ped, bool b);
typedef CPed* (*FindPlayerPedFn)(int);

static FireFn          Fire_orig = nullptr;
static GetWeaponFn     GetWeapon_orig = nullptr;
static FindPlayerPedFn FindPlayerPed = nullptr;

static int      g_shots = 0;
static int      g_type = -1;
static int64_t  g_pauseUntil = 0;
static int64_t  g_lastShot = 0;

static int64_t NowMs()
{
    timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

// Count only real shots fired by the player with the M4.
static bool Fire_hook(void* weapon, CPed* owner, CVector* a, CVector* b, CEntity* c, CVector* d, CVector* e)
{
    bool res = Fire_orig(weapon, owner, a, b, c, d, e);
    if (res && weapon && owner == FindPlayerPed(-1))
    {
        // CWeapon: first member is the weapon type (int).
        int type = *(int*)weapon;
        for (const BurstCfg& cfg : CFG)
        {
            if (cfg.type != type) continue;
            int64_t now = NowMs();
            if (type != g_type || now - g_lastShot > RESET_MS) g_shots = 0;
            g_type = type;
            g_lastShot = now;
            if (++g_shots >= cfg.size)
            {
                g_pauseUntil = now + cfg.pauseMs;
                g_shots = 0;
            }
            break;
        }
    }
    return res;
}

// Block the fire button during the pause between bursts (player only).
static short GetWeapon_hook(CPad* pad, CPed* ped, bool b)
{
    short res = GetWeapon_orig(pad, ped, b);
    if (res && ped && ped == FindPlayerPed(-1))
    {
        if (NowMs() < g_pauseUntil) return 0;
    }
    return res;
}

ON_MOD_PRELOAD()
{
    logger->SetTag("M16Burst");
    void* hGTASA = aml->GetLibHandle("libGTASA.so");
    if (!hGTASA) { logger->Error("libGTASA.so not found"); return; }

    void* fire   = (void*)aml->GetSym(hGTASA, "_ZN7CWeapon4FireEP4CPedP7CVectorS3_P7CEntityS3_S3_");
    void* getWpn = (void*)aml->GetSym(hGTASA, "_ZN4CPad9GetWeaponEP4CPedb");
    FindPlayerPed = (FindPlayerPedFn)aml->GetSym(hGTASA, "_Z13FindPlayerPedi");

    if (!fire || !getWpn || !FindPlayerPed)
    {
        logger->Error("Missing symbol(s): Fire=%p GetWeapon=%p FindPlayerPed=%p. Mod disabled.", fire, getWpn, (void*)FindPlayerPed);
        return;
    }
    aml->Hook(fire,   (void*)Fire_hook,      (void**)&Fire_orig);
    aml->Hook(getWpn, (void*)GetWeapon_hook, (void**)&GetWeapon_orig);
    logger->Info("M4 burst hooks installed");
}
