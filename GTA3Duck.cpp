// ปุ่มหมอบสำหรับ GTA III (libR1.so)
#include <mod/amlmod.h>
#include <stdio.h>

MYMOD(net.example.gta3duck, GTA3Duck, 4.1, You)

struct Rect  { float x1, y1, x2, y2; };
struct Color { unsigned char r, g, b, a; };
struct Run   { unsigned char x, y, w, h, r, g, b, a; };

// ตำแหน่งปุ่ม (พิกเซล)
static const Rect BTN = { 1270, 520, 1380, 630 };
// พื้นที่ปุ่มกระโดดของเกม (ไม่รับการแตะตอนหมอบ)
static const Rect JUMP = { 1470, 330, 1590, 446 };

static const Run DUCK_ICON[] = {
{8,0,1,1,0,0,0,64},{9,0,2,1,0,0,0,192},{11,0,4,1,0,0,0,255},{15,0,2,1,0,0,0,192},{17,0,1,1,0,0,0,64},
{6,1,1,1,0,0,0,64},{7,1,2,1,0,0,0,255},{9,1,1,1,0,0,0,192},{10,1,6,1,0,0,0,128},{16,1,1,1,0,0,0,192},
{17,1,2,1,0,0,0,255},{19,1,1,1,0,0,0,64},{5,2,1,1,0,0,0,192},{6,2,1,1,0,0,0,255},{7,2,1,1,0,0,0,192},
{8,2,1,1,0,0,0,128},{9,2,8,2,0,0,0,64},{17,2,1,1,0,0,0,128},{18,2,1,1,0,0,0,192},{19,2,1,1,0,0,0,255},
{20,2,1,1,0,0,0,192},{4,3,1,2,0,0,0,192},{5,3,1,1,0,0,0,255},{6,3,1,1,0,0,0,128},{7,3,2,7,0,0,0,64},
{17,3,2,2,0,0,0,64},{19,3,1,1,0,0,0,128},{20,3,1,1,0,0,0,255},{21,3,1,2,0,0,0,192},{3,4,1,1,0,0,0,192},
{5,4,1,1,0,0,0,128},{6,4,1,18,0,0,0,64},{9,4,4,2,0,0,0,64},{13,4,1,1,0,64,128,128},{14,4,2,1,64,192,192,192},
{16,4,1,1,64,128,192,128},{19,4,1,18,0,0,0,64},{20,4,1,1,0,0,0,128},{22,4,1,1,0,0,0,192},{2,5,1,1,0,0,0,192},
{3,5,1,1,0,0,0,255},{4,5,1,1,0,0,0,128},{5,5,1,16,0,0,0,64},{13,5,1,2,64,128,192,192},{14,5,3,2,64,192,255,255},
{17,5,1,1,64,64,64,128},{18,5,1,7,0,0,0,64},{20,5,1,16,0,0,0,64},{21,5,1,1,0,0,0,128},{22,5,1,1,0,0,0,255},
{23,5,1,1,0,0,0,192},{1,6,1,1,0,0,0,64},{2,6,1,1,0,0,0,255},{3,6,1,1,0,0,0,128},{4,6,1,14,0,0,0,64},
{9,6,3,1,0,0,0,64},{12,6,1,1,64,64,64,64},{17,6,1,1,0,64,64,128},{21,6,1,14,0,0,0,64},{22,6,1,1,0,0,0,128},
{23,6,1,1,0,0,0,255},{24,6,1,1,0,0,0,64},{1,7,1,2,0,0,0,255},{2,7,1,1,0,0,0,192},{3,7,1,12,0,0,0,64},
{9,7,1,1,0,0,0,64},{10,7,1,1,0,64,64,128},{11,7,1,1,64,192,192,192},{12,7,3,1,64,192,255,255},{15,7,1,1,128,192,255,255},
{16,7,1,1,64,192,192,255},{17,7,1,1,0,0,64,64},{22,7,1,12,0,0,0,64},{23,7,1,1,0,0,0,192},{24,7,1,2,0,0,0,255},
{0,8,1,1,0,0,0,64},{2,8,1,1,0,0,0,128},{9,8,1,1,64,64,64,128},{10,8,1,2,64,192,255,255},{11,8,2,1,128,192,255,255},
{13,8,1,1,64,192,255,255},{14,8,1,1,64,128,192,192},{15,8,1,1,64,128,128,128},{16,8,1,1,64,64,128,128},{17,8,1,2,0,0,0,64},
{23,8,1,1,0,0,0,128},{25,8,1,1,0,0,0,64},{0,9,2,1,0,0,0,192},{2,9,1,8,0,0,0,64},{9,9,1,1,64,192,192,255},
{11,9,1,3,128,192,255,255},{12,9,1,1,64,192,255,255},{13,9,2,1,128,192,255,255},{15,9,1,1,64,64,128,128},{16,9,1,1,0,0,0,64},
{23,9,1,8,0,0,0,64},{24,9,2,1,0,0,0,192},{0,10,1,1,0,0,0,192},{1,10,1,6,0,0,0,128},{7,10,1,3,0,0,0,64},
{8,10,1,1,64,128,128,128},{9,10,1,1,128,192,255,255},{10,10,1,1,128,128,192,255},{12,10,1,1,128,128,192,255},{13,10,1,1,128,128,255,255},
{14,10,1,1,128,128,192,255},{15,10,1,1,128,128,255,255},{16,10,1,1,64,128,192,192},{17,10,1,1,64,64,128,128},{24,10,1,6,0,0,0,128},
{25,10,1,1,0,0,0,192},{0,11,1,4,0,0,0,255},{8,11,1,2,128,128,192,192},{9,11,1,2,128,192,192,255},{10,11,1,2,128,128,255,255},
{12,11,1,1,128,128,255,255},{13,11,1,1,64,128,128,128},{14,11,1,1,0,0,0,64},{15,11,1,1,128,128,192,192},{16,11,1,1,128,128,192,255},
{17,11,1,1,128,192,255,255},{25,11,1,4,0,0,0,255},{11,12,1,1,128,192,192,255},{12,12,2,1,128,128,192,192},{14,12,2,2,128,128,192,255},
{16,12,1,1,128,128,192,192},{17,12,1,1,128,128,192,255},{18,12,1,1,0,64,64,64},{7,13,1,1,0,64,64,64},{8,13,2,1,128,192,255,255},
{10,13,1,2,128,128,192,255},{11,13,2,1,128,128,255,255},{13,13,1,2,128,128,192,255},{16,13,1,1,128,128,255,255},{17,13,1,1,128,128,128,128},
{18,13,1,10,0,0,0,64},{7,14,1,1,64,64,64,128},{8,14,2,1,192,192,192,255},{11,14,2,1,128,128,192,255},{14,14,1,2,128,128,192,192},
{15,14,1,1,192,128,192,255},{16,14,2,1,128,128,192,192},{0,15,1,2,0,0,0,192},{7,15,1,3,0,0,0,64},{8,15,1,1,192,128,255,255},
{9,15,1,1,192,128,192,255},{10,15,1,1,192,192,192,255},{11,15,1,1,192,128,255,255},{12,15,1,1,192,128,192,255},{13,15,1,1,128,128,192,192},
{15,15,1,1,192,192,255,255},{16,15,1,1,128,128,192,192},{17,15,1,1,64,64,64,64},{25,15,1,2,0,0,0,192},{1,16,1,1,0,0,0,192},
{8,16,1,1,192,128,192,192},{9,16,1,1,192,192,255,255},{10,16,2,1,192,128,192,255},{12,16,1,1,192,192,192,255},{13,16,1,1,192,128,255,255},
{14,16,1,1,192,192,255,255},{15,16,1,1,192,128,192,255},{16,16,1,1,64,64,64,128},{17,16,1,4,0,0,0,64},{24,16,1,1,0,0,0,192},
{0,17,1,1,0,0,0,64},{1,17,1,2,0,0,0,255},{2,17,1,1,0,0,0,128},{8,17,1,1,64,64,64,128},{9,17,2,1,192,128,192,192},
{11,17,4,2,192,128,192,255},{15,17,1,2,192,128,255,255},{16,17,1,1,128,128,192,192},{23,17,1,1,0,0,0,128},{24,17,1,2,0,0,0,255},
{25,17,1,1,0,0,0,64},{2,18,1,1,0,0,0,192},{7,18,1,1,64,64,64,128},{8,18,2,1,192,128,255,255},{10,18,1,2,192,128,192,255},
{16,18,1,1,192,128,192,255},{23,18,1,1,0,0,0,192},{1,19,1,1,0,0,0,64},{2,19,1,1,0,0,0,255},{3,19,1,1,0,0,0,128},
{7,19,1,4,0,0,0,64},{8,19,2,2,192,128,192,255},{11,19,3,1,192,128,192,192},{14,19,1,1,192,128,192,255},{15,19,1,1,192,128,192,192},
{16,19,1,1,128,64,128,128},{22,19,1,1,0,0,0,128},{23,19,1,1,0,0,0,255},{24,19,1,1,0,0,0,64},{2,20,1,1,0,0,0,192},
{3,20,1,1,0,0,0,255},{4,20,1,1,0,0,0,128},{10,20,3,1,0,0,0,64},{13,20,1,1,128,64,128,128},{14,20,1,1,255,192,255,255},
{15,20,1,1,255,128,192,255},{16,20,1,2,192,128,192,192},{17,20,1,1,64,64,64,128},{21,20,1,1,0,0,0,128},{22,20,1,1,0,0,0,255},
{23,20,1,1,0,0,0,192},{3,21,2,1,0,0,0,192},{5,21,1,1,0,0,0,128},{8,21,1,1,192,128,192,128},{9,21,1,1,255,128,192,192},
{10,21,1,1,128,128,128,128},{11,21,2,3,0,0,0,64},{13,21,1,1,64,64,64,128},{14,21,2,1,192,128,192,192},{17,21,1,1,192,128,192,128},
{20,21,1,1,0,0,0,128},{21,21,2,1,0,0,0,192},{4,22,1,1,0,0,0,192},{5,22,1,1,0,0,0,255},{6,22,1,1,0,0,0,128},
{8,22,3,1,0,0,0,64},{13,22,5,1,0,0,0,64},{19,22,1,1,0,0,0,128},{20,22,1,1,0,0,0,255},{21,22,1,1,0,0,0,192},
{5,23,1,1,0,0,0,192},{6,23,1,1,0,0,0,255},{7,23,1,1,0,0,0,192},{8,23,1,1,0,0,0,128},{9,23,2,1,0,0,0,64},
{13,23,4,1,0,0,0,64},{17,23,1,1,0,0,0,128},{18,23,1,1,0,0,0,192},{19,23,1,1,0,0,0,255},{20,23,1,1,0,0,0,192},
{6,24,1,1,0,0,0,64},{7,24,2,1,0,0,0,255},{9,24,1,2,0,0,0,192},{10,24,6,1,0,0,0,128},{16,24,1,2,0,0,0,192},
{17,24,2,1,0,0,0,255},{19,24,1,1,0,0,0,64},{8,25,1,1,0,0,0,64},{10,25,1,1,0,0,0,192},{11,25,4,1,0,0,0,255},
{15,25,1,1,0,0,0,192},{17,25,1,1,0,0,0,64},
};

static void* (*FindPlayerPed)() = nullptr;
static void* (*GetAnim)(void* clump, unsigned int anim) = nullptr;
static void* (*BlendAnim)(void* clump, int group, int anim, float delta) = nullptr;
static void  (*DrawRect)(const Rect&, const Color&) = nullptr;
static void  (*SetDuck)(void* ped, unsigned int ms) = nullptr;
static void  (*ClearDuck)(void* ped) = nullptr;
static void* (*FindPlayerVehicle)() = nullptr;
static bool inVehicle = false;
static int  finger = -1;
static bool wantDuck = false, wasDuck = false;

static void* Clump(void* ped) { return *(void**)((char*)ped + 0x4C); }

// ความเร็วย่อตัว: น้อยลง = ช้าลง (0.06 ≈ ครึ่งวินาทีที่ 30 เฟรม/วินาที)
static const float SIT_SPEED = 0.06f;
static float sit = 0; // 0 = ยืน, 1 = นั่งสุด

static void SetWeight(void* anim, float amount)
{
    if (!anim) return;
    *(float*)((char*)anim + 0x18) = amount * sit;
    *(float*)((char*)anim + 0x1C) = 0;
}

static bool KeepDuckPose(void* ped)
{
    if (!wantDuck || ped != FindPlayerPed() || !Clump(ped)) return false;
    // 163 = นั่งถืออาวุธ, 164 = เอวกับขา ใช้ตอนยิง
    bool attacking = *(int*)((char*)ped + 0x22C) == 16; // 16 = กำลังยิง
    void* full = GetAnim(Clump(ped), 163);
    void* legs = GetAnim(Clump(ped), 164);
    if ((!full || !legs) && !attacking)
    {
        if (!legs) BlendAnim(Clump(ped), 0, 164, 4.0f);
        if (!full) BlendAnim(Clump(ped), 0, 163, 4.0f);
        full = GetAnim(Clump(ped), 163);
        legs = GetAnim(Clump(ped), 164);
    }
    SetWeight(full, attacking ? 0.0f : 1.0f);
    SetWeight(legs, attacking ? 1.0f : 0.0f);
    // 10 = ท่ายืนถืออาวุธใหญ่ ถ้าซ้อนกับท่านั่งจะทำให้ขาจมดิน จึงปิดไว้
    void* armed = GetAnim(Clump(ped), 10);
    if (armed)
    {
        *(float*)((char*)armed + 0x18) = 0;
        *(float*)((char*)armed + 0x1C) = 0;
    }
    return true;
}

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    if (finger == id)
    {
        if (type == 1) finger = -1;
        return;
    }
    if (!inVehicle && type == 2 && x >= BTN.x1 && x <= BTN.x2 && y >= BTN.y1 && y <= BTN.y2)
    {
        finger = id;
        wantDuck = !wantDuck;
        return;
    }
    static int blocked = -1;
    if (id == blocked)
    {
        if (type == 1) blocked = -1;
        return;
    }
    if (wantDuck && !inVehicle && type == 2 && x >= JUMP.x1 && x <= JUMP.x2 && y >= JUMP.y1 && y <= JUMP.y2)
    {
        blocked = id;
        return;
    }
    TouchEvent(type, id, x, y);
}

DECL_HOOKv(SetRealMoveAnim, void* ped)
{
    if (!KeepDuckPose(ped)) SetRealMoveAnim(ped);
}

DECL_HOOKv(SetMoveAnim, void* ped)
{
    if (!KeepDuckPose(ped)) SetMoveAnim(ped);
}

// วัดความสูงกระดูก (อ่านอย่างเดียว) เพื่อตั้งให้เท้าติดพื้นเท่าตอนยืน
// RwFrame: ตำแหน่ง modelling ที่ 0x40, ตำแหน่งในโลกที่ 0x80, ลูก 0x98, พี่น้อง 0x9C
static void DumpFrame(FILE* f, char* frame, int depth, float baseZ)
{
    if (!frame || depth > 8) return;
    float* local = (float*)(frame + 0x40);
    float* world = (float*)(frame + 0x80);
    fprintf(f, " %d:%.3f,%.3f,%.3f,%.3f", depth, local[0], local[1], local[2], world[2] - baseZ);
    DumpFrame(f, *(char**)(frame + 0x98), depth + 1, baseZ);
    if (depth > 0) DumpFrame(f, *(char**)(frame + 0x9C), depth, baseZ);
}

static void LogFeet(void* ped)
{
    static int frame = 0, lines = 0;
    if (++frame % 30 || lines >= 60) return;
    char* top = *(char**)((char*)Clump(ped) + 4);
    if (!top) return;
    FILE* f = fopen("/storage/emulated/0/Android/data/com.rockstar.gta3/files/duck_feet.txt", "a");
    if (!f) return;
    ++lines;
    fprintf(f, "%s |", wantDuck ? "SIT" : "STAND");
    DumpFrame(f, top, 0, ((float*)(top + 0x80))[2]);
    fprintf(f, "\n");
    fclose(f);
}

DECL_HOOKv(HudDraw)
{
    HudDraw();
    void* ped = FindPlayerPed();
    inVehicle = ped && FindPlayerVehicle() != nullptr;
    if (inVehicle) wantDuck = false; // ขึ้นรถแล้วเลิกหมอบ
    if (wantDuck && !wasDuck && ped)
    {
        *(unsigned int*)((char*)ped + 0x4F0) = 0;
        // ไม่เรียก SetDuck เพราะเกมจะล็อกการยิง ใช้แค่ท่านั่ง
    }
    if (wasDuck && !wantDuck && ped && Clump(ped))
    {
        *(unsigned int*)((char*)ped + 0x15C) &= ~0x10u;
        *(unsigned int*)((char*)ped + 0x4F0) = 0;
        void* duck = GetAnim(Clump(ped), 163);
        if (duck) *(float*)((char*)duck + 0x1C) = -3.0f;
        void* low = GetAnim(Clump(ped), 164);
        if (low) *(float*)((char*)low + 0x1C) = -3.0f;
        // ลบท่ายืนถืออาวุธที่ปิดไว้ เกมจะใส่กลับเองถ้าอาวุธต้องใช้
        void* armed = GetAnim(Clump(ped), 10);
        if (armed) *(float*)((char*)armed + 0x1C) = -4.0f;
        if (!inVehicle) BlendAnim(Clump(ped), 0, 3, 3.0f); // 3 = ท่ายืน
    }
    wasDuck = wantDuck;
    if (!wantDuck) sit = 0;
    else if (sit < 1) { sit += SIT_SPEED; if (sit > 1) sit = 1; }
    if (ped) KeepDuckPose(ped);
    if (ped && Clump(ped) && !FindPlayerVehicle()) LogFeet(ped);
    if (inVehicle) return; // อยู่บนรถ: ซ่อนปุ่ม
    const float cell = (BTN.x2 - BTN.x1) / 26;
    for (const Run& n : DUCK_ICON)
    {
        Color c = { n.r, n.g, n.b, (unsigned char)(wantDuck && n.a < 255 ? 180 : n.a) };
        DrawRect({ BTN.x1 + n.x * cell, BTN.y1 + n.y * cell,
                   BTN.x1 + (n.x + n.w) * cell, BTN.y1 + (n.y + n.h) * cell }, c);
    }
}

ON_MOD_LOAD()
{
    void* game = aml->GetLibHandle("libR1.so");
    if (!game) return;
    FindPlayerPed     = (void* (*)())aml->GetSym(game, "_Z13FindPlayerPedv");
    GetAnim   = (void* (*)(void*, unsigned int))aml->GetSym(game, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
    BlendAnim = (void* (*)(void*, int, int, float))aml->GetSym(game, "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
    DrawRect  = (void (*)(const Rect&, const Color&))aml->GetSym(game, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
    SetDuck   = (void (*)(void*, unsigned int))aml->GetSym(game, "_ZN4CPed7SetDuckEj");
    ClearDuck = (void (*)(void*))aml->GetSym(game, "_ZN4CPed9ClearDuckEv");
    if (!SetDuck || !ClearDuck) return;
    FindPlayerVehicle = (void* (*)())aml->GetSym(game, "_Z17FindPlayerVehiclev");
    if (!FindPlayerVehicle) return;
    uintptr_t touch   = aml->GetSym(game, "_Z14AND_TouchEventiiii");
    uintptr_t hud     = aml->GetSym(game, "_ZN4CHud4DrawEv");
    uintptr_t real    = aml->GetSym(game, "_ZN10CPlayerPed15SetRealMoveAnimEv");
    uintptr_t move    = aml->GetSym(game, "_ZN10CPlayerPed11SetMoveAnimEv");
    if (!FindPlayerPed || !GetAnim || !BlendAnim || !DrawRect
        || !touch || !hud || !real || !move) return;
    HOOK(TouchEvent, touch);
    HOOK(HudDraw, hud);
    HOOK(SetRealMoveAnim, real);
    HOOK(SetMoveAnim, move);
}
