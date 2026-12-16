#include "UnityUtils.h"
#include "Scanner.h"
#include "../Constants.h"
#include "../Logger.h"

static void* actorManagerGlobal = nullptr;
static void* getGlobalActor = nullptr;
static void* getPaimonEntity = nullptr;
static void* getActorByEntity = nullptr;
static DWORD actorManagerOffset = 0;

void InitializeActorAccess(bool isOversea)
{
    if (!isOversea)
    {
        if (void* site = Scanner::Scan(ActorManagerGetGlobalActorCallPattern))
        {
            // CN: load ActorManager, then call GetGlobalActor on that same instance.
            actorManagerGlobal = Scanner::ResolveRelative(site, 3, 7);
            actorManagerOffset = Scanner::ReadFieldOffset(site, 19);
            getGlobalActor = Scanner::ResolveRelative(static_cast<unsigned char*>(site) + 28);
        }
        Logf("DisplayPaimon: ActorManager table=%p, field=0x%lX, GetGlobalActor=%p",
            actorManagerGlobal, actorManagerOffset, getGlobalActor);
        return;
    }

    if (void* site = Scanner::Scan(ActorManagerAccessPatternOversea))
    {
        actorManagerGlobal = Scanner::ResolveRelative(site, 3, 7);
        actorManagerOffset = Scanner::ReadFieldOffset(site, 10);
    }
    getPaimonEntity = Scanner::Scan(GetPaimonEntityPatternOversea);
    getActorByEntity = Scanner::Scan(GetActorByEntityPattern);
}

void* GetPaimonAppearReceiver()
{
    if (!actorManagerGlobal)
        return nullptr;

    unsigned char* fields = *static_cast<unsigned char**>(actorManagerGlobal);
    if (!fields)
        return nullptr;

    // ActorManager is stored in the global manager table.
    void* manager = *reinterpret_cast<void**>(fields + actorManagerOffset);
    if (!manager)
        return nullptr;

    if (getGlobalActor)
        return reinterpret_cast<void* (*)(void*)>(getGlobalActor)(manager);

    if (!getPaimonEntity || !getActorByEntity)
        return nullptr;

    using GetEntityFn = void* (*)(const void*);
    using GetActorFn = void* (*)(void*, void*, const void*);
    void* entity = reinterpret_cast<GetEntityFn>(getPaimonEntity)(nullptr);
    return entity ? reinterpret_cast<GetActorFn>(getActorByEntity)(manager, entity, nullptr) : nullptr;
}
#include "../function/HooksShared.h"

typedef Il2CppString* (*FindStringFn)(const char*);
typedef void* (*FindGameObjectFn)(void*);

static void* g_inputDeviceStaticFields = nullptr;
static unsigned int g_inputDeviceInstanceOffset = 0;

void SetInputDeviceContext(void* staticFields, unsigned int instanceOffset)
{
    g_inputDeviceStaticFields = staticFields;
    g_inputDeviceInstanceOffset = instanceOffset;
}

void SwitchInputDevice(void* function, MoleMole::DeviceType device)
{
    if (!function || !g_inputDeviceStaticFields || !g_inputDeviceInstanceOffset)
        return;

    __try
    {
        auto* fields = *static_cast<unsigned char**>(g_inputDeviceStaticFields);
        if (!fields) return;
        void* instance = *reinterpret_cast<void**>(fields + g_inputDeviceInstanceOffset);
        if (instance)
        {
            using SwitchFn = void (*)(void*, MoleMole::DeviceType, bool, const void*);
            static_cast<SwitchFn>(function)(instance, device, false, nullptr);
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}

void* FindGameObject(const char* name)
{
    if (!findString || !findGameObject)
    {
        return nullptr;
    }

    FindStringFn findStringFunc = (FindStringFn)findString;
    void* strObj = findStringFunc(name);
    if (!strObj)
    {
        return nullptr;
    }

    FindGameObjectFn findGameObjectFunc = (FindGameObjectFn)findGameObject;
    return findGameObjectFunc(strObj);
}
