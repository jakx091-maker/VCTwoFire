// ม็อดทดลอง free aim สำหรับ GTA III (libR1.so, 32 บิต)
#include <mod/amlmod.h>
#include <math.h>

MYMOD(net.example.gta3freeaim, GTA3FreeAim, 2.7, You)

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
static bool down[FINGERS]; // ใช้ทดสอบว่าเกมส่งการแตะมากี่นิ้ว
static bool aimOn[FINGERS];
static int  fx[FINGERS], fy[FINGERS];

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    // type: 1 = ปล่อย, 2 = กด, 3 = ลาก
    if (id >= 0 && id < FINGERS)
    {
        if (type == 2) down[id] = true;
        if (type == 1 || type == 4) down[id] = false;
        if (type == 2)
        {
            bool fireButton = x < 230 && y < 210; // ปุ่มยิงซ้ายบน: กดค้างแล้วลากเพื่อเล็งได้
            aimOn[id] = x > 500 || fireButton;
            fx[id] = x; fy[id] = y;
        }
        else if (aimOn[id])
        {
            if (type == 3) { moveX += x - fx[id]; moveY += y - fy[id]; fx[id] = x; fy[id] = y; }
            if (type == 1 || type == 4) aimOn[id] = false;
        }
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

static const float SPEED = 0.03f; // ความเร็วเดินขณะยิง

static void* (*GetPad)(int) = nullptr;
static short (*WalkUpDown)(void* pad) = nullptr;
static short (*WalkLeftRight)(void* pad) = nullptr;
static void* (*GetAnim)(void* clump, unsigned int anim) = nullptr;
static void* (*BlendAnim)(void* clump, int group, int anim, float delta) = nullptr;
static void* walkCamera = nullptr;
static bool  walking = false;
static void* (*AddAnim)(void* clump, int group, int anim) = nullptr;
static int   walkGroup = -1; // กลุ่มท่าเดิน: 0 หน้า, 19 ถอยหลัง, 20 ซ้าย, 21 ขวา
static int   hold = 0; // กันท่าวิ่งแทรกระหว่างจังหวะยิงแต่ละนัด

// ตรึงท่าส่วนบน: ค้างท่ายิงไว้ระหว่างจังหวะนัด
static const float AIM_TIME = 0.25f; // เฟรมที่ค้าง (วินาที) ปรับถ้าปืนไม่ตรงท่าเล็ง
static void* (*MainPartial)(void* clump) = nullptr;
static void  (*SetTime)(void* assoc, float t) = nullptr;
static int aimAnim = -1;

static void HoldUpperBody(void* clump, bool active, bool firing)
{
    if (!MainPartial || !SetTime) return;
    if (!active)
    {
        void* a = aimAnim >= 0 ? GetAnim(clump, aimAnim) : nullptr;
        if (a) *(float*)((char*)a + 0x1C) = -8.0f;
        aimAnim = -1;
        return;
    }
    if (firing) // จำหมายเลขท่ายิงของปืนที่ใช้อยู่
    {
        void* m = MainPartial(clump);
        for (int id = 0; m && id < 170; ++id)
            if (id != 163 && id != 164 && GetAnim(clump, id) == m) { aimAnim = id; break; }
    }
    if (aimAnim < 0) return;
    void* a = GetAnim(clump, aimAnim);
    if (!a) a = AddAnim(clump, 0, aimAnim);
    if (!a) return;
    *(float*)((char*)a + 0x18) = 1.0f;
    *(float*)((char*)a + 0x1C) = 0;
    *(float*)((char*)a + 0x24) = firing ? 1.0f : 0.0f; // ความเร็วท่า
    if (!firing) SetTime(a, AIM_TIME);
}

// ล็อกกระดูกส่วนบน: จำท่าเล็งไว้ แล้วเขียนทับหลังเกมอัปเดตแอนิเมชันทุกเฟรม
static const char* BONES[] = { "Smid", "Storso", "Shead", "Supperarml", "Supperarmr",
                               "Slowerarml", "Slowerarmr", "SLhand", "SRhand" };
static const int NB = sizeof(BONES) / sizeof(BONES[0]);
static const int CAPTURE_AFTER = 12; // รอกี่เฟรมหลังเริ่มยิงให้ยกปืนสุดก่อนจำท่า
static void* (*FindBone)(void* clump, const char* name) = nullptr;
static void* lockClump = nullptr; // null = ไม่ล็อก
static int   lockFrames = 0;
static float pose[NB][12];

DECL_HOOKv(UpdateAnims, void* clump, float dt)
{
    UpdateAnims(clump, dt);
    if (clump != lockClump || !FindBone) return;
    if (lockFrames <= CAPTURE_AFTER) ++lockFrames;
    if (lockFrames < CAPTURE_AFTER) return;
    for (int i = 0; i < NB; ++i)
    {
        void* bone = FindBone(clump, BONES[i]);
        if (!bone) continue;
        char* frame = *(char**)((char*)bone + 0x10);
        if (!frame) continue;
        float* m = (float*)(frame + 0x10); // เมทริกซ์ของกระดูก
        for (int k = 0; k < 12; ++k)
        {
            if (k % 4 == 3) continue;
            if (lockFrames == CAPTURE_AFTER) pose[i][k] = m[k];
            else m[k] = pose[i][k];
        }
    }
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
        lockClump = nullptr;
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
    if (weapon < 4 || weapon > 6) hold = 0;              // 4 = ลูกซอง, 5 = AK, 6 = M16
    else if (*(int*)(p + 0x22C) == 16) hold = 25;        // 16 = กำลังยิง
    else if (hold > 0) --hold;
    bool shooting = hold > 0;
    static int lockWeapon = -1;
    if (!shooting || weapon != lockWeapon) lockFrames = 0; // จำท่าใหม่
    lockWeapon = weapon;
    lockClump = shooting ? clump : nullptr;
    HoldUpperBody(clump, shooting, *(int*)(p + 0x22C) == 16);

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
        if (!walking || group != walkGroup || !walk)
        {
            // ต้องเอาท่าเดินเดิมออกแล้วเพิ่มใหม่ เพราะทุกทิศใช้หมายเลขท่าเดียวกัน
            if (walk)
            {
                *(float*)((char*)walk + 0x18) = 0;
                *(float*)((char*)walk + 0x1C) = -8.0f;
            }
            walk = AddAnim(clump, group, 0);
            walkGroup = group;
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
    WalkUpDown    = (short (*)(void*))aml->GetSym(game, "_ZN4CPad16GetPedWalkUpDownEv");
    WalkLeftRight = (short (*)(void*))aml->GetSym(game, "_ZN4CPad19GetPedWalkLeftRightEv");
    GetAnim       = (void* (*)(void*, unsigned int))aml->GetSym(game, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
    BlendAnim     = (void* (*)(void*, int, int, float))aml->GetSym(game, "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
    AddAnim       = (void* (*)(void*, int, int))aml->GetSym(game, "_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
    walkCamera    = (void*)aml->GetSym(game, "TheCamera");
    uintptr_t control = aml->GetSym(game, "_ZN10CPlayerPed14ProcessControlEv");
    MainPartial = (void* (*)(void*))aml->GetSym(game, "_Z41RpAnimBlendClumpGetMainPartialAssociationP7RpClump");
    SetTime     = (void (*)(void*, float))aml->GetSym(game, "_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
    FindBone = (void* (*)(void*, const char*))aml->GetSym(game, "_Z25RpAnimBlendClumpFindFrameP7RpClumpPKc");
    uintptr_t update = aml->GetSym(game, "_Z32RpAnimBlendClumpUpdateAnimationsP7RpClumpf");
    if (update && FindBone) HOOK(UpdateAnims, update);
    if (GetPad && WalkUpDown && WalkLeftRight && CamFront && GetAnim && BlendAnim && walkCamera && control && AddAnim)
        HOOK(PlayerControl, control);
}
