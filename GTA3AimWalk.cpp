// ม็อดเดินขณะยิงสำหรับ GTA III (libR1.so, 32 บิต)
#include <mod/amlmod.h>
#include <math.h>

MYMOD(net.example.gta3aimwalk, GTA3AimWalk, 4.0, You)

struct V3 { float x, y, z; };
static V3 (*CamFront)(void* camera) = nullptr;
static const int FINGERS = 10;
static bool down[FINGERS];
static const float* timeStep = nullptr; // 1.0 = 1/50 วินาที
static float legTime = 0;
static void* (*PlayerPed)() = nullptr;
static void* (*PlayerCar)() = nullptr;
static const unsigned char* userPause = nullptr;
static const unsigned char* codePause = nullptr;
static bool firing[FINGERS];          // นิ้วที่กดปุ่มยิงค้างอยู่

// กำลังเดินเล่นอยู่ (ไม่ใช่เมนู หยุดเกม หรืออยู่บนรถ)
static bool OnFoot()
{
    if (!PlayerPed || !PlayerCar || !userPause || !codePause) return false;
    return !*userPause && !*codePause && PlayerPed() && !PlayerCar();
}

// ตำแหน่งปุ่มยิง เริ่มที่ซ้ายบน แล้วม็อดจำใหม่จากตำแหน่งที่กดแล้วเกมยิง
static int fireX = 137, fireY = 110;
static int newId = -1, newX = 0, newY = 0, newAge = 0; // นิ้วที่เพิ่งกด

static bool OnFire(int x, int y)
{
    return (x - fireX) * (x - fireX) + (y - fireY) * (y - fireY) <= 100 * 100;
}

// สั่งยิงเอง ถึงเกมจะไม่รับปุ่มยิงตอนมีนิ้วอื่นค้างอยู่
// สั่งยิงเอง ถึงเกมจะไม่รับปุ่มยิงตอนมีนิ้วอื่นค้างอยู่
DECL_HOOK(int, GetWeapon, void* pad)
{
    int original = GetWeapon(pad);
    if (!OnFoot()) return original;

    // เกมเพิ่งเริ่มยิงหลังมีนิ้วกดใหม่ = ตรงนั้นคือปุ่มยิง
    static int previous = 0;
    if (original && !previous && newId >= 0 && newAge < 10 && down[newId])
    {
        fireX = newX; fireY = newY;
        firing[newId] = true;
        newId = -1;
    }
    previous = original;
    ++newAge;
    for (int i = 0; i < FINGERS; ++i)
        if (firing[i]) return 255;
    return original;
}

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    if (id >= 0 && id < FINGERS)
    {
        if (type == 2)
        {
            down[id] = true;
            newId = id; newX = x; newY = y; newAge = 0;
            firing[id] = OnFire(x, y);
        }
        else if (type == 1 || type == 4) down[id] = firing[id] = false;
    }
    TouchEvent(type, id, x, y);
}

static const float SPEED = 0.025f;
// ความถี่ก้าวของลูกซอง: น้อยลง = ก้าวช้าลง
static const float STEP_RATE = 0.85f; // ความเร็วเดินขณะยิง

static void* (*GetPad)(int) = nullptr;
static void* (*GetAnim)(void* clump, unsigned int anim) = nullptr;
static void* (*BlendAnim)(void* clump, int group, int anim, float delta) = nullptr;
static void* walkCamera = nullptr;
static bool  walking = false;
static void  (*SetAnimTime)(void* anim, float seconds) = nullptr;
static void* (*AddAnim)(void* clump, int group, int anim) = nullptr;
static int   walkGroup = -1; // กลุ่มท่าเดิน: 0 หน้า, 19 ถอยหลัง, 20 ซ้าย, 21 ขวา
static int   hold = 0; // กันท่าวิ่งแทรกระหว่างจังหวะยิงแต่ละนัด

// กดยิง AK / ลูกซอง / M16 อยู่หรือไม่
// 2 = ปืนพก, 3 = Uzi, 4 = ลูกซอง, 5 = AK, 6 = M16, 9 = ปืนไฟ
static bool IsGun(int weapon)
{
    return (weapon >= 2 && weapon <= 6) || weapon == 9;
}

static bool FireHeld()
{
    if (!OnFoot()) return false;
    char* p = (char*)PlayerPed();
    int slot = *(signed char*)(p + 0x4A0);
    int weapon = *(int*)(p + 0x364 + slot * 24);
    if (!IsGun(weapon)) return false;
    for (int i = 0; i < FINGERS; ++i)
        if (firing[i]) return true;
    return false;
}

// ตอนกดยิง บอกเกมว่าจอยอยู่กลาง ตัวละครจะหยุดวิ่งและเริ่มยิงได้
// (ม็อดยังอ่านค่าจอยจริงผ่านฟังก์ชันเดิมเพื่อพาเดิน)
DECL_HOOK(short, WalkUpDown, void* pad)
{
    return FireHeld() ? 0 : WalkUpDown(pad);
}

DECL_HOOK(short, WalkLeftRight, void* pad)
{
    return FireHeld() ? 0 : WalkLeftRight(pad);
}

DECL_HOOKv(PlayerControl, void* ped)
{
    PlayerControl(ped);

    char* p = (char*)ped;
    void* clump = *(void**)(p + 0x4C);
    if (!clump) return;
    // ตอนนั่ง (ท่า 163/164 จากม็อดหมอบ) ห้ามเดิน ไม่ให้ตัวไถล
    float duck = 0;
    for (int id = 163; id <= 164; ++id)
    {
        void* a = GetAnim(clump, id);
        if (a) duck += *(float*)((char*)a + 0x18);
    }
    if (duck > 0.5f)
    {
        *(float*)(p + 0x7C) = 0;
        *(float*)(p + 0x80) = 0;
        void* walk = GetAnim(clump, 0);
        if (walk) *(float*)((char*)walk + 0x1C) = -8.0f; // เอาท่าเดินออก
        walking = false;
        hold = 0;
        return;
    }

    int slot   = *(signed char*)(p + 0x4A0);
    int weapon = *(int*)(p + 0x364 + slot * 24);
    if (!IsGun(weapon)) hold = 0;
    else if (*(int*)(p + 0x22C) == 16) hold = 25;        // 16 = กำลังยิง
    else if (hold > 0) --hold;
    bool shooting = hold > 0;

    void* pad = GetPad(0);
    float ud = shooting ? -WalkUpDown(pad) / 128.0f : 0;
    float lr = shooting ?  WalkLeftRight(pad) / 128.0f : 0;
    float push = sqrtf(ud * ud + lr * lr);

    if (shooting && push > 0.2f)
    {
        V3 f = CamFront(walkCamera);
        float len = sqrtf(f.x * f.x + f.y * f.y);
        if (len < 0.001f) return;
        f.x /= len; f.y /= len;
        float s = SPEED / (push > 1 ? push : 1);
        *(float*)(p + 0x7C) = (f.x * ud + f.y * lr) * s; // ความเร็วแกน x
        *(float*)(p + 0x80) = (f.y * ud - f.x * lr) * s; // ความเร็วแกน y

        // บังคับขาใช้ท่าเดิน (0) และเอาท่าวิ่ง/ยืนออก แขนยังเป็นท่ายิง
        // เลือกท่าตามทิศจอย: ข้างมากกว่าหน้าหลังใช้ท่าเดินข้าง
        int group = 0;
        if (fabsf(lr) > fabsf(ud)) group = lr < 0 ? 20 : 21;
        else if (ud < 0) group = 19;

        void* walk = GetAnim(clump, 0);
        // สลับท่าได้ไม่ถี่กว่าทุก 12 เฟรม กันจอยแกว่งแล้วสลับรัว
        static int sinceSwitch = 0;
        ++sinceSwitch;
        if (!walking || !walk || (group != walkGroup && sinceSwitch > 12))
        {
            // BlendAnim ทำให้เกมตั้งท่าเก่าทุกท่าให้ "ลบเมื่อจางหมด" จึงไม่สะสมจนค้าง
            BlendAnim(clump, 0, 3, 8.0f);
            walk = AddAnim(clump, group, 0);
            walkGroup = group;
            sinceSwitch = 0;
        }
        if (walk)
        {
            *(float*)((char*)walk + 0x18) = 1.0f;
            *(float*)((char*)walk + 0x1C) = 0;
        }
        static const int others[] = { 1, 2, 3, 4, 5, 6 }; // วิ่ง วิ่งเร็ว ยืน ออกตัว หยุดวิ่ง
        for (int other : others)
        {
            void* a = GetAnim(clump, other);
            if (a)
            {
                *(float*)((char*)a + 0x18) = 0;
                *(float*)((char*)a + 0x1C) = -8.0f;
            }
        }
        walking = true;
        // ลูกซอง: ท่าเดินค้างอยู่เฟรมเดิม จึงเดินเวลาของท่าเอง
        // ใช้ SetCurrentTime ของเกม เพื่อให้คีย์เฟรมขยับตามด้วย
        if (weapon == 4 && walk && timeStep && SetAnimTime)
        {
            float length = (walkGroup == 20 || walkGroup == 21) ? 1.0f : 1.2f; // ความยาวหนึ่งรอบ
            legTime = fmodf(legTime + *timeStep / 50.0f * STEP_RATE, length);
            SetAnimTime(walk, legTime);
        }
    }
    else if (walking)
    {
        walking = false;
        *(float*)(p + 0x7C) = 0;
        *(float*)(p + 0x80) = 0;
        void* walk = GetAnim(clump, 0);
        if (walk) *(float*)((char*)walk + 0x1C) = -8.0f;
        BlendAnim(clump, 0, 3, 8.0f); // กลับท่ายืน
    }
}

ON_MOD_LOAD()
{
    void* game = aml->GetLibHandle("libR1.so");
    if (!game) return;
    uintptr_t touch = aml->GetSym(game, "_Z14AND_TouchEventiiii");
    CamFront = (V3 (*)(void*))aml->GetSym(game, "_ZN7CCamera18FindCamFrontVectorEv");
    if (!touch) return;
    HOOK(TouchEvent, touch);
    GetPad        = (void* (*)(int))aml->GetSym(game, "_ZN4CPad6GetPadEi");
    uintptr_t udKey = aml->GetSym(game, "_ZN4CPad16GetPedWalkUpDownEv");
    uintptr_t lrKey = aml->GetSym(game, "_ZN4CPad19GetPedWalkLeftRightEv");
    GetAnim       = (void* (*)(void*, unsigned int))aml->GetSym(game, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
    BlendAnim     = (void* (*)(void*, int, int, float))aml->GetSym(game, "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
    AddAnim       = (void* (*)(void*, int, int))aml->GetSym(game, "_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
    PlayerPed = (void* (*)())aml->GetSym(game, "_Z13FindPlayerPedv");
    PlayerCar = (void* (*)())aml->GetSym(game, "_Z17FindPlayerVehiclev");
    userPause = (const unsigned char*)aml->GetSym(game, "_ZN6CTimer11m_UserPauseE");
    codePause = (const unsigned char*)aml->GetSym(game, "_ZN6CTimer11m_CodePauseE");
    uintptr_t weaponKey = aml->GetSym(game, "_ZN4CPad9GetWeaponEv");
    if (weaponKey) HOOK(GetWeapon, weaponKey);
    timeStep = (const float*)aml->GetSym(game, "_ZN6CTimer12ms_fTimeStepE");
    SetAnimTime = (void (*)(void*, float))aml->GetSym(game, "_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
    walkCamera    = (void*)aml->GetSym(game, "TheCamera");
    uintptr_t control = aml->GetSym(game, "_ZN10CPlayerPed14ProcessControlEv");
    if (GetPad && udKey && lrKey && CamFront && GetAnim && BlendAnim && walkCamera && control && AddAnim)
        {
        HOOK(PlayerControl, control);
        HOOK(WalkUpDown, udKey);
        HOOK(WalkLeftRight, lrKey);
        }
}
