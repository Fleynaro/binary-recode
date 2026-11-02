# Type `_PEB`

## Type information

- **Identity:** `type.pdb.named.87e9de7ce8fc49cec3ab9e6b2620dc3c627263a62ccd083a168be936dc5a6777`
- **Name:** `_PEB`
- **Namespace:** `Global`
- **Kind:** `structure`
- **Path:** `PDB`
- **Size:** `2000 bytes`
- **Alignment:** `8 bytes`
- **Signed:** `false`
- **Source archive:** `PDB Universal`

## Fields

| Ordinal | Offset | Field | Type | Storage | Comment |
| ---: | ---: | --- | --- | ---: | --- |
| 0 | `0x0` | `InheritedAddressSpace` | [`uint1`](uint1.md) | `1 bytes` |  |
| 1 | `0x1` | `ReadImageFileExecOptions` | [`uint1`](uint1.md) | `1 bytes` |  |
| 2 | `0x2` | `BeingDebugged` | [`uint1`](uint1.md) | `1 bytes` |  |
| 3 | `0x3` | `BitField` | [`uint1`](uint1.md) | `1 bytes` |  |
| 4 | `0x3` | `ImageUsesLargePages` | [`uint1`](uint1.md) | `1 bytes, bits 0..0` |  |
| 5 | `0x3` | `IsAppContainer` | [`uint1`](uint1.md) | `1 bytes, bits 5..5` |  |
| 6 | `0x3` | `IsImageDynamicallyRelocated` | [`uint1`](uint1.md) | `1 bytes, bits 2..2` |  |
| 7 | `0x3` | `IsLongPathAwareProcess` | [`uint1`](uint1.md) | `1 bytes, bits 7..7` |  |
| 8 | `0x3` | `IsPackagedProcess` | [`uint1`](uint1.md) | `1 bytes, bits 4..4` |  |
| 9 | `0x3` | `IsProtectedProcess` | [`uint1`](uint1.md) | `1 bytes, bits 1..1` |  |
| 10 | `0x3` | `IsProtectedProcessLight` | [`uint1`](uint1.md) | `1 bytes, bits 6..6` |  |
| 11 | `0x3` | `SkipPatchingUser32Forwarders` | [`uint1`](uint1.md) | `1 bytes, bits 3..3` |  |
| 12 | `0x4` | `Padding0` | `PdbFunctionType_7055` | `4 bytes` |  |
| 13 | `0x8` | `Mutant` | `PdbVoidPointer` | `8 bytes` |  |
| 14 | `0x10` | `ImageBaseAddress` | `PdbVoidPointer` | `8 bytes` |  |
| 15 | `0x18` | `Ldr` | `PdbFunctionType_7057` | `8 bytes` |  |
| 16 | `0x20` | `ProcessParameters` | `PdbFunctionType_7059` | `8 bytes` |  |
| 17 | `0x28` | `SubSystemData` | `PdbVoidPointer` | `8 bytes` |  |
| 18 | `0x30` | `ProcessHeap` | `PdbVoidPointer` | `8 bytes` |  |
| 19 | `0x38` | `FastPebLock` | `PdbFunctionType_5889` | `8 bytes` |  |
| 20 | `0x40` | `AtlThunkSListPtr` | `PdbFunctionType_7061` | `8 bytes` |  |
| 21 | `0x48` | `IFEOKey` | `PdbVoidPointer` | `8 bytes` |  |
| 22 | `0x50` | `CrossProcessFlags` | [`uint4`](uint4.md) | `4 bytes` |  |
| 23 | `0x50` | `ProcessCurrentlyThrottled` | [`uint4`](uint4.md) | `4 bytes, bits 6..6` |  |
| 24 | `0x50` | `ProcessImagesHotPatched` | [`uint4`](uint4.md) | `4 bytes, bits 7..7` |  |
| 25 | `0x50` | `ProcessInJob` | [`uint4`](uint4.md) | `4 bytes, bits 0..0` |  |
| 26 | `0x50` | `ProcessInitializing` | [`uint4`](uint4.md) | `4 bytes, bits 1..1` |  |
| 27 | `0x50` | `ProcessPreviouslyThrottled` | [`uint4`](uint4.md) | `4 bytes, bits 5..5` |  |
| 28 | `0x50` | `ProcessUsingFTH` | [`uint4`](uint4.md) | `4 bytes, bits 4..4` |  |
| 29 | `0x50` | `ProcessUsingVCH` | [`uint4`](uint4.md) | `4 bytes, bits 3..3` |  |
| 30 | `0x50` | `ProcessUsingVEH` | [`uint4`](uint4.md) | `4 bytes, bits 2..2` |  |
| 31 | `0x50` | `ReservedBits0` | [`uint4`](uint4.md) | `4 bytes, bits 8..31` |  |
| 32 | `0x54` | `Padding1` | `PdbFunctionType_7055` | `4 bytes` |  |
| 33 | `0x58` | `KernelCallbackTable` | `PdbVoidPointer` | `8 bytes` |  |
| 34 | `0x58` | `UserSharedInfoPtr` | `PdbVoidPointer` | `8 bytes` |  |
| 35 | `0x60` | `SystemReserved` | [`uint4`](uint4.md) | `4 bytes` |  |
| 36 | `0x64` | `AtlThunkSListPtr32` | [`uint4`](uint4.md) | `4 bytes` |  |
| 37 | `0x68` | `ApiSetMap` | `PdbVoidPointer` | `8 bytes` |  |
| 38 | `0x70` | `TlsExpansionCounter` | [`uint4`](uint4.md) | `4 bytes` |  |
| 39 | `0x74` | `Padding2` | `PdbFunctionType_7055` | `4 bytes` |  |
| 40 | `0x78` | `TlsBitmap` | `PdbFunctionType_7072` | `8 bytes` |  |
| 41 | `0x80` | `TlsBitmapBits` | `PdbFunctionType_7073` | `8 bytes` |  |
| 42 | `0x88` | `ReadOnlySharedMemoryBase` | `PdbVoidPointer` | `8 bytes` |  |
| 43 | `0x90` | `SharedData` | `PdbVoidPointer` | `8 bytes` |  |
| 44 | `0x98` | `ReadOnlyStaticServerData` | `PdbFunctionType_4702` | `8 bytes` |  |
| 45 | `0xA0` | `AnsiCodePageData` | `PdbVoidPointer` | `8 bytes` |  |
| 46 | `0xA8` | `OemCodePageData` | `PdbVoidPointer` | `8 bytes` |  |
| 47 | `0xB0` | `UnicodeCaseTableData` | `PdbVoidPointer` | `8 bytes` |  |
| 48 | `0xB8` | `NumberOfProcessors` | [`uint4`](uint4.md) | `4 bytes` |  |
| 49 | `0xBC` | `NtGlobalFlag` | [`uint4`](uint4.md) | `4 bytes` |  |
| 50 | `0xC0` | `CriticalSectionTimeout` | [`_LARGE_INTEGER`](_large_integer.md) | `8 bytes` |  |
| 51 | `0xC8` | `HeapSegmentReserve` | [`uint8`](uint8.md) | `8 bytes` |  |
| 52 | `0xD0` | `HeapSegmentCommit` | [`uint8`](uint8.md) | `8 bytes` |  |
| 53 | `0xD8` | `HeapDeCommitTotalFreeThreshold` | [`uint8`](uint8.md) | `8 bytes` |  |
| 54 | `0xE0` | `HeapDeCommitFreeBlockThreshold` | [`uint8`](uint8.md) | `8 bytes` |  |
| 55 | `0xE8` | `NumberOfHeaps` | [`uint4`](uint4.md) | `4 bytes` |  |
| 56 | `0xEC` | `MaximumNumberOfHeaps` | [`uint4`](uint4.md) | `4 bytes` |  |
| 57 | `0xF0` | `ProcessHeaps` | `PdbFunctionType_4702` | `8 bytes` |  |
| 58 | `0xF8` | `GdiSharedHandleTable` | `PdbVoidPointer` | `8 bytes` |  |
| 59 | `0x100` | `ProcessStarterHelper` | `PdbVoidPointer` | `8 bytes` |  |
| 60 | `0x108` | `GdiDCAttributeList` | [`uint4`](uint4.md) | `4 bytes` |  |
| 61 | `0x10C` | `Padding3` | `PdbFunctionType_7055` | `4 bytes` |  |
| 62 | `0x110` | `LoaderLock` | `PdbFunctionType_5889` | `8 bytes` |  |
| 63 | `0x118` | `OSMajorVersion` | [`uint4`](uint4.md) | `4 bytes` |  |
| 64 | `0x11C` | `OSMinorVersion` | [`uint4`](uint4.md) | `4 bytes` |  |
| 65 | `0x120` | `OSBuildNumber` | [`uint2`](uint2.md) | `2 bytes` |  |
| 66 | `0x122` | `OSCSDVersion` | [`uint2`](uint2.md) | `2 bytes` |  |
| 67 | `0x124` | `OSPlatformId` | [`uint4`](uint4.md) | `4 bytes` |  |
| 68 | `0x128` | `ImageSubsystem` | [`uint4`](uint4.md) | `4 bytes` |  |
| 69 | `0x12C` | `ImageSubsystemMajorVersion` | [`uint4`](uint4.md) | `4 bytes` |  |
| 70 | `0x130` | `ImageSubsystemMinorVersion` | [`uint4`](uint4.md) | `4 bytes` |  |
| 71 | `0x134` | `Padding4` | `PdbFunctionType_7055` | `4 bytes` |  |
| 72 | `0x138` | `ActiveProcessAffinityMask` | [`uint8`](uint8.md) | `8 bytes` |  |
| 73 | `0x140` | `GdiHandleBuffer` | `PdbFunctionType_7074` | `240 bytes` |  |
| 74 | `0x230` | `PostProcessInitRoutine` | `PdbFunctionType_4441` | `8 bytes` |  |
| 75 | `0x238` | `TlsExpansionBitmap` | `PdbFunctionType_7072` | `8 bytes` |  |
| 76 | `0x240` | `TlsExpansionBitmapBits` | `PdbFunctionType_7075` | `128 bytes` |  |
| 77 | `0x2C0` | `SessionId` | [`uint4`](uint4.md) | `4 bytes` |  |
| 78 | `0x2C4` | `Padding5` | `PdbFunctionType_7055` | `4 bytes` |  |
| 79 | `0x2C8` | `AppCompatFlags` | [`_ULARGE_INTEGER`](_ularge_integer.md) | `8 bytes` |  |
| 80 | `0x2D0` | `AppCompatFlagsUser` | [`_ULARGE_INTEGER`](_ularge_integer.md) | `8 bytes` |  |
| 81 | `0x2D8` | `pShimData` | `PdbVoidPointer` | `8 bytes` |  |
| 82 | `0x2E0` | `AppCompatInfo` | `PdbVoidPointer` | `8 bytes` |  |
| 83 | `0x2E8` | `CSDVersion` | [`_UNICODE_STRING`](_unicode_string.md) | `16 bytes` |  |
| 84 | `0x318` | `MinimumStackCommit` | [`uint8`](uint8.md) | `8 bytes` |  |
| 85 | `0x320` | `SparePointers` | `PdbFunctionType_7082` | `16 bytes` |  |
| 86 | `0x330` | `PatchLoaderData` | `PdbVoidPointer` | `8 bytes` |  |
| 87 | `0x340` | `AppModelFeatureState` | [`uint4`](uint4.md) | `4 bytes` |  |
| 88 | `0x344` | `SpareUlongs` | `PdbFunctionType_7073` | `8 bytes` |  |
| 89 | `0x34C` | `ActiveCodePage` | [`uint2`](uint2.md) | `2 bytes` |  |
| 90 | `0x34E` | `OemCodePage` | [`uint2`](uint2.md) | `2 bytes` |  |
| 91 | `0x350` | `UseCaseMapping` | [`uint2`](uint2.md) | `2 bytes` |  |
| 92 | `0x352` | `UnusedNlsField` | [`uint2`](uint2.md) | `2 bytes` |  |
| 93 | `0x358` | `WerRegistrationData` | `PdbVoidPointer` | `8 bytes` |  |
| 94 | `0x360` | `WerShipAssertPtr` | `PdbVoidPointer` | `8 bytes` |  |
| 95 | `0x368` | `EcCodeBitMap` | `PdbVoidPointer` | `8 bytes` |  |
| 96 | `0x370` | `pImageHeaderHash` | `PdbVoidPointer` | `8 bytes` |  |
| 97 | `0x378` | `CritSecTracingEnabled` | [`uint4`](uint4.md) | `4 bytes, bits 1..1` |  |
| 98 | `0x378` | `HeapTracingEnabled` | [`uint4`](uint4.md) | `4 bytes, bits 0..0` |  |
| 99 | `0x378` | `LibLoaderTracingEnabled` | [`uint4`](uint4.md) | `4 bytes, bits 2..2` |  |
| 100 | `0x378` | `SpareTracingBits` | [`uint4`](uint4.md) | `4 bytes, bits 3..31` |  |
| 101 | `0x378` | `TracingFlags` | [`uint4`](uint4.md) | `4 bytes` |  |
| 102 | `0x37C` | `Padding6` | `PdbFunctionType_7055` | `4 bytes` |  |
| 103 | `0x380` | `CsrServerReadOnlySharedMemoryBase` | [`uint8`](uint8.md) | `8 bytes` |  |
| 104 | `0x388` | `TppWorkerpListLock` | [`uint8`](uint8.md) | `8 bytes` |  |
| 105 | `0x390` | `TppWorkerpList` | [`_LIST_ENTRY`](_list_entry.md) | `16 bytes` |  |
| 106 | `0x3A0` | `WaitOnAddressHashTable` | `PdbFunctionType_7086` | `1024 bytes` |  |
| 107 | `0x7A0` | `TelemetryCoverageHeader` | `PdbVoidPointer` | `8 bytes` |  |
| 108 | `0x7A8` | `CloudFileFlags` | [`uint4`](uint4.md) | `4 bytes` |  |
| 109 | `0x7AC` | `CloudFileDiagFlags` | [`uint4`](uint4.md) | `4 bytes` |  |
| 110 | `0x7B0` | `PlaceholderCompatibilityMode` | [`int1`](int1.md) | `1 bytes` |  |
| 111 | `0x7B1` | `PlaceholderCompatibilityModeReserved` | `PdbFunctionType_7087` | `7 bytes` |  |
| 112 | `0x7C0` | `LeapSecondFlags` | [`uint4`](uint4.md) | `4 bytes` |  |
| 113 | `0x7C0` | `Reserved` | [`uint4`](uint4.md) | `4 bytes, bits 1..31` |  |
| 114 | `0x7C0` | `SixtySecondEnabled` | [`uint4`](uint4.md) | `4 bytes, bits 0..0` |  |
| 115 | `0x7C4` | `NtGlobalFlag2` | [`uint4`](uint4.md) | `4 bytes` |  |
| 116 | `0x7C8` | `ExtendedFeatureDisableMask` | [`uint8`](uint8.md) | `8 bytes` |  |

## Generated C++

```cpp
// Generated by ReCode C++23 type projection.
#pragma once

#include <cstddef>
#include <cstdint>
// Define RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT to enable recovered ABI layout assertions.
union _LARGE_INTEGER;
struct _LIST_ENTRY;
struct _PEB;
struct _PEB_LDR_DATA;
struct _RTL_BITMAP;
struct _RTL_CRITICAL_SECTION;
struct _RTL_USER_PROCESS_PARAMETERS;
union _SLIST_HEADER;
union _ULARGE_INTEGER;
struct _UNICODE_STRING;

#include "types/pdb/PdbFunctionType_4196_091322f1ce2e.h"
#include "types/pdb/_LARGE_INTEGER_81481823ada3.h"
#include "types/pdb/_LIST_ENTRY_9ca12a713b00.h"
#include "types/pdb/_ULARGE_INTEGER_1a29f6e2d990.h"
#include "types/pdb/_UNICODE_STRING_00d4a26aff45.h"
#include "types/primitives.h"

// <recode-type id="type.pdb.named.87e9de7ce8fc49cec3ab9e6b2620dc3c627263a62ccd083a168be936dc5a6777">
#ifndef RECODE_TYPE_DECL_0fa38e58de97621c
#define RECODE_TYPE_DECL_0fa38e58de97621c
#pragma pack(push, 1)
struct alignas(8) _PEB {
    union {
        uint1 InheritedAddressSpace;
        std::uint8_t recode_padding_0[1];
    };
    union {
        uint1 ReadImageFileExecOptions;
        std::uint8_t recode_padding_1[1];
    };
    union {
        uint1 BeingDebugged;
        std::uint8_t recode_padding_2[1];
    };
    union {
        struct {
            union {
                struct {
                    std::uint8_t ImageUsesLargePages : 1; // offset 3 | bit offset 0 | No comment
                    std::uint8_t IsProtectedProcess : 1; // offset 3 | bit offset 1 | No comment
                    std::uint8_t IsImageDynamicallyRelocated : 1; // offset 3 | bit offset 2 | No comment
                    std::uint8_t SkipPatchingUser32Forwarders : 1; // offset 3 | bit offset 3 | No comment
                    std::uint8_t IsPackagedProcess : 1; // offset 3 | bit offset 4 | No comment
                    std::uint8_t IsAppContainer : 1; // offset 3 | bit offset 5 | No comment
                    std::uint8_t IsProtectedProcessLight : 1; // offset 3 | bit offset 6 | No comment
                    std::uint8_t IsLongPathAwareProcess : 1; // offset 3 | bit offset 7 | No comment
                };
                std::uint8_t recode_padding_3[1];
            };
        };
        struct {
            union {
                uint1 BitField;
                std::uint8_t recode_padding_4[1];
            };
        };
    };
    union {
        uint1 Padding0[4];
        std::uint8_t recode_padding_5[4];
    };
    union {
        void_t *Mutant;
        std::uint8_t recode_padding_6[8];
    };
    union {
        void_t *ImageBaseAddress;
        std::uint8_t recode_padding_7[8];
    };
    union {
        _PEB_LDR_DATA *Ldr;
        std::uint8_t recode_padding_8[8];
    };
    union {
        _RTL_USER_PROCESS_PARAMETERS *ProcessParameters;
        std::uint8_t recode_padding_9[8];
    };
    union {
        void_t *SubSystemData;
        std::uint8_t recode_padding_10[8];
    };
    union {
        void_t *ProcessHeap;
        std::uint8_t recode_padding_11[8];
    };
    union {
        _RTL_CRITICAL_SECTION *FastPebLock;
        std::uint8_t recode_padding_12[8];
    };
    union {
        _SLIST_HEADER *AtlThunkSListPtr;
        std::uint8_t recode_padding_13[8];
    };
    union {
        void_t *IFEOKey;
        std::uint8_t recode_padding_14[8];
    };
    union {
        struct {
            union {
                struct {
                    std::uint32_t ProcessInJob : 1; // offset 80 | bit offset 0 | No comment
                    std::uint32_t ProcessInitializing : 1; // offset 80 | bit offset 1 | No comment
                    std::uint32_t ProcessUsingVEH : 1; // offset 80 | bit offset 2 | No comment
                    std::uint32_t ProcessUsingVCH : 1; // offset 80 | bit offset 3 | No comment
                    std::uint32_t ProcessUsingFTH : 1; // offset 80 | bit offset 4 | No comment
                    std::uint32_t ProcessPreviouslyThrottled : 1; // offset 80 | bit offset 5 | No comment
                    std::uint32_t ProcessCurrentlyThrottled : 1; // offset 80 | bit offset 6 | No comment
                    std::uint32_t ProcessImagesHotPatched : 1; // offset 80 | bit offset 7 | No comment
                    std::uint32_t ReservedBits0 : 24; // offset 80 | bit offset 8 | No comment
                };
                std::uint8_t recode_padding_15[4];
            };
        };
        struct {
            union {
                uint4 CrossProcessFlags;
                std::uint8_t recode_padding_16[4];
            };
        };
    };
    union {
        uint1 Padding1[4];
        std::uint8_t recode_padding_17[4];
    };
    union {
        struct {
            union {
                void_t *KernelCallbackTable;
                std::uint8_t recode_padding_18[8];
            };
        };
        struct {
            union {
                void_t *UserSharedInfoPtr;
                std::uint8_t recode_padding_19[8];
            };
        };
    };
    union {
        uint4 SystemReserved;
        std::uint8_t recode_padding_20[4];
    };
    union {
        uint4 AtlThunkSListPtr32;
        std::uint8_t recode_padding_21[4];
    };
    union {
        void_t *ApiSetMap;
        std::uint8_t recode_padding_22[8];
    };
    union {
        uint4 TlsExpansionCounter;
        std::uint8_t recode_padding_23[4];
    };
    union {
        uint1 Padding2[4];
        std::uint8_t recode_padding_24[4];
    };
    union {
        _RTL_BITMAP *TlsBitmap;
        std::uint8_t recode_padding_25[8];
    };
    union {
        uint4 TlsBitmapBits[2];
        std::uint8_t recode_padding_26[8];
    };
    union {
        void_t *ReadOnlySharedMemoryBase;
        std::uint8_t recode_padding_27[8];
    };
    union {
        void_t *SharedData;
        std::uint8_t recode_padding_28[8];
    };
    union {
        void_t **ReadOnlyStaticServerData;
        std::uint8_t recode_padding_29[8];
    };
    union {
        void_t *AnsiCodePageData;
        std::uint8_t recode_padding_30[8];
    };
    union {
        void_t *OemCodePageData;
        std::uint8_t recode_padding_31[8];
    };
    union {
        void_t *UnicodeCaseTableData;
        std::uint8_t recode_padding_32[8];
    };
    union {
        uint4 NumberOfProcessors;
        std::uint8_t recode_padding_33[4];
    };
    union {
        uint4 NtGlobalFlag;
        std::uint8_t recode_padding_34[4];
    };
    union {
        _LARGE_INTEGER CriticalSectionTimeout;
        std::uint8_t recode_padding_35[8];
    };
    union {
        uint8 HeapSegmentReserve;
        std::uint8_t recode_padding_36[8];
    };
    union {
        uint8 HeapSegmentCommit;
        std::uint8_t recode_padding_37[8];
    };
    union {
        uint8 HeapDeCommitTotalFreeThreshold;
        std::uint8_t recode_padding_38[8];
    };
    union {
        uint8 HeapDeCommitFreeBlockThreshold;
        std::uint8_t recode_padding_39[8];
    };
    union {
        uint4 NumberOfHeaps;
        std::uint8_t recode_padding_40[4];
    };
    union {
        uint4 MaximumNumberOfHeaps;
        std::uint8_t recode_padding_41[4];
    };
    union {
        void_t **ProcessHeaps;
        std::uint8_t recode_padding_42[8];
    };
    union {
        void_t *GdiSharedHandleTable;
        std::uint8_t recode_padding_43[8];
    };
    union {
        void_t *ProcessStarterHelper;
        std::uint8_t recode_padding_44[8];
    };
    union {
        uint4 GdiDCAttributeList;
        std::uint8_t recode_padding_45[4];
    };
    union {
        uint1 Padding3[4];
        std::uint8_t recode_padding_46[4];
    };
    union {
        _RTL_CRITICAL_SECTION *LoaderLock;
        std::uint8_t recode_padding_47[8];
    };
    union {
        uint4 OSMajorVersion;
        std::uint8_t recode_padding_48[4];
    };
    union {
        uint4 OSMinorVersion;
        std::uint8_t recode_padding_49[4];
    };
    union {
        uint2 OSBuildNumber;
        std::uint8_t recode_padding_50[2];
    };
    union {
        uint2 OSCSDVersion;
        std::uint8_t recode_padding_51[2];
    };
    union {
        uint4 OSPlatformId;
        std::uint8_t recode_padding_52[4];
    };
    union {
        uint4 ImageSubsystem;
        std::uint8_t recode_padding_53[4];
    };
    union {
        uint4 ImageSubsystemMajorVersion;
        std::uint8_t recode_padding_54[4];
    };
    union {
        uint4 ImageSubsystemMinorVersion;
        std::uint8_t recode_padding_55[4];
    };
    union {
        uint1 Padding4[4];
        std::uint8_t recode_padding_56[4];
    };
    union {
        uint8 ActiveProcessAffinityMask;
        std::uint8_t recode_padding_57[8];
    };
    union {
        uint4 GdiHandleBuffer[60];
        std::uint8_t recode_padding_58[240];
    };
    union {
        PdbFunctionType_4196 PostProcessInitRoutine;
        std::uint8_t recode_padding_59[8];
    };
    union {
        _RTL_BITMAP *TlsExpansionBitmap;
        std::uint8_t recode_padding_60[8];
    };
    union {
        uint4 TlsExpansionBitmapBits[32];
        std::uint8_t recode_padding_61[128];
    };
    union {
        uint4 SessionId;
        std::uint8_t recode_padding_62[4];
    };
    union {
        uint1 Padding5[4];
        std::uint8_t recode_padding_63[4];
    };
    union {
        _ULARGE_INTEGER AppCompatFlags;
        std::uint8_t recode_padding_64[8];
    };
    union {
        _ULARGE_INTEGER AppCompatFlagsUser;
        std::uint8_t recode_padding_65[8];
    };
    union {
        void_t *pShimData;
        std::uint8_t recode_padding_66[8];
    };
    union {
        void_t *AppCompatInfo;
        std::uint8_t recode_padding_67[8];
    };
    union {
        _UNICODE_STRING CSDVersion;
        std::uint8_t recode_padding_68[16];
    };
    std::uint8_t recode_padding_69[32]; // layout gap (synthetic)
    union {
        uint8 MinimumStackCommit;
        std::uint8_t recode_padding_70[8];
    };
    union {
        void_t *SparePointers[2];
        std::uint8_t recode_padding_71[16];
    };
    union {
        void_t *PatchLoaderData;
        std::uint8_t recode_padding_72[8];
    };
    std::uint8_t recode_padding_73[8]; // layout gap (synthetic)
    union {
        uint4 AppModelFeatureState;
        std::uint8_t recode_padding_74[4];
    };
    union {
        uint4 SpareUlongs[2];
        std::uint8_t recode_padding_75[8];
    };
    union {
        uint2 ActiveCodePage;
        std::uint8_t recode_padding_76[2];
    };
    union {
        uint2 OemCodePage;
        std::uint8_t recode_padding_77[2];
    };
    union {
        uint2 UseCaseMapping;
        std::uint8_t recode_padding_78[2];
    };
    union {
        uint2 UnusedNlsField;
        std::uint8_t recode_padding_79[2];
    };
    std::uint8_t recode_padding_80[4]; // layout gap (synthetic)
    union {
        void_t *WerRegistrationData;
        std::uint8_t recode_padding_81[8];
    };
    union {
        void_t *WerShipAssertPtr;
        std::uint8_t recode_padding_82[8];
    };
    union {
        void_t *EcCodeBitMap;
        std::uint8_t recode_padding_83[8];
    };
    union {
        void_t *pImageHeaderHash;
        std::uint8_t recode_padding_84[8];
    };
    union {
        struct {
            union {
                struct {
                    std::uint32_t HeapTracingEnabled : 1; // offset 888 | bit offset 0 | No comment
                    std::uint32_t CritSecTracingEnabled : 1; // offset 888 | bit offset 1 | No comment
                    std::uint32_t LibLoaderTracingEnabled : 1; // offset 888 | bit offset 2 | No comment
                    std::uint32_t SpareTracingBits : 29; // offset 888 | bit offset 3 | No comment
                };
                std::uint8_t recode_padding_85[4];
            };
        };
        struct {
            union {
                uint4 TracingFlags;
                std::uint8_t recode_padding_86[4];
            };
        };
    };
    union {
        uint1 Padding6[4];
        std::uint8_t recode_padding_87[4];
    };
    union {
        uint8 CsrServerReadOnlySharedMemoryBase;
        std::uint8_t recode_padding_88[8];
    };
    union {
        uint8 TppWorkerpListLock;
        std::uint8_t recode_padding_89[8];
    };
    union {
        _LIST_ENTRY TppWorkerpList;
        std::uint8_t recode_padding_90[16];
    };
    union {
        void_t *WaitOnAddressHashTable[128];
        std::uint8_t recode_padding_91[1024];
    };
    union {
        void_t *TelemetryCoverageHeader;
        std::uint8_t recode_padding_92[8];
    };
    union {
        uint4 CloudFileFlags;
        std::uint8_t recode_padding_93[4];
    };
    union {
        uint4 CloudFileDiagFlags;
        std::uint8_t recode_padding_94[4];
    };
    union {
        int1 PlaceholderCompatibilityMode;
        std::uint8_t recode_padding_95[1];
    };
    union {
        int1 PlaceholderCompatibilityModeReserved[7];
        std::uint8_t recode_padding_96[7];
    };
    std::uint8_t recode_padding_97[8]; // layout gap (synthetic)
    union {
        struct {
            union {
                struct {
                    std::uint32_t SixtySecondEnabled : 1; // offset 1984 | bit offset 0 | No comment
                    std::uint32_t Reserved : 31; // offset 1984 | bit offset 1 | No comment
                };
                std::uint8_t recode_padding_98[4];
            };
        };
        struct {
            union {
                uint4 LeapSecondFlags;
                std::uint8_t recode_padding_99[4];
            };
        };
    };
    union {
        uint4 NtGlobalFlag2;
        std::uint8_t recode_padding_100[4];
    };
    union {
        uint8 ExtendedFeatureDisableMask;
        std::uint8_t recode_padding_101[8];
    };
};
#pragma pack(pop)
#ifdef RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT
static_assert(sizeof(_PEB) == 2000, "ReCode type size mismatch: _PEB");
static_assert(alignof(_PEB) == 8, "ReCode type alignment mismatch: _PEB");
static_assert(offsetof(_PEB, InheritedAddressSpace) == 0, "ReCode field offset mismatch: InheritedAddressSpace");
static_assert(offsetof(_PEB, ReadImageFileExecOptions) == 1, "ReCode field offset mismatch: ReadImageFileExecOptions");
static_assert(offsetof(_PEB, BeingDebugged) == 2, "ReCode field offset mismatch: BeingDebugged");
static_assert(offsetof(_PEB, BitField) == 3, "ReCode field offset mismatch: BitField");
static_assert(offsetof(_PEB, Padding0) == 4, "ReCode field offset mismatch: Padding0");
static_assert(offsetof(_PEB, Mutant) == 8, "ReCode field offset mismatch: Mutant");
static_assert(offsetof(_PEB, ImageBaseAddress) == 16, "ReCode field offset mismatch: ImageBaseAddress");
static_assert(offsetof(_PEB, Ldr) == 24, "ReCode field offset mismatch: Ldr");
static_assert(offsetof(_PEB, ProcessParameters) == 32, "ReCode field offset mismatch: ProcessParameters");
static_assert(offsetof(_PEB, SubSystemData) == 40, "ReCode field offset mismatch: SubSystemData");
static_assert(offsetof(_PEB, ProcessHeap) == 48, "ReCode field offset mismatch: ProcessHeap");
static_assert(offsetof(_PEB, FastPebLock) == 56, "ReCode field offset mismatch: FastPebLock");
static_assert(offsetof(_PEB, AtlThunkSListPtr) == 64, "ReCode field offset mismatch: AtlThunkSListPtr");
static_assert(offsetof(_PEB, IFEOKey) == 72, "ReCode field offset mismatch: IFEOKey");
static_assert(offsetof(_PEB, CrossProcessFlags) == 80, "ReCode field offset mismatch: CrossProcessFlags");
static_assert(offsetof(_PEB, Padding1) == 84, "ReCode field offset mismatch: Padding1");
static_assert(offsetof(_PEB, KernelCallbackTable) == 88, "ReCode field offset mismatch: KernelCallbackTable");
static_assert(offsetof(_PEB, UserSharedInfoPtr) == 88, "ReCode field offset mismatch: UserSharedInfoPtr");
static_assert(offsetof(_PEB, SystemReserved) == 96, "ReCode field offset mismatch: SystemReserved");
static_assert(offsetof(_PEB, AtlThunkSListPtr32) == 100, "ReCode field offset mismatch: AtlThunkSListPtr32");
static_assert(offsetof(_PEB, ApiSetMap) == 104, "ReCode field offset mismatch: ApiSetMap");
static_assert(offsetof(_PEB, TlsExpansionCounter) == 112, "ReCode field offset mismatch: TlsExpansionCounter");
static_assert(offsetof(_PEB, Padding2) == 116, "ReCode field offset mismatch: Padding2");
static_assert(offsetof(_PEB, TlsBitmap) == 120, "ReCode field offset mismatch: TlsBitmap");
static_assert(offsetof(_PEB, TlsBitmapBits) == 128, "ReCode field offset mismatch: TlsBitmapBits");
static_assert(offsetof(_PEB, ReadOnlySharedMemoryBase) == 136, "ReCode field offset mismatch: ReadOnlySharedMemoryBase");
static_assert(offsetof(_PEB, SharedData) == 144, "ReCode field offset mismatch: SharedData");
static_assert(offsetof(_PEB, ReadOnlyStaticServerData) == 152, "ReCode field offset mismatch: ReadOnlyStaticServerData");
static_assert(offsetof(_PEB, AnsiCodePageData) == 160, "ReCode field offset mismatch: AnsiCodePageData");
static_assert(offsetof(_PEB, OemCodePageData) == 168, "ReCode field offset mismatch: OemCodePageData");
static_assert(offsetof(_PEB, UnicodeCaseTableData) == 176, "ReCode field offset mismatch: UnicodeCaseTableData");
static_assert(offsetof(_PEB, NumberOfProcessors) == 184, "ReCode field offset mismatch: NumberOfProcessors");
static_assert(offsetof(_PEB, NtGlobalFlag) == 188, "ReCode field offset mismatch: NtGlobalFlag");
static_assert(offsetof(_PEB, CriticalSectionTimeout) == 192, "ReCode field offset mismatch: CriticalSectionTimeout");
static_assert(offsetof(_PEB, HeapSegmentReserve) == 200, "ReCode field offset mismatch: HeapSegmentReserve");
static_assert(offsetof(_PEB, HeapSegmentCommit) == 208, "ReCode field offset mismatch: HeapSegmentCommit");
static_assert(offsetof(_PEB, HeapDeCommitTotalFreeThreshold) == 216, "ReCode field offset mismatch: HeapDeCommitTotalFreeThreshold");
static_assert(offsetof(_PEB, HeapDeCommitFreeBlockThreshold) == 224, "ReCode field offset mismatch: HeapDeCommitFreeBlockThreshold");
static_assert(offsetof(_PEB, NumberOfHeaps) == 232, "ReCode field offset mismatch: NumberOfHeaps");
static_assert(offsetof(_PEB, MaximumNumberOfHeaps) == 236, "ReCode field offset mismatch: MaximumNumberOfHeaps");
static_assert(offsetof(_PEB, ProcessHeaps) == 240, "ReCode field offset mismatch: ProcessHeaps");
static_assert(offsetof(_PEB, GdiSharedHandleTable) == 248, "ReCode field offset mismatch: GdiSharedHandleTable");
static_assert(offsetof(_PEB, ProcessStarterHelper) == 256, "ReCode field offset mismatch: ProcessStarterHelper");
static_assert(offsetof(_PEB, GdiDCAttributeList) == 264, "ReCode field offset mismatch: GdiDCAttributeList");
static_assert(offsetof(_PEB, Padding3) == 268, "ReCode field offset mismatch: Padding3");
static_assert(offsetof(_PEB, LoaderLock) == 272, "ReCode field offset mismatch: LoaderLock");
static_assert(offsetof(_PEB, OSMajorVersion) == 280, "ReCode field offset mismatch: OSMajorVersion");
static_assert(offsetof(_PEB, OSMinorVersion) == 284, "ReCode field offset mismatch: OSMinorVersion");
static_assert(offsetof(_PEB, OSBuildNumber) == 288, "ReCode field offset mismatch: OSBuildNumber");
static_assert(offsetof(_PEB, OSCSDVersion) == 290, "ReCode field offset mismatch: OSCSDVersion");
static_assert(offsetof(_PEB, OSPlatformId) == 292, "ReCode field offset mismatch: OSPlatformId");
static_assert(offsetof(_PEB, ImageSubsystem) == 296, "ReCode field offset mismatch: ImageSubsystem");
static_assert(offsetof(_PEB, ImageSubsystemMajorVersion) == 300, "ReCode field offset mismatch: ImageSubsystemMajorVersion");
static_assert(offsetof(_PEB, ImageSubsystemMinorVersion) == 304, "ReCode field offset mismatch: ImageSubsystemMinorVersion");
static_assert(offsetof(_PEB, Padding4) == 308, "ReCode field offset mismatch: Padding4");
static_assert(offsetof(_PEB, ActiveProcessAffinityMask) == 312, "ReCode field offset mismatch: ActiveProcessAffinityMask");
static_assert(offsetof(_PEB, GdiHandleBuffer) == 320, "ReCode field offset mismatch: GdiHandleBuffer");
static_assert(offsetof(_PEB, PostProcessInitRoutine) == 560, "ReCode field offset mismatch: PostProcessInitRoutine");
static_assert(offsetof(_PEB, TlsExpansionBitmap) == 568, "ReCode field offset mismatch: TlsExpansionBitmap");
static_assert(offsetof(_PEB, TlsExpansionBitmapBits) == 576, "ReCode field offset mismatch: TlsExpansionBitmapBits");
static_assert(offsetof(_PEB, SessionId) == 704, "ReCode field offset mismatch: SessionId");
static_assert(offsetof(_PEB, Padding5) == 708, "ReCode field offset mismatch: Padding5");
static_assert(offsetof(_PEB, AppCompatFlags) == 712, "ReCode field offset mismatch: AppCompatFlags");
static_assert(offsetof(_PEB, AppCompatFlagsUser) == 720, "ReCode field offset mismatch: AppCompatFlagsUser");
static_assert(offsetof(_PEB, pShimData) == 728, "ReCode field offset mismatch: pShimData");
static_assert(offsetof(_PEB, AppCompatInfo) == 736, "ReCode field offset mismatch: AppCompatInfo");
static_assert(offsetof(_PEB, CSDVersion) == 744, "ReCode field offset mismatch: CSDVersion");
static_assert(offsetof(_PEB, MinimumStackCommit) == 792, "ReCode field offset mismatch: MinimumStackCommit");
static_assert(offsetof(_PEB, SparePointers) == 800, "ReCode field offset mismatch: SparePointers");
static_assert(offsetof(_PEB, PatchLoaderData) == 816, "ReCode field offset mismatch: PatchLoaderData");
static_assert(offsetof(_PEB, AppModelFeatureState) == 832, "ReCode field offset mismatch: AppModelFeatureState");
static_assert(offsetof(_PEB, SpareUlongs) == 836, "ReCode field offset mismatch: SpareUlongs");
static_assert(offsetof(_PEB, ActiveCodePage) == 844, "ReCode field offset mismatch: ActiveCodePage");
static_assert(offsetof(_PEB, OemCodePage) == 846, "ReCode field offset mismatch: OemCodePage");
static_assert(offsetof(_PEB, UseCaseMapping) == 848, "ReCode field offset mismatch: UseCaseMapping");
static_assert(offsetof(_PEB, UnusedNlsField) == 850, "ReCode field offset mismatch: UnusedNlsField");
static_assert(offsetof(_PEB, WerRegistrationData) == 856, "ReCode field offset mismatch: WerRegistrationData");
static_assert(offsetof(_PEB, WerShipAssertPtr) == 864, "ReCode field offset mismatch: WerShipAssertPtr");
static_assert(offsetof(_PEB, EcCodeBitMap) == 872, "ReCode field offset mismatch: EcCodeBitMap");
static_assert(offsetof(_PEB, pImageHeaderHash) == 880, "ReCode field offset mismatch: pImageHeaderHash");
static_assert(offsetof(_PEB, TracingFlags) == 888, "ReCode field offset mismatch: TracingFlags");
static_assert(offsetof(_PEB, Padding6) == 892, "ReCode field offset mismatch: Padding6");
static_assert(offsetof(_PEB, CsrServerReadOnlySharedMemoryBase) == 896, "ReCode field offset mismatch: CsrServerReadOnlySharedMemoryBase");
static_assert(offsetof(_PEB, TppWorkerpListLock) == 904, "ReCode field offset mismatch: TppWorkerpListLock");
static_assert(offsetof(_PEB, TppWorkerpList) == 912, "ReCode field offset mismatch: TppWorkerpList");
static_assert(offsetof(_PEB, WaitOnAddressHashTable) == 928, "ReCode field offset mismatch: WaitOnAddressHashTable");
static_assert(offsetof(_PEB, TelemetryCoverageHeader) == 1952, "ReCode field offset mismatch: TelemetryCoverageHeader");
static_assert(offsetof(_PEB, CloudFileFlags) == 1960, "ReCode field offset mismatch: CloudFileFlags");
static_assert(offsetof(_PEB, CloudFileDiagFlags) == 1964, "ReCode field offset mismatch: CloudFileDiagFlags");
static_assert(offsetof(_PEB, PlaceholderCompatibilityMode) == 1968, "ReCode field offset mismatch: PlaceholderCompatibilityMode");
static_assert(offsetof(_PEB, PlaceholderCompatibilityModeReserved) == 1969, "ReCode field offset mismatch: PlaceholderCompatibilityModeReserved");
static_assert(offsetof(_PEB, LeapSecondFlags) == 1984, "ReCode field offset mismatch: LeapSecondFlags");
static_assert(offsetof(_PEB, NtGlobalFlag2) == 1988, "ReCode field offset mismatch: NtGlobalFlag2");
static_assert(offsetof(_PEB, ExtendedFeatureDisableMask) == 1992, "ReCode field offset mismatch: ExtendedFeatureDisableMask");
#endif // RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT
// </recode-type>

#endif // RECODE_TYPE_DECL_0fa38e58de97621c


```
