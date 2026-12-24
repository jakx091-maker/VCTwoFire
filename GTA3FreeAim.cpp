// ม็อดทดลอง free aim สำหรับ GTA III (libR1.so, 32 บิต)
#include <mod/amlmod.h>

MYMOD(net.example.gta3freeaim, GTA3FreeAim, 0.4, You)

// ปรับความไว ถ้าเล็งกลับทิศให้ใส่เครื่องหมายลบ / เอาลบออก
static const float SENS_X = 1.0f;
static const float SENS_Y = -1.0f;
// จุดแดง = ตำแหน่งที่กระสุนตกบนจอ 1612x720 (วัดจากคลิป)
static const float DOT_X = 890, DOT_Y = 222, DOT = 5;

struct Rect  { float x1, y1, x2, y2; };
struct Color { unsigned char r, g, b, a; };
struct Mouse { bool buttons[7]; float x, y; };

static bool*  useMouseAim = nullptr;
static Mouse* mouse = nullptr;
static void (*DrawRect)(const Rect&, const Color&) = nullptr;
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
    HudDraw();
    if (ready && DrawRect)
        DrawRect({ DOT_X - DOT, DOT_Y - DOT, DOT_X + DOT, DOT_Y + DOT }, { 255, 30, 30, 255 });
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
    DrawRect    = (void (*)(const Rect&, const Color&))
                  aml->GetSym(game, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
    ready = useMouseAim && mouse && touch && pads;
    if (ready)
    {
        HOOK(TouchEvent, touch);
        HOOK(UpdatePads, pads);
    }
    HOOK(HudDraw, hud);
}
