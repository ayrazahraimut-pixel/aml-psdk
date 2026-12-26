#include <mod/amlmod.h>
#include <mod/logger.h>
#include <math.h>
MYMOD(net.enterable.buildings, EnterableBuildings, 1.0, Kamu)
NEEDGAME(com.rockstargames.gtasa)
BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.4.0)
END_DEPLIST()
struct CVector { float x, y, z; };
struct Door { CVector out; CVector in; int interior; };
Door doors[] = {
{{2495.3f,-1687.1f,14.3f},{2496.0f,-1692.1f,1014.7f},3},
{{2244.3f,-1665.6f,15.5f},{207.6f,-109.0f,1005.1f},15},
{{2772.4f,-1628.7f,12.2f},{207.6f,-109.0f,1005.1f},15},
{{2397.6f,-1899.5f,13.6f},{365.0f,-11.9f,1001.9f},9},
{{1199.3f,-918.1f,43.1f},{363.6f,-74.9f,1001.5f},10},
{{2105.0f,-1806.5f,13.6f},{372.4f,-133.5f,1001.3f},5},
{{1368.5f,-1279.8f,13.6f},{285.8f,-85.5f,1001.5f},4},
{{2229.9f,-1721.3f,13.6f},{772.1f,-3.9f,1000.7f},5},
{{2068.4f,-1703.6f,14.1f},{197.1f,-24.6f,1002.3f},17},
{{2071.6f,-1793.6f,13.5f},{411.6f,-52.6f,1001.9f},12},
{{1555.6f,-1675.6f,16.2f},{246.8f,63.9f,1003.6f},6},
{{-1882.4f,866.0f,35.2f},{207.6f,-109.0f,1005.1f},15},
{{-2626.5f,208.6f,4.8f},{285.8f,-85.5f,1001.5f},4},
{{-1213.8f,1830.8f,41.2f},{365.0f,-11.9f,1001.9f},9},
{{-2271.0f,-155.6f,35.3f},{772.1f,-3.9f,1000.7f},5},
{{2029.6f,1007.7f,10.8f},{2019.3f,1017.9f,996.9f},10},
{{2195.9f,1677.0f,12.4f},{2233.8f,1712.3f,1011.8f},1},
{{2812.6f,2422.9f,11.1f},{207.6f,-109.0f,1005.1f},15},
{{2159.5f,943.3f,10.8f},{285.8f,-85.5f,1001.5f},4},
{{2109.0f,2228.9f,11.0f},{365.0f,-11.9f,1001.9f},9},
};
int lastDoor = -1;
int cooldown = 0;
bool inside = false;
void* (*FindPlayerPed)(int) = nullptr;
void (*SetPos)(void*, CVector) = nullptr;
int* currArea = nullptr;
float Dist(CVector a, CVector b) {
    float dx=a.x-b.x, dy=a.y-b.y, dz=a.z-b.z;
    return sqrtf(dx*dx + dy*dy + dz*dz);
}
DECL_HOOKv(CGame_Process) {
    CGame_Process();
    if (!FindPlayerPed || !SetPos) return;
    if (cooldown > 0) { cooldown--; return; }
    void* ped = FindPlayerPed(0);
    if (!ped) return;
    CVector pos = *(CVector*)((uintptr_t)ped + 0x14);
    int total = sizeof(doors) / sizeof(Door);
    if (!inside) {
        for (int i = 0; i < total; i++) {
            if (Dist(pos, doors[i].out) < 1.3f) {
                lastDoor = i; inside = true;
                if (currArea) *currArea = doors[i].interior;
                SetPos(ped, doors[i].in);
                cooldown = 70;
                break;
            }
        }
    } else if (lastDoor >= 0 && Dist(pos, doors[lastDoor].in) < 1.3f) {
        inside = false;
        if (currArea) *currArea = 0;
        SetPos(ped, doors[lastDoor].out);
        cooldown = 70;
        lastDoor = -1;
    }
}
#include <cstdint>

// ---- Buka semua pintu interior (ENEX) ----
typedef void (*SetEnabled_t)(int32_t index, bool enable);
static SetEnabled_t g_SetEnabled = nullptr;
static void** g_ppEntryExitPool = nullptr;

static void EnableAllEntryExits()
{
    if (!g_SetEnabled || !g_ppEntryExitPool) return;
    uintptr_t pool = (uintptr_t)*g_ppEntryExitPool;
    if (!pool) return;

    int8_t* slotFlags = *(int8_t**)(pool + sizeof(void*));
    int32_t count = *(int32_t*)(pool + sizeof(void*) * 2);
    if (!slotFlags || count <= 0 || count > 1000) return;

    for (int32_t i = 0; i < count; i++)
    {
        if (slotFlags[i] & 0x80) continue; // slot kosong, dilewati
        g_SetEnabled(i, true);
    }
}

DECL_HOOKv(EntryExitUpdate)
{
    EnableAllEntryExits();
    EntryExitUpdate();
}
ON_MOD_LOAD() {
    uintptr_t lib = aml->GetLib("libGTASA.so");
    FindPlayerPed = (void*(*)(int))aml->GetSym(lib, "_Z13FindPlayerPedi");
    SetPos = (void(*)(void*, CVector))aml->GetSym(lib, "_ZN7CEntity7SetPosnERK7CVector");
    currArea = (int*)aml->GetSym(lib, "_ZN5CGame8currAreaE");
    HOOKSYM(CGame_Process, lib, "_ZN5CGame7ProcessEv");
    logger->Info("EnterableBuildings Loaded");

    g_ppEntryExitPool = (void**)aml->GetSym(pGTASA, "_ZN17CEntryExitManager16mp_poolEntryExitsE");
g_SetEnabled = (SetEnabled_t)aml->GetSym(pGTASA, "_ZN17CEntryExitManager10SetEnabledEib");
HOOKSYM(EntryExitUpdate, pGTASA, "_ZN17CEntryExitManager6UpdateEv");
