#include "UnityUtils.h"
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
