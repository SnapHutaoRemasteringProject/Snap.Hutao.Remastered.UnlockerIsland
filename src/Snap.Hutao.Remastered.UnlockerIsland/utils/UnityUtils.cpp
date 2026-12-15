#include "UnityUtils.h"
#include "Scanner.h"
#include "../Constants.h"

static void* actorManagerGlobal = nullptr;
static void* getPaimonEntity = nullptr;
static void* getActorByEntity = nullptr;
static DWORD actorManagerOffset = 0;

void InitializeActorAccess()
{
    if (auto* site = Scanner::Scan(ActorManagerAccessPattern, ActorManagerAccessPatternOversea))
    {
        actorManagerGlobal = Scanner::ResolveRelative(site, 3, 7);
        actorManagerOffset = Scanner::ReadFieldOffset(site, 10);
    }
    getPaimonEntity = Scanner::Scan(GetPaimonEntityPattern, GetPaimonEntityPatternOversea);
    getActorByEntity = Scanner::Scan(GetActorByEntityPattern);
}

void* GetPaimonActor()
{
    if (!actorManagerGlobal || !actorManagerOffset || !getPaimonEntity || !getActorByEntity)
        return nullptr;

    auto* fields = *static_cast<unsigned char**>(actorManagerGlobal);
    if (!fields)
        return nullptr;

    // ActorManager is stored in the global manager table.
    auto* manager = *reinterpret_cast<void**>(fields + actorManagerOffset);
    if (!manager)
        return nullptr;

    using GetEntityFn = void* (*)(const void*);
    using GetActorFn = void* (*)(void*, void*, const void*);
    auto* entity = reinterpret_cast<GetEntityFn>(getPaimonEntity)(nullptr);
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
