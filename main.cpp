#include <mod/amlmod.h>
#include <android/log.h>

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "VCTwoFire", __VA_ARGS__)

MYMOD(net.example.vctwofire, VCTwoFire, 1.0, You)

struct Rect  { float x1, y1, x2, y2; };
struct Color { unsigned char r, g, b, a; };
struct Rs    { const char* name; int width; int height; };

// ตำแหน่งปุ่ม (สัดส่วนของจอ: x, y, ขนาดเทียบความสูงจอ) ปรับได้ตรงนี้
static const float BTN[2][3] = {
    { 0.04f, 0.35f, 0.14f },   // ปุ่มซ้าย
    { 0.80f, 0.35f, 0.14f },   // ปุ่มขวา
};

static int  finger[2] = { -1, -1 };
static Rs*  rs = nullptr;
static void (*DrawRect)(const Rect&, const Color&) = nullptr;

static Rect GetRect(int i)
{
    float x = BTN[i][0] * rs->width;
    float y = BTN[i][1] * rs->height;
    float s = BTN[i][2] * rs->height;
    return { x, y, x + s, y + s };
}

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    // type: 1 = ปล่อย, 2 = กด, 3 = ลาก
    for (int i = 0; i < 2; ++i)
    {
        if (finger[i] == id)
        {
            if (type == 1) finger[i] = -1;
            return; // ไม่ส่งต่อให้เกม กันกล้องหมุน
        }
        if (type == 2 && finger[i] == -1)
        {
            Rect r = GetRect(i);
            if (x >= r.x1 && x <= r.x2 && y >= r.y1 && y <= r.y2)
            {
                finger[i] = id;
                return;
            }
        }
    }
    TouchEvent(type, id, x, y);
}

DECL_HOOK(int, GetWeapon, void* pad)
{
    int original = GetWeapon(pad);
    if (finger[0] != -1 || finger[1] != -1) return 1;
    return original;
}

DECL_HOOKv(HudDraw)
{
    HudDraw();
    for (int i = 0; i < 2; ++i)
    {
        Color c = { 255, 60, 60, (unsigned char)(finger[i] != -1 ? 180 : 80) };
        DrawRect(GetRect(i), c);
    }
}

ON_MOD_LOAD()
{
    void* game = aml->GetLibHandle("libGTAVC.so");
    if (!game) { LOG("libGTAVC.so not found"); return; }

    uintptr_t touch  = aml->GetSym(game, "_Z14AND_TouchEventiiii");
    uintptr_t weapon = aml->GetSym(game, "_ZN4CPad9GetWeaponEv");
    uintptr_t hud    = aml->GetSym(game, "_ZN4CHud4DrawEv");
    uintptr_t rect   = aml->GetSym(game, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
    rs = (Rs*)aml->GetSym(game, "RsGlobal");

    if (!touch || !weapon || !hud || !rect || !rs)
    {
        LOG("missing symbol: touch=%x weapon=%x hud=%x rect=%x rs=%p",
            (unsigned)touch, (unsigned)weapon, (unsigned)hud, (unsigned)rect, rs);
        return;
    }

    DrawRect = (void (*)(const Rect&, const Color&))rect;
    HOOK(TouchEvent, touch);
    HOOK(GetWeapon, weapon);
    HOOK(HudDraw, hud);
    LOG("loaded");
}
