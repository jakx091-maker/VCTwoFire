// กล้องหมุน 360 องศาตอนขับรถ สำหรับ GTA Vice City (libGTAVC.so, 32 บิต)
#include <mod/amlmod.h>
#include <math.h>

MYMOD(net.example.vccam360, VCCam360, 1.0, You)

struct V3 { float x, y, z; };

static const float SENS = 0.006f;     // ความไว (เรเดียนต่อพิกเซล)
static const int   BACK_FRAMES = 90;  // ไม่ลากจอนานเท่านี้ กล้องจะค่อยๆ กลับ (ประมาณ 3 วินาที)

static void* (*FindPlayerPed)() = nullptr;
static void* (*FindPlayerVehicle)() = nullptr;
static V3    (*FindPlayerCoors)() = nullptr;
static const unsigned char* cutscene = nullptr;
static const unsigned char* theCamera = nullptr;

static int   finger = -1, lastX = 0, lastY = 0, idle = 0;
static float yaw = 0, pitch = 0;
static bool  active = false;
static void* movedCam = nullptr;
static V3    oSource, oFront, oUp, mSource;

// หมุนเวกเตอร์ v รอบแกน k (ยาว 1) เป็นมุม a
static V3 Rotate(const V3& v, const V3& k, float a)
{
    float c = cosf(a), s = sinf(a), d = (k.x * v.x + k.y * v.y + k.z * v.z) * (1 - c);
    return { v.x * c + (k.y * v.z - k.z * v.y) * s + k.x * d,
             v.y * c + (k.z * v.x - k.x * v.z) * s + k.y * d,
             v.z * c + (k.x * v.y - k.y * v.x) * s + k.z * d };
}

DECL_HOOKv(TouchEvent, int type, int id, int x, int y)
{
    // type: 1 = ปล่อย, 2 = กด, 3 = ลาก  ลากได้เฉพาะกลางจอ เพื่อไม่ชนปุ่มขับรถ
    if (type == 2 && active && finger == -1 && x > 350 && x < 1200 && y > 80 && y < 500)
    {
        finger = id; lastX = x; lastY = y;
    }
    else if (id == finger)
    {
        if (type == 3)
        {
            yaw   -= (x - lastX) * SENS;
            pitch += (y - lastY) * SENS;
            if (pitch >  0.9f)  pitch = 0.9f;
            if (pitch < -0.25f) pitch = -0.25f;
            yaw = remainderf(yaw, 6.2831853f);
            lastX = x; lastY = y; idle = 0;
        }
        if (type == 1) finger = -1;
    }
    TouchEvent(type, id, x, y);
}

// ใน CCam ของ VC: Front 0x164, Source 0x170, Up 0x188
DECL_HOOKv(CamProcess, void* cam)
{
    V3& front  = *(V3*)((char*)cam + 0x164);
    V3& source = *(V3*)((char*)cam + 0x170);
    V3& up     = *(V3*)((char*)cam + 0x188);
    // คืนค่ากล้องเดิมก่อน ให้เกมคำนวณต่อได้ถูกต้อง
    if (cam == movedCam && source.x == mSource.x && source.y == mSource.y && source.z == mSource.z)
    {
        source = oSource; front = oFront; up = oUp;
    }
    movedCam = nullptr;
    CamProcess(cam);

    active = FindPlayerPed() && FindPlayerVehicle() && !*cutscene && !theCamera[0x6D];
    if (!active) { yaw = pitch = 0; finger = -1; return; }
    if (finger == -1 && ++idle > BACK_FRAMES) { yaw *= 0.9f; pitch *= 0.9f; }
    if (fabsf(yaw) < 0.001f && fabsf(pitch) < 0.001f) return;

    oSource = source; oFront = front; oUp = up;
    V3 pivot = FindPlayerCoors();
    pivot.z += 0.5f;
    V3 off = { source.x - pivot.x, source.y - pivot.y, source.z - pivot.z };
    V3 zAxis = { 0, 0, 1 };
    off = Rotate(off, zAxis, yaw); front = Rotate(front, zAxis, yaw); up = Rotate(up, zAxis, yaw);

    V3 right = { front.y * up.z - front.z * up.y, front.z * up.x - front.x * up.z, front.x * up.y - front.y * up.x };
    float len = sqrtf(right.x * right.x + right.y * right.y + right.z * right.z);
    if (len > 0.001f)
    {
        right = { right.x / len, right.y / len, right.z / len };
        off = Rotate(off, right, -pitch); front = Rotate(front, right, -pitch); up = Rotate(up, right, -pitch);
    }
    source = { pivot.x + off.x, pivot.y + off.y, pivot.z + off.z };
    mSource = source;
    movedCam = cam;
}

ON_MOD_LOAD()
{
    void* game = aml->GetLibHandle("libGTAVC.so");
    if (!game) return;
    FindPlayerPed     = (void* (*)())aml->GetSym(game, "_Z13FindPlayerPedv");
    FindPlayerVehicle = (void* (*)())aml->GetSym(game, "_Z17FindPlayerVehiclev");
    FindPlayerCoors   = (V3 (*)())aml->GetSym(game, "_Z15FindPlayerCoorsv");
    cutscene  = (const unsigned char*)aml->GetSym(game, "_ZN12CCutsceneMgr10ms_runningE");
    theCamera = (const unsigned char*)aml->GetSym(game, "TheCamera");
    uintptr_t touch   = aml->GetSym(game, "_Z14AND_TouchEventiiii");
    uintptr_t process = aml->GetSym(game, "_ZN4CCam7ProcessEv");
    if (!FindPlayerPed || !FindPlayerVehicle || !FindPlayerCoors || !cutscene || !theCamera || !touch || !process) return;
    HOOK(TouchEvent, touch);
    HOOK(CamProcess, process);
}
