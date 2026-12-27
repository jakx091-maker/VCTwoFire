// VC CheatMenu - GTA Vice City 1.09 (AML, armeabi-v7a)
// แตะปุ่ม CHEAT ด้านบนจอ แล้วเลือกสูตร
#include <mod/amlmod.h>
#include <stdint.h>
#include <atomic>

MYMOD(net.custom.vccheatmenu, VCCheatMenu, 1.3, User)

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

static Rect OpenButton()
{
    float w = ScreenW(), h = ScreenH();
    return { w * 0.44f, h * 0.02f, w * 0.56f, h * 0.10f };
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

static void Button(const Rect& r, const char* text)
{
    Color back = {0, 0, 0, 180}, white = {255, 255, 255, 255};
    DrawRect(r, back);
    uint16_t wide[32]; int n = 0;
    for (; text[n] && n < 31; ++n) wide[n] = text[n];
    wide[n] = 0;
    float s = ScreenH() / 448.0f;
    BackgroundOff(); PropOn(); SetStyle(1);
    SetScale(0.45f * s, 0.8f * s);
    SetColor(white);
    Print(r.x1 + 8 * s, r.y1 + (r.y2 - r.y1) * 0.2f, wide);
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

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    // type: 1 = ปล่อย, 2 = กด, 3 = ลาก, 4 = ยกเลิก
    if (type == 2)
    {
        if (Inside(OpenButton(), x, y)) { menuOpen = !menuOpen; eatenFinger = id; return; }
        if (menuOpen && Inside(TabButton(), x, y)) { gunPage = !gunPage; eatenFinger = id; return; }
        if (menuOpen)
            for (int i = 0; i < (gunPage ? GUNS : COUNT); ++i)
                if (Inside(Item(i), x, y))
                {
                    pending = gunPage ? 100 + i : i;
                    eatenFinger = id; return;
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

    uintptr_t hud = aml->GetSym(game, "_ZN4CHud4DrawEv");
    uintptr_t touch = aml->GetSym(game, "_Z14AND_TouchEventiiii");
    uintptr_t process = aml->GetSym(game, "_ZN5CGame7ProcessEv");
    if (!hud || !touch || !process) return;
    HOOK(GameProcess, process);
    HOOK(HudDraw, hud);
    HOOK(TouchEvent, touch);
    aml->ShowToast(true, "CheatMenu โหลดแล้ว");
}
