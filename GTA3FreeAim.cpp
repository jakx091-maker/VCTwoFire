// ม็อดทดลอง free aim สำหรับ GTA III (libR1.so, 32 บิต)
#include <mod/amlmod.h>
#include <math.h>

MYMOD(net.example.gta3freeaim, GTA3FreeAim, 1.1, You)

// ปรับความไว ถ้าเล็งกลับทิศให้ใส่เครื่องหมายลบ / เอาลบออก
static const float SENS_X = 1.0f;
static const float SENS_Y = -1.0f;
// ดึงวิถีกระสุนเข้าหาวงขาว: มากขึ้น = กระสุนห่างกลางจอขึ้น, น้อยลง = เข้าใกล้กลางจอ
static const float AIM_SCALE = 0.56f;

// ระยะกล้อง: 1.0 = เดิม, มากขึ้น = ไกลขึ้น
static const float CAM_DIST = 1.38f;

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
    const float k = (1 - AIM_SCALE) * 4.0f * CAM_DIST; // 4 = ระยะกล้องถึงตัวละครโดยประมาณ
    source = { source.x - off.x * k, source.y - off.y * k, source.z - off.z * k };
    V3 n = { f.x + off.x * AIM_SCALE, f.y + off.y * AIM_SCALE, f.z + off.z * AIM_SCALE };
    float m = len / sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
    target = { source.x + n.x * m, source.y + n.y * m, source.z + n.z * m };
    return result;
}

static void* camera = nullptr;

// หลังเกมวางกล้องแล้ว ถอยกล้องออกจากตัวละคร
DECL_HOOKv(FollowCam, void* cam, const V3& target, float a, float b, float c)
{
    FollowCam(cam, target, a, b, c);
    V3 f = CamFront(camera);
    // หาตำแหน่ง Front ในโครงสร้างกล้อง แล้ว Source คือค่าถัดไป (ตรวจก่อนแก้)
    for (int i = 0; i + 24 <= 0x348; i += 4)
    {
        V3* v = (V3*)((char*)cam + i);
        if (v[0].x != f.x || v[0].y != f.y || v[0].z != f.z) continue;
        V3& src = v[1];
        V3 d = { target.x - src.x, target.y - src.y, target.z - src.z };
        float len = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        if (!(len > 1 && len < 20) || (d.x * f.x + d.y * f.y + d.z * f.z) / len < 0.9f) continue;
        src = { target.x - d.x * CAM_DIST, target.y - d.y * CAM_DIST, target.z - d.z * CAM_DIST };
        return;
    }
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
    uintptr_t follow = aml->GetSym(game, "_ZN4CCam26Process_FollowPedWithMouseERK7CVectorfff");
    camera      = (void*)aml->GetSym(game, "TheCamera");
    ready = useMouseAim && mouse && touch && pads;
    if (ready)
    {
        HOOK(TouchEvent, touch);
        HOOK(UpdatePads, pads);
        if (aim && CamFront) HOOK(AimVector, aim);
        if (follow && CamFront && camera) HOOK(FollowCam, follow);
    }
    HOOK(HudDraw, hud);
}
