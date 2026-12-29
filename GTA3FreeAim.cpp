// ม็อด free aim สำหรับ GTA III (libR1.so, 32 บิต)
#include <mod/amlmod.h>
#include <math.h>

MYMOD(net.example.gta3freeaim, GTA3FreeAim, 4.0, You)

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
static float moveX = 0, moveY = 0;
static bool  ready = false;

static const int FINGERS = 10;
static bool aimOn[FINGERS];
static int  fx[FINGERS], fy[FINGERS];

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    // type: 1 = ปล่อย, 2 = กด, 3 = ลาก
    if (id >= 0 && id < FINGERS)
    {
        if (type == 2) { aimOn[id] = x > 806; fx[id] = x; fy[id] = y; } // ลากเล็งได้เฉพาะครึ่งจอด้านขวา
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
}
