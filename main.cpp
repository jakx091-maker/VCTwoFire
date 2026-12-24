#include <mod/amlmod.h>
#include <android/log.h>
#include <math.h>

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "VCTwoFire", __VA_ARGS__)

MYMOD(net.example.vctwofire, VCTwoFire, 1.0, You)

struct Rect  { float x1, y1, x2, y2; };
struct Color { unsigned char r, g, b, a; };
struct Rs    { const char* name; int width; int height; };

// ตำแหน่งปุ่มเป็นพิกเซล (ซ้าย, บน, ขวา, ล่าง) สำหรับภาพเกม 1568x720
static const float BX = 1119, BY = 432, BSIZE = 100;

static int  finger[2] = { -1, -1 };
static Rs*  rs = nullptr;
static void (*DrawRect)(const Rect&, const Color&) = nullptr;

static Rect GetRect(int)
{
    return { BX, BY, BX + BSIZE, BY + BSIZE };
}

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    // type: 1 = ปล่อย, 2 = กด, 3 = ลาก
    for (int i = 0; i < 1; ++i)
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

// วาดวงกลมและลูกกระสุนเอียง 45 องศา ด้วยสี่เหลี่ยมเล็กๆ
static void DrawBulletButton(const Rect& r, bool pressed)
{
    const int N = 25;
    const float cell = (r.x2 - r.x1) / N;
    const unsigned char a = pressed ? 255 : 180;
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x)
        {
            float u = (x + 0.5f) * 2 / N - 1, v = (y + 0.5f) * 2 / N - 1;
            float d = sqrtf(u * u + v * v);
            float p = (u - v) * 0.7071f;        // ตามแนวลูกกระสุน
            float q = fabsf((u + v) * 0.7071f); // ความกว้าง
            float t = (p - 0.15f) / 0.5f;
            Color c;
            if (d > 1.0f) continue;
            else if (d > 0.86f)                                c = { 20, 20, 20, a };    // ขอบวงกลม
            else if (p >= -0.62f && p < -0.48f && q < 0.26f)   c = { 190, 120, 190, a }; // ท้ายปลอก
            else if (p >= -0.48f && p < 0.15f && q < 0.2f)     c = { 215, 165, 215, a }; // ปลอก
            else if (t >= 0 && t < 1 && q < 0.2f * sqrtf(1 - t * t)) c = { 120, 170, 225, a }; // หัวกระสุน
            else if (pressed)                                  c = { 255, 255, 255, 60 };
            else continue;
            Rect px = { r.x1 + x * cell, r.y1 + y * cell, r.x1 + (x + 1) * cell, r.y1 + (y + 1) * cell };
            DrawRect(px, c);
        }
}

DECL_HOOKv(HudDraw)
{
    HudDraw();
    DrawBulletButton(GetRect(0), finger[0] != -1);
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
