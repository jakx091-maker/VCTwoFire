// VC CheatMenu - GTA Vice City 1.09 (AML, armeabi-v7a)
// แตะปุ่ม CHEAT ด้านบนจอ แล้วเลือกสูตร
#include <mod/amlmod.h>
#include <stdint.h>
#include <atomic>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

MYMOD(net.custom.vccheatmenu, VCCheatMenu, 1.4, User)

struct Rect  { float x1, y1, x2, y2; };
struct Color { unsigned char r, g, b, a; };

struct Cheat { const char* label; const char* symbol; uintptr_t fn; };
static Cheat cheats[] = {
    {"HEALTH",        "_Z11HealthCheath"},
    {"ARMOUR",        "_Z11ArmourCheatv"},
    {"WEAPONS 1",     "_Z12WeaponCheat1v"},
    {"WEAPONS 2",     "_Z12WeaponCheat2v"},
    {"WEAPONS 3",     "_Z12WeaponCheat3v"},
    {"WANTED DOWN",   "_Z20WantedLevelDownCheatv"},
    {"WANTED UP",     "_Z18WantedLevelUpCheatv"},
    {"TANK",          "_Z9TankCheatv"},
    {"SABRE TURBO",   "_Z15SabreTurboCheatv"},
    {"GOLF CART",     "_Z13GolfcartCheatv"},
    {"SUNNY",         "_Z17SunnyWeatherCheatv"},
    {"RAINY",         "_Z17RainyWeatherCheatv"},
    {"FAST TIME",     "_Z13FastTimeCheatv"},
    {"SLOW TIME",     "_Z13SlowTimeCheatv"},
    {"STRONG GRIP",   "_Z15StrongGripCheatv"},
    {"BLOW UP CARS",  "_Z15BlowUpCarsCheatv"},
};
static const int COUNT = sizeof(cheats) / sizeof(cheats[0]);

// หน้าอาวุธ: ชื่อ, หมายเลขอาวุธ, หมายเลขโมเดล
struct Gun { const char* label; int type, model; };
static const Gun guns[] = {
    {"PISTOL",17,274}, {"PYTHON",18,275}, {"SHOTGUN",19,277}, {"SPAS 12",20,278},
    {"UZI",23,282},    {"MP5",25,284},    {"M4",26,280},      {"RUGER",27,276},
    {"SNIPER",28,285}, {"ROCKET",30,287}, {"FLAMETHROWER",31,288}, {"M60",32,289},
    {"MINIGUN",33,290},{"KATANA",10,268}, {"CHAINSAW",11,269},{"GRENADE",12,270},
};
static const int GUNS = sizeof(guns) / sizeof(guns[0]);
static bool gunPage = false;

static void* (*FindPed)();
static void (*RequestModel)(int, int);
static void (*LoadRequested)(bool);
static void (*GiveWeapon)(void*, int, unsigned int, bool);
static void (*SetWeapon)(void*, int);

static void GiveGun(const Gun& g)
{
    void* ped = FindPed();
    if (!ped) return;
    RequestModel(g.model, 1);
    LoadRequested(false); // รอโหลดโมเดลปืนก่อนแจก
    GiveWeapon(ped, g.type, g.type == 10 || g.type == 11 ? 1 : 500, true);
    SetWeapon(ped, g.type);
}

static int (*ScreenW)();
static int (*ScreenH)();
static void (*DrawRect)(const Rect&, const Color&);
static void (*Print)(float, float, uint16_t*);
static void (*SetScale)(float, float);
static void (*SetColor)(const Color&); // เกมรับเป็นตำแหน่งของค่าสี
static void (*SetStyle)(short);
static void (*BackgroundOff)();
static void (*PropOn)();

static bool menuOpen = false;
static int eatenFinger = -1;

// ตำแหน่งปุ่ม CHEAT (สัดส่วนของจอ) ลากย้ายได้และจำไว้ในไฟล์
static float btnX = 0.44f, btnY = 0.02f;
static char savePath[300];

static void SavePos()
{
    FILE* f = fopen(savePath, "w");
    if (!f) return;
    fprintf(f, "%f %f\n", btnX, btnY);
    fclose(f);
}

static void LoadPos()
{
    FILE* f = fopen(savePath, "r");
    if (!f) return;
    float x, y;
    if (fscanf(f, "%f %f", &x, &y) == 2 && x >= 0 && x <= 0.88f && y >= 0 && y <= 0.90f) { btnX = x; btnY = y; }
    fclose(f);
}

static Rect OpenButton()
{
    float w = ScreenW(), h = ScreenH();
    return { w * btnX, h * btnY, w * (btnX + 0.12f), h * (btnY + 0.09f) };
}

static Rect TabButton()
{
    float w = ScreenW(), h = ScreenH();
    return { w * 0.58f, h * 0.02f, w * 0.70f, h * 0.10f };
}

static Rect Item(int i) // 2 คอลัมน์ 8 แถว
{
    float w = ScreenW(), h = ScreenH();
    float x = w * (0.24f + 0.27f * (i % 2));
    float y = h * (0.13f + 0.095f * (i / 2));
    return { x, y, x + w * 0.25f, y + h * 0.08f };
}

static bool Inside(const Rect& r, int x, int y)
{
    return x >= r.x1 && x <= r.x2 && y >= r.y1 && y <= r.y2;
}

// สีฟ้าไล่ชมพู แบบปุ่มในเกม
static Color Blend(float t, unsigned char alpha)
{
    return { (unsigned char)(90 + 140 * t), (unsigned char)(185 - 55 * t),
             (unsigned char)(230 - 15 * t), alpha };
}

// วาดแคปซูลปลายมน ด้วยแถบสี่เหลี่ยมซ้อนกัน
static void Capsule(const Rect& r, bool gradient, unsigned char alpha)
{
    const int N = 16;
    float h = (r.y2 - r.y1) / N, radius = (r.y2 - r.y1) * 0.5f;
    for (int i = 0; i < N; ++i)
    {
        float dy = fabsf((i + 0.5f) * h - radius);
        float cut = radius - sqrtf(radius * radius - dy * dy);
        Rect line = { r.x1 + cut, r.y1 + i * h, r.x2 - cut, r.y1 + (i + 1) * h };
        Color dark = { 18, 18, 30, alpha };
        Color c = gradient ? Blend((i + 0.5f) / N, alpha) : dark;
        DrawRect(line, c);
    }
}

static void Button(const Rect& r, const char* text)
{
    float s = ScreenH() / 448.0f, edge = 2.0f * s;
    Capsule(r, true, 230);
    Rect in = { r.x1 + edge, r.y1 + edge, r.x2 - edge, r.y2 - edge };
    Capsule(in, false, 215);
    uint16_t wide[32]; int n = 0;
    for (; text[n] && n < 31; ++n) wide[n] = text[n];
    wide[n] = 0;
    BackgroundOff(); PropOn(); SetStyle(1);
    float room = (r.x2 - r.x1) * 0.82f;
    float sx = 0.45f * s, width = n * 13.0f * sx; // ประมาณความกว้างข้อความ
    if (width > room) { sx *= room / width; width = room; }
    SetScale(sx, 0.8f * s);
    Color ink = Blend(0.3f, 255);
    SetColor(ink);
    Print((r.x1 + r.x2 - width) * 0.5f, r.y1 + (r.y2 - r.y1) * 0.22f, wide);
}

DECL_HOOKv(HudDraw)
{
    HudDraw();
    Button(OpenButton(), menuOpen ? "CLOSE" : "CHEAT");
    if (!menuOpen) return;
    Button(TabButton(), gunPage ? "CHEATS" : "GUNS");
    for (int i = 0; i < (gunPage ? GUNS : COUNT); ++i)
        Button(Item(i), gunPage ? guns[i].label : cheats[i].label);
}

static void Run(int i)
{
    if (!cheats[i].fn) return;
    if (i == 0) ((void(*)(unsigned char))cheats[i].fn)(0);
    else        ((void(*)())cheats[i].fn)();
}

// การแตะจอแค่จดคำสั่งไว้ แล้วให้เกมทำในรอบของมันเอง (กันเด้ง)
static std::atomic<int> pending(-1); // 0.. = สูตร, 100.. = ปืน

DECL_HOOKv(GameProcess)
{
    GameProcess();
    int job = pending.exchange(-1);
    if (job >= 100) GiveGun(guns[job - 100]);
    else if (job >= 0) Run(job);
}

static int dragFinger = -1, pressX, pressY;
static float grabX, grabY;
static bool dragged = false;

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    if (id == dragFinger && type != 2)
    {
        int slop = ScreenW() / 60; // ขยับเกินนี้ถือว่าลากย้าย
        if (type == 3 && (dragged || abs(x - pressX) > slop || abs(y - pressY) > slop))
        {
            dragged = true;
            btnX = fminf(fmaxf((x - grabX) / ScreenW(), 0.0f), 0.88f);
            btnY = fminf(fmaxf((y - grabY) / ScreenH(), 0.0f), 0.90f);
        }
        if (type == 1 || type == 4)
        {
            dragFinger = -1;
            if (dragged) SavePos();
            else if (type == 1) menuOpen = !menuOpen;
        }
        return;
    }
    // type: 1 = ปล่อย, 2 = กด, 3 = ลาก, 4 = ยกเลิก
    if (type == 2)
    {
        if (menuOpen && Inside(TabButton(), x, y)) { gunPage = !gunPage; eatenFinger = id; return; }
        if (menuOpen)
            for (int i = 0; i < (gunPage ? GUNS : COUNT); ++i)
                if (Inside(Item(i), x, y))
                {
                    pending = gunPage ? 100 + i : i;
                    eatenFinger = id; return;
                }
        if (Inside(OpenButton(), x, y))
        {
            Rect r = OpenButton();
            dragFinger = id; dragged = false;
            pressX = x; pressY = y; grabX = x - r.x1; grabY = y - r.y1;
            return;
        }
    }
    else if (id == eatenFinger) // ไม่ส่งนิ้วที่กดเมนูให้เกม
    {
        if (type == 1 || type == 4) eatenFinger = -1;
        return;
    }
    TouchEvent(type, id, x, y);
}

ON_MOD_LOAD()
{
    void* game = (void*)aml->GetLibHandle("libGTAVC.so");
    if (!game) return;
    #define SYM(var, name) *(uintptr_t*)&var = aml->GetSym(game, name); if (!var) return;
    SYM(ScreenW, "_Z17OS_ScreenGetWidthv")
    SYM(ScreenH, "_Z18OS_ScreenGetHeightv")
    SYM(DrawRect, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA")
    SYM(Print, "_ZN5CFont11PrintStringEffPt")
    SYM(SetScale, "_ZN5CFont8SetScaleEff")
    SYM(SetColor, "_ZN5CFont8SetColorE5CRGBA")
    SYM(SetStyle, "_ZN5CFont12SetFontStyleEs")
    SYM(BackgroundOff, "_ZN5CFont16SetBackgroundOffEv")
    SYM(PropOn, "_ZN5CFont9SetPropOnEv")
    SYM(FindPed, "_Z13FindPlayerPedv")
    SYM(RequestModel, "_ZN10CStreaming12RequestModelEii")
    SYM(LoadRequested, "_ZN10CStreaming22LoadAllRequestedModelsEb")
    SYM(GiveWeapon, "_ZN4CPed10GiveWeaponE11eWeaponTypejb")
    SYM(SetWeapon, "_ZN4CPed16SetCurrentWeaponE11eWeaponType")
    for (int i = 0; i < COUNT; ++i) cheats[i].fn = aml->GetSym(game, cheats[i].symbol);

    snprintf(savePath, sizeof(savePath), "%s/vccheatmenu.ini", aml->GetConfigPath());
    LoadPos();
    uintptr_t hud = aml->GetSym(game, "_ZN4CHud4DrawEv");
    uintptr_t touch = aml->GetSym(game, "_Z14AND_TouchEventiiii");
    uintptr_t process = aml->GetSym(game, "_ZN5CGame7ProcessEv");
    if (!hud || !touch || !process) return;
    HOOK(GameProcess, process);
    HOOK(HudDraw, hud);
    HOOK(TouchEvent, touch);
    aml->ShowToast(true, "CheatMenu โหลดแล้ว");
}
