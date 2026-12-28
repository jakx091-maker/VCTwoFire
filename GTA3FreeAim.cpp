// ม็อดทดลอง free aim สำหรับ GTA III (libR1.so, 32 บิต)
#include <mod/amlmod.h>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>

MYMOD(net.example.gta3freeaim, GTA3FreeAim, 3.9, You)

// ปรับความไว ถ้าเล็งกลับทิศให้ใส่เครื่องหมายลบ / เอาลบออก
static const float SENS_X = 1.0f;
static const float SENS_Y = -1.0f;
// ดึงวิถีกระสุนเข้าหาวงขาว: มากขึ้น = กระสุนห่างกลางจอขึ้น, น้อยลง = เข้าใกล้กลางจอ
static const float AIM_SCALE = 0.56f;

// ระยะที่ถอยกล้องเพิ่ม (เมตรในเกม) มากขึ้น = ไกลขึ้น
static const float CAM_BACK = 1.6f;

struct V3 { float x, y, z; };
struct Mouse { bool buttons[7]; float x, y; };

static bool*  useMouseAim = nullptr;
static Mouse* mouse = nullptr;
struct Rect  { float x1, y1, x2, y2; };
struct Color { unsigned char r, g, b, a; };
static void (*DrawRect)(const Rect&, const Color&) = nullptr;
static V3 (*CamFront)(void* camera) = nullptr;
static float moveX = 0, moveY = 0;
static bool  ready = false;

static const int FINGERS = 10;

// จดข้อมูลลงไฟล์เพื่อหาสาเหตุ
static void Note(const char* fmt, ...)
{
    static int lines = 0;
    if (lines >= 600) return;
    FILE* f = fopen("/storage/emulated/0/Android/data/com.rockstar.gta3/files/gta3aim_log.txt", "a");
    if (!f) return;
    ++lines;
    va_list args;
    va_start(args, fmt);
    vfprintf(f, fmt, args);
    va_end(args);
    fputc('\n', f);
    fclose(f);
}
static int getWeaponCalls = 0, stickCalls = 0;
static const float* timeStep = nullptr; // 1.0 = 1/50 วินาที
static float legTime = 0;
static bool down[FINGERS]; // ใช้ทดสอบว่าเกมส่งการแตะมากี่นิ้ว
static bool aimOn[FINGERS];
static int  fx[FINGERS], fy[FINGERS];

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
DECL_HOOK(int, GetWeapon, void* pad)
{
    int original = GetWeapon(pad);
    ++getWeaponCalls;
    if (!OnFoot()) return original;

    // เกมเพิ่งเริ่มยิงหลังมีนิ้วกดใหม่ = ตรงนั้นคือปุ่มยิง
    static int previous = 0;
    if (original && !previous && newId >= 0 && newAge < 10 && down[newId])
    {
        fireX = newX; fireY = newY;
        firing[newId] = true;
        Note("fire button learned %d,%d", fireX, fireY);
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
    // type: 1 = ปล่อย, 2 = กด, 3 = ลาก
    if (id >= 0 && id < FINGERS)
    {
        if (type == 2) down[id] = true;
        if (type == 1 || type == 4) down[id] = false;
        if (type == 2)
        {
            aimOn[id] = x > 806; // ลากเล็งได้เฉพาะครึ่งจอด้านขวา (จอกว้าง 1612)
            newId = id; newX = x; newY = y; newAge = 0;
            firing[id] = OnFire(x, y);
            Note("down id=%d x=%d y=%d fire=%d", id, x, y, (int)firing[id]);
            fx[id] = x; fy[id] = y;
        }
        else if (!aimOn[id])
        {
            fx[id] = x; fy[id] = y;
        }
        else if (aimOn[id])
        {
            if (type == 3) { moveX += x - fx[id]; moveY += y - fy[id]; fx[id] = x; fy[id] = y; }
            if (type == 1 || type == 4) aimOn[id] = false;
        }
        if (type == 1 || type == 4) firing[id] = false;
    }
    TouchEvent(type, id, x, y);
}

DECL_HOOKv(UpdatePads)
{
    UpdatePads();
    mouse->x = moveX * SENS_X;
    mouse->y = moveY * SENS_Y;
    moveX = moveY = 0;
}

DECL_HOOK(int, AimVector, void* camera, float dist, V3 pos, V3& source, V3& target)
{
    int result = AimVector(camera, dist, pos, source, target);
    V3 f = CamFront(camera);
    V3 d = { target.x - source.x, target.y - source.y, target.z - source.z };
    float along = d.x * f.x + d.y * f.y + d.z * f.z;
    if (along <= 0) return result;
    float len = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    // ระยะเยื้องจากกลางกล้องต่อระยะหน้า 1 หน่วย
    V3 off = { d.x / along - f.x, d.y / along - f.y, d.z / along - f.z };
    const float k = (1 - AIM_SCALE) * (4.0f + CAM_BACK); // 4 = ระยะกล้องถึงตัวละครโดยประมาณ
    source = { source.x - off.x * k, source.y - off.y * k, source.z - off.z * k };
    V3 n = { f.x + off.x * AIM_SCALE, f.y + off.y * AIM_SCALE, f.z + off.z * AIM_SCALE };
    float m = len / sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
    target = { source.x + n.x * m, source.y + n.y * m, source.z + n.z * m };
    return result;
}

static bool (*UsingMouseCam)(void* cam) = nullptr;
static void* movedCam = nullptr;
static V3 original, moved;

// ใน CCam: Front อยู่ที่ 0x140 และ Source อยู่ที่ 0x14C (อ่านจาก libR1.so)
DECL_HOOKv(CamProcess, void* cam)
{
    V3& front  = *(V3*)((char*)cam + 0x140);
    V3& source = *(V3*)((char*)cam + 0x14C);
    // คืนค่าเดิมก่อน ไม่ให้ระยะสะสมทุกเฟรม
    if (cam == movedCam && source.x == moved.x && source.y == moved.y && source.z == moved.z)
        source = original;
    movedCam = nullptr;
    CamProcess(cam);
    if (!UsingMouseCam(cam)) return;
    original = source;
    source = { source.x - front.x * CAM_BACK, source.y - front.y * CAM_BACK, source.z - front.z * CAM_BACK };
    moved = source;
    movedCam = cam;
}

DECL_HOOKv(HudDraw)
{
    if (ready) *useMouseAim = true;
    HudDraw();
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
    ++stickCalls;
    return FireHeld() ? 0 : WalkUpDown(pad);
}

DECL_HOOK(short, WalkLeftRight, void* pad)
{
    return FireHeld() ? 0 : WalkLeftRight(pad);
}

DECL_HOOKv(PlayerControl, void* ped)
{
    PlayerControl(ped);

    static int tick = 0;
    bool anyFire = false;
    for (int i = 0; i < FINGERS; ++i) anyFire = anyFire || firing[i];
    if (anyFire && ++tick % 10 == 0)
    {
        char* c = (char*)ped;
        int sl = *(signed char*)(c + 0x4A0);
        void* pd = GetPad(0);
        Note("held: fingers=%d%d%d%d foot=%d ok=%d weapon=%d state=%d stick=%d,%d speed=%.3f,%.3f calls=%d/%d",
             down[0], down[1], down[2], down[3], (int)OnFoot(), (int)FireHeld(),
             *(int*)(c + 0x364 + sl * 24), *(int*)(c + 0x22C), WalkUpDown(pd), WalkLeftRight(pd),
             *(float*)(c + 0x7C), *(float*)(c + 0x80), getWeaponCalls, stickCalls);
        getWeaponCalls = stickCalls = 0;
    }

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
    uintptr_t hud   = aml->GetSym(game, "_ZN4CHud4DrawEv");
    uintptr_t touch = aml->GetSym(game, "_Z14AND_TouchEventiiii");
    uintptr_t pads  = aml->GetSym(game, "_ZN4CPad10UpdatePadsEv");
    if (!hud) return;
    useMouseAim = (bool*)aml->GetSym(game, "_ZN7CCamera20m_bUseMouse3rdPersonE");
    mouse       = (Mouse*)aml->GetSym(game, "_ZN4CPad23NewMouseControllerStateE");
    uintptr_t aim = aml->GetSym(game, "_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_");
    CamFront    = (V3 (*)(void*))aml->GetSym(game, "_ZN7CCamera18FindCamFrontVectorEv");
    uintptr_t process = aml->GetSym(game, "_ZN4CCam7ProcessEv");
    UsingMouseCam = (bool (*)(void*))aml->GetSym(game, "_ZN4CCam22Using3rdPersonMouseCamEv");
    ready = useMouseAim && mouse && touch && pads;
    if (ready)
    {
        HOOK(TouchEvent, touch);
        HOOK(UpdatePads, pads);
        if (aim && CamFront) HOOK(AimVector, aim);
        if (process && UsingMouseCam) HOOK(CamProcess, process);
    }
    DrawRect = (void (*)(const Rect&, const Color&))aml->GetSym(game, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
    HOOK(HudDraw, hud);

    // เดินขณะยิง AK / ลูกซอง (ถ้าหาฟังก์ชันไม่เจอ free aim ยังใช้ได้ตามปกติ)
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
