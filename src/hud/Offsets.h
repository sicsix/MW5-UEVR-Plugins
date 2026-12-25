#pragma once
#include <RE.h>

namespace Offsets {
    // Steam offsets from v1.12.376
    inline uintptr_t AddMotionBlurVelocityPass_Offset                = 0; // 0x1C2A040;
    inline uintptr_t ExecuteImpl_Offset                              = 0; // 0x1C37F40;
    inline uintptr_t FWidget3DSceneProxy_CanBeOccluded_Offset        = 0; // 0x25FE1F0;
    inline uintptr_t FRHICommandList_GetNativeDevice_Offset          = 0; // 0x0D8D7E0;
    inline uintptr_t FRendererModule_BeginRenderingViewFamily_Offset = 0; // 0x1CF3260;
    inline uintptr_t SCanvas_OnPaint_Offset                          = 0; // 0x186D670;

    static auto AddMotionBlurVelocityPass_Bytes =
            "48 8B C4 48 89 58 08 48 89 70 10 48 89 78 18 55 41 54 41 55 41 56 41 57 48 8D A8 18 FF FF FF 48 81 EC C0 01 00 00 0F 29 70 C8 0F 29 78 B8";
    static auto AddMotionBlurFilterPass_Bytes =
            "40 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 58 FE FF FF 48 81 EC A8 02 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 80 01 00 00";
    static auto FWidget3DSceneProxy_CanBeOccluded_Bytes =
            "0F B6 81 94 01 00 00 C0 E8 03 F6 D0 24 01 C3";
    static auto FRHICommandList_GetNativeDevice_Bytes =
            "48 89 5C 24 08 57 48 83 EC 20 8B 1D ?? ?? ?? ?? 48 8B F9 8B D3 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 ?? ?? ?? ?? ?? ?? 76 13 48 8D 15 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? E8";
    static auto FRendererModule_BeginRenderingViewFamily_Bytes =
            "40 53 55 57 41 54 41 55 41 56 41 57 48 81 EC D0 00 00 00 49 8B 48 28 45 33 E4";
    static auto SCanvas_OnPaint_Bytes =
            "4C 8B DC 41 56 48 81 EC F0 01 00 00 48 8B ?? ?? ?? ?? ?? 48 33 C4 48 89 84 24 B8 01 00 00 48 8B 84 24 30 02 00 00 4D 8B D0";

    static bool FindAll() {
        const auto text = GetExeTextRange();
        if (!text) {
            Log::LogError("[Offsets] Failed to get .text section");
            return false;
        }

        if (!Find(text.value(), "AddMotionBlurVelocityPass", AddMotionBlurVelocityPass_Bytes, AddMotionBlurVelocityPass_Offset))
            return false;

        if (!Find(text.value(), "FWidget3DSceneProxy::CanBeOccluded", FWidget3DSceneProxy_CanBeOccluded_Bytes, FWidget3DSceneProxy_CanBeOccluded_Offset))
            return false;

        if (!Find(text.value(), "FRHICommandList::GetNativeDevice", FRHICommandList_GetNativeDevice_Bytes, FRHICommandList_GetNativeDevice_Offset))
            return false;

        if (!Find(text.value(), "FRendererModule::BeginRenderingViewFamily", FRendererModule_BeginRenderingViewFamily_Bytes, FRendererModule_BeginRenderingViewFamily_Offset))
            return false;

        if (!Find(text.value(), "SCanvas::OnPaint", SCanvas_OnPaint_Bytes, SCanvas_OnPaint_Offset))
            return false;

        // ExecuteImpl of the FMotionBlurFilterPS lambda pass has no unique bytes of its own, so walk to it from
        // AddMotionBlurFilterPass (1.16.405): call -> AddDrawScreenPass -> call -> AddPass -> lea of the pass vtable
        uintptr_t rva;
        if (!Find(text.value(), "AddMotionBlurFilterPass", AddMotionBlurFilterPass_Bytes, rva))
            return false;

        uintptr_t address = (uintptr_t)text->Module + rva;
        for (const uintptr_t callOffset : {0x6FE, 0x7B}) {
            address += callOffset;
            if (*(const uint8_t*)address != 0xE8) {
                Log::LogError("[Offsets] FMotionBlurFilterPS: expected call instruction");
                return false;
            }
            address += 5 + *(const int32_t*)(address + 1);
        }

        address += 0x45;
        if (((const uint8_t*)address)[0] != 0x48 || ((const uint8_t*)address)[1] != 0x8D || ((const uint8_t*)address)[2] != 0x05) {
            Log::LogError("[Offsets] FMotionBlurFilterPS: expected lea instruction");
            return false;
        }
        address += 7 + *(const int32_t*)(address + 3);

        // Get second vtable entry, which is ExecuteImpl
        const auto vtable  = (uintptr_t*)address;
        ExecuteImpl_Offset = vtable[1] - (uintptr_t)text->Module;
        Log::LogInfo("[Offsets] ExecuteImpl offset: 0x%p", (const void*)ExecuteImpl_Offset);

        return true;
    }
}
