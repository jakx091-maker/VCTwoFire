// ม็อดทดลอง free aim สำหรับ GTA III (libR1.so, 32 บิต)
#include <mod/amlmod.h>

MYMOD(net.example.gta3freeaim, GTA3FreeAim, 0.3, You)

// ปรับความไว ถ้าเล็งกลับทิศให้ใส่เครื่องหมายลบ / เอาลบออก
static const float SENS_X = 1.0f;
static const float SENS_Y = -1.0f;
// ตำแหน่งเป้าเป็นสัดส่วนของจอ (0.5 = กลางจอ ยิ่งใกล้กลาง กระสุนยิ่งตรง)
static const float AIM_X = 0.50f;
static const float AIM_Y = 0.47f;

struct Mouse { bool buttons[7]; float x, y; };

static bool*  useMouseAim = nullptr;
static Mouse* mouse = nullptr;
static float* chairX = nullptr;
static float* chairY = nullptr;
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

DECL_HOOKv(HudDraw)
{
    if (ready) *useMouseAim = true;
    if (chairX && chairY) { *chairX = AIM_X; *chairY = AIM_Y; }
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
    chairX      = (float*)aml->GetSym(game, "_ZN7CCamera22m_f3rdPersonCHairMultXE");
    chairY      = (float*)aml->GetSym(game, "_ZN7CCamera22m_f3rdPersonCHairMultYE");
    ready = useMouseAim && mouse && touch && pads;
    if (ready)
    {
        HOOK(TouchEvent, touch);
        HOOK(UpdatePads, pads);
    }
    HOOK(HudDraw, hud);
}
