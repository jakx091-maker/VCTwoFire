// VC Ragdoll (แบบจำลอง) - GTA Vice City 1.09 (AML, armeabi-v7a)
// คนที่โดนรถชน ระเบิด หรือปืนแรง จะกระเด็นแรงขึ้น
#include <mod/amlmod.h>
#include <math.h>
#include <stdint.h>

MYMOD(net.custom.vcragdoll, VCRagdoll, 1.1, User)

// ปรับความแรง: POWER = ไปด้านข้าง, LIFT = ลอยขึ้น
static const float POWER = 1.0f;
static const float LIFT  = 1.0f;

static void (*MoveForce)(void*, float, float, float);
static void* (*FindPed)();

static float* Pos(void* entity) { return (float*)((char*)entity + 0x34); }

// รถชน: เกมใช้ฟังก์ชันนี้ ยกตัวให้พ้นพื้น แล้วดันต่อเนื่องสองสามเฟรม
static void* flying = nullptr;
static float flyX, flyY;
static int flyFrames = 0;

DECL_HOOKv(KillPedWithCar, void* ped, void* car, float impulse)
{
    KillPedWithCar(ped, car, impulse);
    if (ped == FindPed() || !car || impulse < 6.0f || (flying == ped && flyFrames > 0)) return;

    float x = Pos(ped)[0] - Pos(car)[0], y = Pos(ped)[1] - Pos(car)[1];
    float len = sqrtf(x * x + y * y);
    if (len > 0.01f) { x /= len; y /= len; }
    Pos(ped)[2] += 0.5f; // พ้นพื้นก่อน ไม่งั้นแรงถูกล้างทิ้ง
    flying = ped; flyX = x; flyY = y; flyFrames = 4;
    aml->ShowToast(false, "ragdoll: ชนแรง %.1f", impulse);
}

DECL_HOOKv(GameProcess)
{
    GameProcess();
    if (flyFrames <= 0) return;
    --flyFrames;
    MoveForce(flying, flyX * 5 * POWER, flyY * 5 * POWER, 4 * LIFT);
}

DECL_HOOK(int, InflictDamage, void* ped, void* by, int weapon, float damage, int piece, unsigned char dir)
{
    int result = InflictDamage(ped, by, weapon, damage, piece, dir);
    if (!(result & 0xFF) || ped == FindPed()) return result; // ไม่ทำกับผู้เล่น

    float side = 0, up = 0;
    if (weapon == 41)                 { side = 18; up = 16; } // ระเบิด
    else if (weapon >= 19 && weapon <= 21) { side = 9;  up = 4; }  // ลูกซอง
    else if (weapon == 28 || weapon == 29) { side = 7;  up = 2; }  // สไนเปอร์
    else return result;

    float x = 0, y = 0;
    if (by && by != ped)
    {
        x = Pos(ped)[0] - Pos(by)[0];
        y = Pos(ped)[1] - Pos(by)[1];
        float len = sqrtf(x * x + y * y);
        if (len > 0.01f) { x /= len; y /= len; }
    }
    MoveForce(ped, x * side * POWER, y * side * POWER, up * LIFT);
    return result;
}

ON_MOD_LOAD()
{
    void* game = (void*)aml->GetLibHandle("libGTAVC.so");
    if (!game) return;
    uintptr_t hit = aml->GetSym(game, "_ZN4CPed13InflictDamageEPv11eWeaponTypef14ePedPieceTypesh");
    MoveForce = (void(*)(void*, float, float, float))aml->GetSym(game, "_ZN9CPhysical14ApplyMoveForceEfff");
    FindPed = (void*(*)())aml->GetSym(game, "_Z13FindPlayerPedv");
    if (!hit || !MoveForce || !FindPed) return;
    HOOK(InflictDamage, hit);
    uintptr_t run = aml->GetSym(game, "_ZN4CPed14KillPedWithCarEP8CVehiclef");
    uintptr_t process = aml->GetSym(game, "_ZN5CGame7ProcessEv");
    if (run && process) { HOOK(KillPedWithCar, run); HOOK(GameProcess, process); }
    aml->ShowToast(true, "VC Ragdoll โหลดแล้ว");
}
