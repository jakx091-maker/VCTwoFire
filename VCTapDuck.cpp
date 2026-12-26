// VC TapDuck - GTA Vice City 1.09 (AML, armeabi-v7a)
// แตะจอยเดิน 2 ครั้งเร็วๆ = หมอบ / แตะ 2 ครั้งอีกที = ลุก
#include <mod/amlmod.h>
#include <time.h>
#include <stdlib.h>
#include <stdint.h>

MYMOD(net.custom.vctapduck, VCTapDuck, 1.2, User)

static const float TAP_TIME = 0.40f;  // แตะหนึ่งครั้งต้องสั้นกว่านี้ (วินาที)
static const float GAP_TIME = 0.50f;  // เว้นระหว่างสองครั้งไม่เกินนี้
static const float ZONE_X = 0.40f;    // โซนจอย: ซ้าย 40% ของจอ
static const float ZONE_Y = 0.45f;    // และต่ำกว่า 45% จากขอบบน

static int (*ScreenW)();
static int (*ScreenH)();
static int finger = -1, startX, startY;
static double downAt = 0, lastTap = -10, requestAt = -10;

static double Now()
{
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

// ซ่อนปุ่มหมอบ: กดปุ่มเดิม 1 ครั้ง แล้วม็อดจะจำและเลิกวาดปุ่มนั้น
static void* lastPressed = nullptr;
static void* duckButton = nullptr;

DECL_HOOKv(ButtonState, void* button, bool a, bool b)
{
    if (a) lastPressed = button;
    ButtonState(button, a, b);
}

DECL_HOOKv(ButtonRender, void* button, float alpha, void* sprite, bool flag)
{
    if (button != duckButton) ButtonRender(button, alpha, sprite, flag);
}

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    // type: 1 = ปล่อย, 2 = กด, 3 = ลาก, 4 = ยกเลิก
    int w = ScreenW(), h = ScreenH();
    if (type == 2 && x < w * ZONE_X && y > h * ZONE_Y)
    {
        finger = id; startX = x; startY = y; downAt = Now();
        aml->ShowToast(false, "1) แตะ %d,%d จอ %dx%d", x, y, w, h);
    }
    else if (id == finger && (type == 1 || type == 4))
    {
        finger = -1;
        double now = Now();
        int slop = w / 10; // ลากเกินนี้ถือว่าเป็นการเดิน ไม่ใช่การแตะ
        bool tap = type == 1 && now - downAt < TAP_TIME
                   && abs(x - startX) < slop && abs(y - startY) < slop;
        if (!tap) lastTap = -10;
        else if (downAt - lastTap < GAP_TIME) { requestAt = now; lastTap = -10; aml->ShowToast(false, "2) แตะสองครั้งแล้ว"); }
        else lastTap = now;
    }
    TouchEvent(type, id, x, y);
}

// เกมเรียกฟังก์ชันนี้เพื่อถามว่า "เพิ่งกดหมอบไหม"
DECL_HOOK(int, DuckJustDown, void* pad)
{
    if (Now() - requestAt < 0.2) { requestAt = -10; aml->ShowToast(false, "3) เกมรับคำสั่งหมอบ"); return 1; }
    int pressed = DuckJustDown(pad) & 0xFF;
    if (pressed && lastPressed) duckButton = lastPressed; // มาจากปุ่มบนจอ
    return pressed;
}

ON_MOD_LOAD()
{
    void* game = (void*)aml->GetLibHandle("libGTAVC.so");
    if (!game) return;
    uintptr_t touch = aml->GetSym(game, "_Z14AND_TouchEventiiii");
    uintptr_t duck  = aml->GetSym(game, "_ZN4CPad12DuckJustDownEv");
    ScreenW = (int(*)())aml->GetSym(game, "_Z17OS_ScreenGetWidthv");
    ScreenH = (int(*)())aml->GetSym(game, "_Z18OS_ScreenGetHeightv");
    if (!touch || !duck || !ScreenW || !ScreenH) return;
    HOOK(TouchEvent, touch);
    HOOK(DuckJustDown, duck);
    uintptr_t state  = aml->GetSym(game, "_ZN17TouchscreenButton11UpdateStateEbb");
    uintptr_t render = aml->GetSym(game, "_ZN17TouchscreenButton6RenderEfP9CSprite2db");
    if (state && render) { HOOK(ButtonState, state); HOOK(ButtonRender, render); }
    aml->ShowToast(true, "TapDuck 1.2 โหลดแล้ว");
}
