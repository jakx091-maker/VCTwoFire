// รับการแตะได้ 4 นิ้วสำหรับ GTA III (libR1.so, 32 บิต) ใช้คู่กับ classes.dex ที่แก้แล้ว
#include <mod/amlmod.h>
#include <jni.h>
#include <sys/mman.h>
#include <unistd.h>
#include <android/log.h>
#include <stdio.h>
#include <stdarg.h>
#include <pthread.h>

// จดลงไฟล์ เพื่อดูว่าติดขั้นไหน
static void LOG(const char* fmt, ...)
{
    FILE* f = fopen("/storage/emulated/0/Android/data/com.rockstar.gta3/files/gta3touch_log.txt", "a");
    if (!f) return;
    va_list args;
    va_start(args, fmt);
    vfprintf(f, fmt, args);
    va_end(args);
    fputc('\n', f);
    fclose(f);
}

MYMOD(net.example.gta3touch, GTA3Touch, 1.2, You)

// ตำแหน่งจาก libR1.so ไฟล์นี้เท่านั้น
static const uintptr_t STUB    = 0x1073fd;  // multiTouchEvent4 เดิม (ฟังก์ชันว่าง)
static const uintptr_t SLOT    = 0x351a6c;  // ช่องในตาราง JNI ที่ชี้ไปฟังก์ชันนั้น
static const uintptr_t JAVA_VM = 0x39ccd8;  // ค่าที่ NVThreadInit เก็บไว้

static void (*TouchEvent)(int type, int id, int x, int y) = nullptr;
static bool active[4];
static int  lastX[4], lastY[4];

// คิวการแตะ: เธรดหน้าจอใส่เข้าคิว แล้วเธรดเกมเป็นผู้หยิบไปทำ
struct Touch { int type, id, x, y; };
static Touch queue[256];
static int head = 0, tail = 0;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static void Push(int type, int id, int x, int y)
{
    pthread_mutex_lock(&lock);
    int next = (tail + 1) % 256;
    if (next != head) { queue[tail] = { type, id, x, y }; tail = next; }
    pthread_mutex_unlock(&lock);
}

DECL_HOOK(int, ProcessEvents, int flag)
{
    static int sent = 0;
    for (;;)
    {
        pthread_mutex_lock(&lock);
        bool has = head != tail;
        Touch t = {};
        if (has) { t = queue[head]; head = (head + 1) % 256; }
        pthread_mutex_unlock(&lock);
        if (!has) break;
        TouchEvent(t.type, t.id, t.x, t.y);
        if (sent < 5) { ++sent; LOG("game got type=%d id=%d x=%d y=%d", t.type, t.id, t.x, t.y); }
    }
    return ProcessEvents(flag);
}

static jboolean MultiTouch4(JNIEnv* env, jobject, jint, jint, jint, jint, jint, jint,
                            jint, jint, jint, jint, jobject event)
{
    static int calls = 0;
    if (calls < 5) LOG("touch call %d", ++calls);
    if (!event || !TouchEvent) return JNI_TRUE;
    jclass cls = env->GetObjectClass(event);
    jmethodID getMasked = env->GetMethodID(cls, "getActionMasked", "()I");
    jmethodID getIndex  = env->GetMethodID(cls, "getActionIndex", "()I");
    jmethodID getCount  = env->GetMethodID(cls, "getPointerCount", "()I");
    jmethodID getId     = env->GetMethodID(cls, "getPointerId", "(I)I");
    jmethodID getX      = env->GetMethodID(cls, "getX", "(I)F");
    jmethodID getY      = env->GetMethodID(cls, "getY", "(I)F");
    env->DeleteLocalRef(cls);

    int action = env->CallIntMethod(event, getMasked);
    int index  = env->CallIntMethod(event, getIndex);
    int count  = env->CallIntMethod(event, getCount);

    for (int i = 0; i < count; ++i)
    {
        int id = env->CallIntMethod(event, getId, i);
        if (id < 0 || id >= 4) continue;
        int x = (int)env->CallFloatMethod(event, getX, i);
        int y = (int)env->CallFloatMethod(event, getY, i);
        // 0/5 = กด, 1/6 = ปล่อย, 2 = ลาก, 3 = ยกเลิก
        if ((action == 0 || action == 5) && i == index)
        {
            if (active[id]) Push(1, id, lastX[id], lastY[id]);
            active[id] = true;
            Push(2, id, x, y);
        }
        else if ((((action == 1 || action == 6) && i == index) || action == 3) && active[id])
        {
            active[id] = false;
            Push(1, id, x, y);
        }
        else if (action == 2 && active[id] && (x != lastX[id] || y != lastY[id]))
            Push(3, id, x, y);
        lastX[id] = x; lastY[id] = y;
    }
    if (action == 1 || action == 3) // ยกนิ้วสุดท้ายแล้ว ปล่อยทุกนิ้วที่ค้าง
        for (int id = 0; id < 4; ++id)
            if (active[id]) { active[id] = false; Push(1, id, lastX[id], lastY[id]); }
    return JNI_TRUE;
}

ON_MOD_LOAD()
{
    LOG("--- mod loaded ---");
    uintptr_t base = aml->GetLib("libR1.so");
    void* game = aml->GetLibHandle("libR1.so");
    if (!base || !game) { LOG("libR1 not found"); return; }
    TouchEvent = (void (*)(int, int, int, int))aml->GetSym(game, "_Z14AND_TouchEventiiii");
    void** slot = (void**)(base + SLOT);
    uintptr_t process = aml->GetSym(game, "_Z13ProcessEventsb");
    if (!process) { LOG("ProcessEvents not found"); return; }
    if (!TouchEvent || (uintptr_t)*slot != base + STUB) { LOG("unsupported: event=%p slot=%p base=%p", (void*)TouchEvent, *slot, (void*)base); return; }

    HOOK(ProcessEvents, process);

    // 1) แก้ตาราง เผื่อเกมยังไม่ได้ลงทะเบียนฟังก์ชัน
    long page = sysconf(_SC_PAGESIZE);
    void* start = (void*)((uintptr_t)slot & ~(page - 1));
    if (mprotect(start, page, PROT_READ | PROT_WRITE) == 0)
    {
        *slot = (void*)MultiTouch4;
        mprotect(start, page, PROT_READ);
        LOG("table patched");
    }
    else LOG("mprotect failed");
    LOG("javavm=%p", *(void**)(base + JAVA_VM));

    // 2) ถ้าเกมลงทะเบียนไปแล้ว ให้ลงทะเบียนทับ
    if (*(void**)(base + JAVA_VM))
    {
        JNIEnv* (*GetEnv)() = (JNIEnv* (*)())aml->GetSym(game, "_Z24NVThreadGetCurrentJNIEnvv");
        JNIEnv* env = GetEnv ? GetEnv() : nullptr;
        if (!env) { LOG("no JNIEnv"); return; }
        jclass activity = env->FindClass("com/nvidia/devtech/NvEventQueueActivity");
        if (!activity) { env->ExceptionClear(); LOG("class not found"); return; }
        JNINativeMethod m = { "multiTouchEvent4", "(IIIIIIIIIILandroid/view/MotionEvent;)Z", (void*)MultiTouch4 };
        if (env->RegisterNatives(activity, &m, 1) != 0) { env->ExceptionClear(); LOG("register failed"); }
        else LOG("registered");
        env->DeleteLocalRef(activity);
    }
}
