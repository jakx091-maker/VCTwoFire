// VC Cam360 - GTA Vice City Android 1.09 (AML, armeabi-v7a)
// หมุนกล้องรอบรถ 1 รอบเมื่อขึ้นรถ
// ตรวจ symbol/offset กับ libGTAVC.so แล้ว แต่ยังไม่ได้คอมไพล์หรือทดสอบในเกม
#include <mod/amlmod.h>
#include <android/log.h>
#include <math.h>
#include <time.h>
#include <stdint.h>

MYMOD(net.custom.vccam360, VCCam360, 1.0, User)

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "VCCam360", __VA_ARGS__)

static const float DURATION = 3.0f; // วินาทีต่อ 1 รอบ

struct Vec { float x, y, z; };

static void* (*FindPlayerVehicle)();
static void* lastVeh = nullptr;
static float startTime = -1.0f;

static float Now()
{
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    static time_t base = t.tv_sec;
    return (t.tv_sec - base) + t.tv_nsec * 1e-9f;
}

static void RotZ(Vec& v, float c, float s)
{
    float x = v.x * c - v.y * s;
    v.y = v.x * s + v.y * c;
    v.x = x;
}

static void RotateCamera(void* cam);

DECL_HOOKv(CameraDerived, void* cam)
{
    // แก้กล้องก่อน แล้วค่อยให้เกมคำนวณและส่งไปเรนเดอร์
    RotateCamera(cam);
    CameraDerived(cam);
}

static void RotateCamera(void* cam)
{
    void* veh = FindPlayerVehicle();
    if (veh && !lastVeh) startTime = Now();
    lastVeh = veh;
    if (!veh || startTime < 0) return;

    float p = (Now() - startTime) / DURATION;
    if (p >= 1.0f) { startTime = -1.0f; return; }
    p = p * p * (3.0f - 2.0f * p); // ออกตัวและหยุดนุ่มๆ

    float a = p * 6.2831853f;
    float c = cosf(a), s = sinf(a);

    uintptr_t m = (uintptr_t)cam;
    Vec& right = *(Vec*)(m + 0x00);
    Vec& fwd   = *(Vec*)(m + 0x10);
    Vec& up    = *(Vec*)(m + 0x20);
    Vec& pos   = *(Vec*)(m + 0x30);
    Vec& car   = *(Vec*)((uintptr_t)veh + 0x34);

    Vec rel = { pos.x - car.x, pos.y - car.y, pos.z - car.z };
    RotZ(rel, c, s);
    pos = { car.x + rel.x, car.y + rel.y, car.z + rel.z };
    RotZ(right, c, s);
    RotZ(fwd, c, s);
    RotZ(up, c, s);
}

ON_MOD_LOAD()
{
    void* h = (void*)aml->GetLibHandle("libGTAVC.so");
    if (!h) { LOG("no libGTAVC.so"); return; }

    uintptr_t derived = aml->GetSym(h, "_ZN7CCamera22CalculateDerivedValuesEv");
    FindPlayerVehicle = (void*(*)())aml->GetSym(h, "_Z17FindPlayerVehiclev");

    if (!derived || !FindPlayerVehicle) { LOG("missing symbol"); return; }
    HOOK(CameraDerived, derived);
    LOG("loaded");
}
