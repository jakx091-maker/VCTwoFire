// ม็อดทดลอง free aim สำหรับ GTA III (libR1.so, 32 บิต)
#include <mod/amlmod.h>
#include <math.h>

MYMOD(net.example.gta3freeaim, GTA3FreeAim, 2.0, You)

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
static V3 (*CamFront)(void* camera) = nullptr;
static int   aimFinger = -1, lastX = 0, lastY = 0;
static float moveX = 0, moveY = 0;
static bool  ready = false;

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    // type: 1 = ปล่อย, 2 = กด, 3 = ลาก
    if (type == 2 && aimFinger == -1 && x > 500) { aimFinger = id; lastX = x; lastY = y; }
    else if (id == aimFinger)
    {
        if (type == 3) { moveX += x - lastX; moveY += y - lastY; lastX = x; lastY = y; }
        if (type == 1) aimFinger = -1;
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

static const float SPEED = 0.035f; // ความเร็วเดินขณะยิง

static void* (*GetPad)(int) = nullptr;
static short (*WalkUpDown)(void* pad) = nullptr;
static short (*WalkLeftRight)(void* pad) = nullptr;
static void* (*GetAnim)(void* clump, unsigned int anim) = nullptr;
static void* (*BlendAnim)(void* clump, int group, int anim, float delta) = nullptr;
static void* walkCamera = nullptr;
static bool  walking = false;

DECL_HOOKv(PlayerControl, void* ped)
{
    PlayerControl(ped);

    char* p = (char*)ped;
    void* clump = *(void**)(p + 0x4C);
    if (!clump) return;
    int slot   = *(signed char*)(p + 0x4A0);
    int weapon = *(int*)(p + 0x364 + slot * 24);
    bool shooting = *(int*)(p + 0x22C) == 16 && (weapon == 4 || weapon == 5); // 4 = ลูกซอง, 5 = AK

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

        // ขาใช้ท่าเดิน (0) แขนยังเป็นท่ายิง
        void* walk = GetAnim(clump, 0);
        if (!walk || *(float*)((char*)walk + 0x1C) < 0) BlendAnim(clump, 0, 0, 8.0f);
        walking = true;
    }
    else if (walking)
    {
        walking = false;
        *(float*)(p + 0x7C) = 0;
        *(float*)(p + 0x80) = 0;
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
    HOOK(HudDraw, hud);

    // เดินขณะยิง AK / ลูกซอง (ถ้าหาฟังก์ชันไม่เจอ free aim ยังใช้ได้ตามปกติ)
    GetPad        = (void* (*)(int))aml->GetSym(game, "_ZN4CPad6GetPadEi");
    WalkUpDown    = (short (*)(void*))aml->GetSym(game, "_ZN4CPad16GetPedWalkUpDownEv");
    WalkLeftRight = (short (*)(void*))aml->GetSym(game, "_ZN4CPad19GetPedWalkLeftRightEv");
    GetAnim       = (void* (*)(void*, unsigned int))aml->GetSym(game, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
    BlendAnim     = (void* (*)(void*, int, int, float))aml->GetSym(game, "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
    walkCamera    = (void*)aml->GetSym(game, "TheCamera");
    uintptr_t control = aml->GetSym(game, "_ZN10CPlayerPed14ProcessControlEv");
    if (GetPad && WalkUpDown && WalkLeftRight && CamFront && GetAnim && BlendAnim && walkCamera && control)
        HOOK(PlayerControl, control);
}
