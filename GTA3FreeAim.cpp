// ม็อดทดลอง free aim สำหรับ GTA III (libR1.so, 32 บิต)
#include <mod/amlmod.h>

MYMOD(net.example.gta3freeaim, GTA3FreeAim, 0.1, You)

struct Rect  { float x1, y1, x2, y2; };
struct Color { unsigned char r, g, b, a; };

static bool* useMouseAim = nullptr;
static void (*DrawRect)(const Rect&, const Color&) = nullptr;

DECL_HOOKv(HudDraw)
{
    if (useMouseAim) *useMouseAim = true;
    HudDraw();
    // สี่เหลี่ยมบอกสถานะ: เขียว = เจอตัวแปรเล็งอิสระ, แดง = ไม่เจอ
    Color c = useMouseAim ? Color{ 0, 255, 0, 200 } : Color{ 255, 0, 0, 200 };
    DrawRect({ 10, 10, 30, 30 }, c);
}

ON_MOD_LOAD()
{
    void* game = aml->GetLibHandle("libR1.so");
    if (!game) return;
    uintptr_t hud  = aml->GetSym(game, "_ZN4CHud4DrawEv");
    uintptr_t rect = aml->GetSym(game, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
    if (!hud || !rect) return;
    DrawRect = (void (*)(const Rect&, const Color&))rect;
    useMouseAim = (bool*)aml->GetSym(game, "_ZN7CCamera20m_bUseMouse3rdPersonE");
    HOOK(HudDraw, hud);
}
