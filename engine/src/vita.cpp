// PS Vita platform glue: heap budget, clocks. The GLES2 driver (PVR_PSP2) is loaded by SDL from app0:module.
#ifdef __vita__
#include <psp2/power.h>
#include <psp2/kernel/processmgr.h>

// newlib heap: game textures live in the GPU driver's own CDRAM/UNC heaps, so leave room for those.
extern "C" {
int _newlib_heap_size_user = 200 * 1024 * 1024;
unsigned int sceUserMainThreadStackSize = 1 * 1024 * 1024;
}

void vitaPlatformInit() {
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
}
#endif
