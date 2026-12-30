/* NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
 * SPDX-License-Identifier: AGPL-3.0-only
 * Licensed under the GNU Affero General Public License v3; see LICENSE. */

/* Opens a VST3 as the shared library it is, and asks it for one object. No SDK, no C++.
 *
 * Linux:    cc vst3_module.c -o vst3_module -ldl
 *           ./vst3_module NeonSynth.vst3/Contents/x86_64-linux/NeonSynth.so
 * Windows:  cl vst3_module.c
 *           vst3_module NeonSynth.vst3\Contents\x86_64-win\NeonSynth.vst3
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
  #include <windows.h>
  #define CALL __stdcall
  #define OPEN(path)        ((void*) LoadLibraryA (path))
  #define FIND(lib, name)   ((void*) GetProcAddress ((HMODULE) (lib), name))
  #define ENTRY "InitDll"
  #define EXIT  "ExitDll"
  /* On Windows the first eight bytes of an ID are stored as in a COM GUID. */
  #define ID(a, b, c, d) { B0 (a), B1 (a), B2 (a), B3 (a), \
                           B2 (b), B3 (b), B0 (b), B1 (b), BE (c), BE (d) }
#else
  #include <dlfcn.h>
  #define CALL
  #define OPEN(path)        dlopen (path, RTLD_LAZY)
  #define FIND(lib, name)   dlsym (lib, name)
  #define ENTRY "ModuleEntry"
  #define EXIT  "ModuleExit"
  #define ID(a, b, c, d) { BE (a), BE (b), BE (c), BE (d) }
#endif
#define B0(x) (uint8_t) (x)
#define B1(x) (uint8_t) ((x) >> 8)
#define B2(x) (uint8_t) ((x) >> 16)
#define B3(x) (uint8_t) ((x) >> 24)
#define BE(x) B3 (x), B2 (x), B1 (x), B0 (x)

/* Any VST3 object, seen from C: its first field points to a table of functions. */
typedef struct Object { void** table; } Object;

/* The slots of IPluginFactory. The first three belong to FUnknown, so every table has them. */
enum { queryInterface, addRef, release,
       getFactoryInfo, countClasses, getClassInfo, createInstance };

typedef struct
{
    uint8_t cid[16];
    int32_t cardinality;
    char    category[32], name[64];
} ClassInfo;

typedef int32_t  (CALL *QueryFn)  (Object*, const uint8_t* iid, Object** result);
typedef uint32_t (CALL *CountFn)  (Object*);                      /* release, countClasses */
typedef int32_t  (CALL *InfoFn)   (Object*, int32_t index, ClassInfo* info);
typedef int32_t  (CALL *CreateFn) (Object*, const uint8_t* cid, const uint8_t* iid,
                                   Object** result);

/* The module's exports. InitDll takes no argument; in 64-bit code it ignores the one it gets. */
typedef Object* (CALL *FactoryFn) (void);
typedef bool    (*EnterFn) (void* lib);
typedef bool    (*LeaveFn) (void);

/* IComponent and IAudioProcessor, from the SDK's headers. */
static const uint8_t componentId[16] = ID (0xE831FF31u, 0xF2D54301u, 0x928EBBEEu, 0x25697802u);
static const uint8_t processorId[16] = ID (0x42043F99u, 0xB7DA453Cu, 0xA569E79Du, 0x9AAEC33Du);

int main (int argc, char** argv)
{
    void* lib = argc > 1 ? OPEN (argv[1]) : NULL;
    if (lib == NULL) { puts ("cannot load the module"); return 1; }

    /* 1. The library's own exports, found by name. */
    FactoryFn getFactory = (FactoryFn) FIND (lib, "GetPluginFactory");
    EnterFn   enter      = (EnterFn)   FIND (lib, ENTRY);
    LeaveFn   leave      = (LeaveFn)   FIND (lib, EXIT);
    if (! getFactory || ! enter || ! leave) { puts ("not the exports of a VST3"); return 1; }
    if (! enter (lib)) { puts ("the module refused to start"); return 1; }

    /* 2. The factory. From here on nothing is found by name: calls go through tables. */
    Object* factory = getFactory();
    ClassInfo info, audio = { { 0 }, 0, "", "" };
    int32_t count = (int32_t) ((CountFn) factory->table[countClasses]) (factory);
    for (int32_t i = 0; i < count; ++i)
    {
        ((InfoFn) factory->table[getClassInfo]) (factory, i, &info);
        printf ("class %d: %s (%s)\n", (int) i, info.name, info.category);
        if (strcmp (info.category, "Audio Module Class") == 0) audio = info;
    }

    /* 3. One instance, asked for as an IComponent, then asked for its other face. */
    Object *component = NULL, *processor = NULL;
    ((CreateFn) factory->table[createInstance]) (factory, audio.cid, componentId, &component);
    if (component == NULL) { puts ("no instance"); return 1; }
    ((QueryFn) component->table[queryInterface]) (component, processorId, &processor);
    printf ("IComponent: yes, IAudioProcessor: %s\n", processor != NULL ? "yes" : "no");
    if (processor == NULL) return 1;

    /* 4. Give everything back. The object deletes itself, inside the library that made it. */
    unsigned one  = ((CountFn) processor->table[release]) (processor);
    unsigned none = ((CountFn) component->table[release]) (component);
    printf ("references left: %u, then %u\n", one, none);
    ((CountFn) factory->table[release]) (factory);
    leave();
    return 0;
}
