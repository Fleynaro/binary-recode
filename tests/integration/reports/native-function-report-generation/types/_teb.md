# Type `_TEB`

## Type information

- **Identity:** `type.pdb.named.82d454d76cb9ae3fafd398cd4a0bef4c9704e51a58b74f048654bff4e6ca809c`
- **Name:** `_TEB`
- **Namespace:** `Global`
- **Kind:** `structure`
- **Path:** `PDB`
- **Size:** `6264 bytes`
- **Alignment:** `8 bytes`
- **Signed:** `false`
- **Source archive:** `PDB Universal`

## Fields

| Ordinal | Offset | Field | Type | Storage | Comment |
| ---: | ---: | --- | --- | ---: | --- |
| 0 | `0x0` | `NtTib` | [`_NT_TIB`](_nt_tib.md) | `56 bytes` |  |
| 1 | `0x38` | `EnvironmentPointer` | `PdbVoidPointer` | `8 bytes` |  |
| 2 | `0x40` | `ClientId` | [`_CLIENT_ID`](_client_id.md) | `16 bytes` |  |
| 3 | `0x50` | `ActiveRpcHandle` | `PdbVoidPointer` | `8 bytes` |  |
| 4 | `0x58` | `ThreadLocalStoragePointer` | `PdbVoidPointer` | `8 bytes` |  |
| 5 | `0x60` | `ProcessEnvironmentBlock` | `PdbFunctionType_6990` | `8 bytes` |  |
| 6 | `0x68` | `LastErrorValue` | [`uint4`](uint4.md) | `4 bytes` |  |
| 7 | `0x6C` | `CountOfOwnedCriticalSections` | [`uint4`](uint4.md) | `4 bytes` |  |
| 8 | `0x70` | `CsrClientThread` | `PdbVoidPointer` | `8 bytes` |  |
| 9 | `0x78` | `Win32ThreadInfo` | `PdbVoidPointer` | `8 bytes` |  |
| 10 | `0x80` | `User32Reserved` | `PdbFunctionType_7099` | `104 bytes` |  |
| 11 | `0xE8` | `UserReserved` | `PdbFunctionType_7100` | `20 bytes` |  |
| 12 | `0x100` | `WOW32Reserved` | `PdbVoidPointer` | `8 bytes` |  |
| 13 | `0x108` | `CurrentLocale` | [`uint4`](uint4.md) | `4 bytes` |  |
| 14 | `0x10C` | `FpSoftwareStatusRegister` | [`uint4`](uint4.md) | `4 bytes` |  |
| 15 | `0x110` | `ReservedForDebuggerInstrumentation` | `PdbFunctionType_7101` | `128 bytes` |  |
| 16 | `0x190` | `SystemReserved1` | `PdbFunctionType_7102` | `200 bytes` |  |
| 17 | `0x258` | `HeapFlsData` | `PdbVoidPointer` | `8 bytes` |  |
| 18 | `0x260` | `RngState` | `PdbFunctionType_6718` | `32 bytes` |  |
| 19 | `0x280` | `PlaceholderCompatibilityMode` | [`int1`](int1.md) | `1 bytes` |  |
| 20 | `0x281` | `PlaceholderHydrationAlwaysExplicit` | [`uint1`](uint1.md) | `1 bytes` |  |
| 21 | `0x282` | `PlaceholderReserved` | `PdbFunctionType_7103` | `10 bytes` |  |
| 22 | `0x28C` | `ProxiedProcessId` | [`uint4`](uint4.md) | `4 bytes` |  |
| 23 | `0x290` | `_ActivationStack` | [`_ACTIVATION_CONTEXT_STACK`](_activation_context_stack.md) | `40 bytes` |  |
| 24 | `0x2B8` | `WorkingOnBehalfTicket` | `PdbFunctionType_5957` | `8 bytes` |  |
| 25 | `0x2C0` | `ExceptionCode` | [`int4`](int4.md) | `4 bytes` |  |
| 26 | `0x2C4` | `Padding0` | `PdbFunctionType_7055` | `4 bytes` |  |
| 27 | `0x2C8` | `ActivationContextStackPointer` | `PdbFunctionType_7105` | `8 bytes` |  |
| 28 | `0x2D0` | `InstrumentationCallbackSp` | [`uint8`](uint8.md) | `8 bytes` |  |
| 29 | `0x2D8` | `InstrumentationCallbackPreviousPc` | [`uint8`](uint8.md) | `8 bytes` |  |
| 30 | `0x2E0` | `InstrumentationCallbackPreviousSp` | [`uint8`](uint8.md) | `8 bytes` |  |
| 31 | `0x2E8` | `TxFsContext` | [`uint4`](uint4.md) | `4 bytes` |  |
| 32 | `0x2EC` | `InstrumentationCallbackDisabled` | [`uint1`](uint1.md) | `1 bytes` |  |
| 33 | `0x2ED` | `UnalignedLoadStoreExceptions` | [`uint1`](uint1.md) | `1 bytes` |  |
| 34 | `0x2EE` | `Padding1` | `PdbFunctionType_6229` | `2 bytes` |  |
| 35 | `0x2F0` | `GdiTebBatch` | [`_GDI_TEB_BATCH`](_gdi_teb_batch.md) | `1256 bytes` |  |
| 36 | `0x7D8` | `RealClientId` | [`_CLIENT_ID`](_client_id.md) | `16 bytes` |  |
| 37 | `0x7E8` | `GdiCachedProcessHandle` | `PdbVoidPointer` | `8 bytes` |  |
| 38 | `0x7F0` | `GdiClientPID` | [`uint4`](uint4.md) | `4 bytes` |  |
| 39 | `0x7F4` | `GdiClientTID` | [`uint4`](uint4.md) | `4 bytes` |  |
| 40 | `0x7F8` | `GdiThreadLocalInfo` | `PdbVoidPointer` | `8 bytes` |  |
| 41 | `0x800` | `Win32ClientInfo` | `PdbFunctionType_7107` | `496 bytes` |  |
| 42 | `0x9F0` | `glDispatchTable` | `PdbFunctionType_7108` | `1864 bytes` |  |
| 43 | `0x1138` | `glReserved1` | `PdbFunctionType_7109` | `232 bytes` |  |
| 44 | `0x1220` | `glReserved2` | `PdbVoidPointer` | `8 bytes` |  |
| 45 | `0x1228` | `glSectionInfo` | `PdbVoidPointer` | `8 bytes` |  |
| 46 | `0x1230` | `glSection` | `PdbVoidPointer` | `8 bytes` |  |
| 47 | `0x1238` | `glTable` | `PdbVoidPointer` | `8 bytes` |  |
| 48 | `0x1240` | `glCurrentRC` | `PdbVoidPointer` | `8 bytes` |  |
| 49 | `0x1248` | `glContext` | `PdbVoidPointer` | `8 bytes` |  |
| 50 | `0x1250` | `LastStatusValue` | [`uint4`](uint4.md) | `4 bytes` |  |
| 51 | `0x1254` | `Padding2` | `PdbFunctionType_7055` | `4 bytes` |  |
| 52 | `0x1258` | `StaticUnicodeString` | [`_UNICODE_STRING`](_unicode_string.md) | `16 bytes` |  |
| 53 | `0x1268` | `StaticUnicodeBuffer` | `PdbFunctionType_7110` | `522 bytes` |  |
| 54 | `0x1472` | `Padding3` | `PdbFunctionType_7111` | `6 bytes` |  |
| 55 | `0x1478` | `DeallocationStack` | `PdbVoidPointer` | `8 bytes` |  |
| 56 | `0x1480` | `TlsSlots` | `PdbFunctionType_7112` | `512 bytes` |  |
| 57 | `0x1680` | `TlsLinks` | [`_LIST_ENTRY`](_list_entry.md) | `16 bytes` |  |
| 58 | `0x1690` | `Vdm` | `PdbVoidPointer` | `8 bytes` |  |
| 59 | `0x1698` | `ReservedForNtRpc` | `PdbVoidPointer` | `8 bytes` |  |
| 60 | `0x16A0` | `DbgSsReserved` | `PdbFunctionType_7082` | `16 bytes` |  |
| 61 | `0x16B0` | `HardErrorMode` | [`uint4`](uint4.md) | `4 bytes` |  |
| 62 | `0x16B4` | `Padding4` | `PdbFunctionType_7055` | `4 bytes` |  |
| 63 | `0x16B8` | `Instrumentation` | `PdbFunctionType_7113` | `88 bytes` |  |
| 64 | `0x1710` | `ActivityId` | [`_GUID`](_guid.md) | `16 bytes` |  |
| 65 | `0x1720` | `SubProcessTag` | `PdbVoidPointer` | `8 bytes` |  |
| 66 | `0x1728` | `PerflibData` | `PdbVoidPointer` | `8 bytes` |  |
| 67 | `0x1730` | `EtwTraceData` | `PdbVoidPointer` | `8 bytes` |  |
| 68 | `0x1738` | `WinSockData` | `PdbVoidPointer` | `8 bytes` |  |
| 69 | `0x1740` | `GdiBatchCount` | [`uint4`](uint4.md) | `4 bytes` |  |
| 70 | `0x1744` | `CurrentIdealProcessor` | [`_PROCESSOR_NUMBER`](_processor_number.md) | `4 bytes` |  |
| 71 | `0x1744` | `IdealProcessorValue` | [`uint4`](uint4.md) | `4 bytes` |  |
| 72 | `0x1744` | `ReservedPad0` | [`uint1`](uint1.md) | `1 bytes` |  |
| 73 | `0x1745` | `ReservedPad1` | [`uint1`](uint1.md) | `1 bytes` |  |
| 74 | `0x1746` | `ReservedPad2` | [`uint1`](uint1.md) | `1 bytes` |  |
| 75 | `0x1747` | `IdealProcessor` | [`uint1`](uint1.md) | `1 bytes` |  |
| 76 | `0x1748` | `GuaranteedStackBytes` | [`uint4`](uint4.md) | `4 bytes` |  |
| 77 | `0x174C` | `Padding5` | `PdbFunctionType_7055` | `4 bytes` |  |
| 78 | `0x1750` | `ReservedForPerf` | `PdbVoidPointer` | `8 bytes` |  |
| 79 | `0x1758` | `ReservedForOle` | `PdbVoidPointer` | `8 bytes` |  |
| 80 | `0x1760` | `WaitingOnLoaderLock` | [`uint4`](uint4.md) | `4 bytes` |  |
| 81 | `0x1764` | `Padding6` | `PdbFunctionType_7055` | `4 bytes` |  |
| 82 | `0x1768` | `SavedPriorityState` | `PdbVoidPointer` | `8 bytes` |  |
| 83 | `0x1770` | `ReservedForCodeCoverage` | [`uint8`](uint8.md) | `8 bytes` |  |
| 84 | `0x1778` | `ThreadPoolData` | `PdbVoidPointer` | `8 bytes` |  |
| 85 | `0x1780` | `TlsExpansionSlots` | `PdbFunctionType_4702` | `8 bytes` |  |
| 86 | `0x1790` | `Unused` | `PdbVoidPointer` | `8 bytes` |  |
| 87 | `0x1798` | `MuiGeneration` | [`uint4`](uint4.md) | `4 bytes` |  |
| 88 | `0x179C` | `IsImpersonating` | [`uint4`](uint4.md) | `4 bytes` |  |
| 89 | `0x17A0` | `NlsCache` | `PdbVoidPointer` | `8 bytes` |  |
| 90 | `0x17A8` | `pShimData` | `PdbVoidPointer` | `8 bytes` |  |
| 91 | `0x17B0` | `HeapData` | [`uint4`](uint4.md) | `4 bytes` |  |
| 92 | `0x17B4` | `Padding7` | `PdbFunctionType_7055` | `4 bytes` |  |
| 93 | `0x17B8` | `CurrentTransactionHandle` | `PdbVoidPointer` | `8 bytes` |  |
| 94 | `0x17C0` | `ActiveFrame` | `PdbFunctionType_7118` | `8 bytes` |  |
| 95 | `0x17C8` | `FlsData` | `PdbVoidPointer` | `8 bytes` |  |
| 96 | `0x17D0` | `PreferredLanguages` | `PdbVoidPointer` | `8 bytes` |  |
| 97 | `0x17D8` | `UserPrefLanguages` | `PdbVoidPointer` | `8 bytes` |  |
| 98 | `0x17E0` | `MergedPrefLanguages` | `PdbVoidPointer` | `8 bytes` |  |
| 99 | `0x17E8` | `MuiImpersonation` | [`uint4`](uint4.md) | `4 bytes` |  |
| 100 | `0x17EC` | `CrossTebFlags` | [`uint2`](uint2.md) | `2 bytes` |  |
| 101 | `0x17EC` | `SpareCrossTebBits` | [`uint2`](uint2.md) | `2 bytes, bits 0..15` |  |
| 102 | `0x17EE` | `ClonedThread` | [`uint2`](uint2.md) | `2 bytes, bits 6..6` |  |
| 103 | `0x17EE` | `DisableUserStackWalk` | [`uint2`](uint2.md) | `2 bytes, bits 8..8` |  |
| 104 | `0x17EE` | `HasFiberData` | [`uint2`](uint2.md) | `2 bytes, bits 2..2` |  |
| 105 | `0x17EE` | `InDebugPrint` | [`uint2`](uint2.md) | `2 bytes, bits 1..1` |  |
| 106 | `0x17EE` | `InitialThread` | [`uint2`](uint2.md) | `2 bytes, bits 10..10` |  |
| 107 | `0x17EE` | `LoadOwner` | [`uint2`](uint2.md) | `2 bytes, bits 12..12` |  |
| 108 | `0x17EE` | `LoaderWorker` | [`uint2`](uint2.md) | `2 bytes, bits 13..13` |  |
| 109 | `0x17EE` | `RanProcessInit` | [`uint2`](uint2.md) | `2 bytes, bits 5..5` |  |
| 110 | `0x17EE` | `RtlExceptionAttached` | [`uint2`](uint2.md) | `2 bytes, bits 9..9` |  |
| 111 | `0x17EE` | `SafeThunkCall` | [`uint2`](uint2.md) | `2 bytes, bits 0..0` |  |
| 112 | `0x17EE` | `SameTebFlags` | [`uint2`](uint2.md) | `2 bytes` |  |
| 113 | `0x17EE` | `SessionAware` | [`uint2`](uint2.md) | `2 bytes, bits 11..11` |  |
| 114 | `0x17EE` | `SkipFileAPIBrokering` | [`uint2`](uint2.md) | `2 bytes, bits 15..15` |  |
| 115 | `0x17EE` | `SkipLoaderInit` | [`uint2`](uint2.md) | `2 bytes, bits 14..14` |  |
| 116 | `0x17EE` | `SkipThreadAttach` | [`uint2`](uint2.md) | `2 bytes, bits 3..3` |  |
| 117 | `0x17EE` | `SuppressDebugMsg` | [`uint2`](uint2.md) | `2 bytes, bits 7..7` |  |
| 118 | `0x17EE` | `WerInShipAssertCode` | [`uint2`](uint2.md) | `2 bytes, bits 4..4` |  |
| 119 | `0x17F0` | `TxnScopeEnterCallback` | `PdbVoidPointer` | `8 bytes` |  |
| 120 | `0x17F8` | `TxnScopeExitCallback` | `PdbVoidPointer` | `8 bytes` |  |
| 121 | `0x1800` | `TxnScopeContext` | `PdbVoidPointer` | `8 bytes` |  |
| 122 | `0x1808` | `LockCount` | [`uint4`](uint4.md) | `4 bytes` |  |
| 123 | `0x180C` | `WowTebOffset` | [`int4`](int4.md) | `4 bytes` |  |
| 124 | `0x1810` | `ResourceRetValue` | `PdbVoidPointer` | `8 bytes` |  |
| 125 | `0x1818` | `ReservedForWdf` | `PdbVoidPointer` | `8 bytes` |  |
| 126 | `0x1820` | `ReservedForCrt` | [`uint8`](uint8.md) | `8 bytes` |  |
| 127 | `0x1828` | `EffectiveContainerId` | [`_GUID`](_guid.md) | `16 bytes` |  |
| 128 | `0x1838` | `LastSleepCounter` | [`uint8`](uint8.md) | `8 bytes` |  |
| 129 | `0x1840` | `SpinCallCount` | [`uint4`](uint4.md) | `4 bytes` |  |
| 130 | `0x1844` | `Padding8` | `PdbFunctionType_7055` | `4 bytes` |  |
| 131 | `0x1848` | `ExtendedFeatureDisableMask` | [`uint8`](uint8.md) | `8 bytes` |  |
| 132 | `0x1850` | `SchedulerSharedDataSlot` | `PdbVoidPointer` | `8 bytes` |  |
| 133 | `0x1858` | `HeapWalkContext` | `PdbVoidPointer` | `8 bytes` |  |
| 134 | `0x1860` | `PrimaryGroupAffinity` | [`_GROUP_AFFINITY`](_group_affinity.md) | `16 bytes` |  |
| 135 | `0x1870` | `Rcu` | `PdbFunctionType_7073` | `8 bytes` |  |

## Generated C++

```cpp
// Generated by ReCode C++23 type projection.
#pragma once

#include <cstddef>
#include <cstdint>
// Define RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT to enable recovered ABI layout assertions.
struct _ACTIVATION_CONTEXT_STACK;
struct _CLIENT_ID;
struct _GDI_TEB_BATCH;
struct _GROUP_AFFINITY;
struct _GUID;
struct _LIST_ENTRY;
struct _NT_TIB;
struct _PEB;
struct _PROCESSOR_NUMBER;
struct _TEB;
struct _TEB_ACTIVE_FRAME;
struct _UNICODE_STRING;

#include "types/pdb/_ACTIVATION_CONTEXT_STACK_4d34af5be848.h"
#include "types/pdb/_CLIENT_ID_e17bcea6e257.h"
#include "types/pdb/_GDI_TEB_BATCH_0899ce9ed0c1.h"
#include "types/pdb/_GROUP_AFFINITY_9b0379b6d34a.h"
#include "types/pdb/_GUID_a1a02711df3e.h"
#include "types/pdb/_LIST_ENTRY_9ca12a713b00.h"
#include "types/pdb/_NT_TIB_8b4720aad92a.h"
#include "types/pdb/_PROCESSOR_NUMBER_32098c0932bd.h"
#include "types/pdb/_UNICODE_STRING_00d4a26aff45.h"
#include "types/primitives.h"

// <recode-type id="type.pdb.named.82d454d76cb9ae3fafd398cd4a0bef4c9704e51a58b74f048654bff4e6ca809c">
#ifndef RECODE_TYPE_DECL_e9123531b5402222
#define RECODE_TYPE_DECL_e9123531b5402222
#pragma pack(push, 1)
struct alignas(8) _TEB {
    _NT_TIB NtTib; // offset 0 | No comment
    void_t *EnvironmentPointer; // offset 56 | No comment
    _CLIENT_ID ClientId; // offset 64 | No comment
    void_t *ActiveRpcHandle; // offset 80 | No comment
    void_t *ThreadLocalStoragePointer; // offset 88 | No comment
    _PEB *ProcessEnvironmentBlock; // offset 96 | No comment
    uint4 LastErrorValue; // offset 104 | No comment
    uint4 CountOfOwnedCriticalSections; // offset 108 | No comment
    void_t *CsrClientThread; // offset 112 | No comment
    void_t *Win32ThreadInfo; // offset 120 | No comment
    uint4 User32Reserved[26]; // offset 128 | No comment
    uint4 UserReserved[5]; // offset 232 | No comment
    ::std::uint8_t recode_padding_0[4]; // layout gap (synthetic)
    void_t *WOW32Reserved; // offset 256 | No comment
    uint4 CurrentLocale; // offset 264 | No comment
    uint4 FpSoftwareStatusRegister; // offset 268 | No comment
    void_t *ReservedForDebuggerInstrumentation[16]; // offset 272 | No comment
    void_t *SystemReserved1[25]; // offset 400 | No comment
    void_t *HeapFlsData; // offset 600 | No comment
    uint8 RngState[4]; // offset 608 | No comment
    int1 PlaceholderCompatibilityMode; // offset 640 | No comment
    uint1 PlaceholderHydrationAlwaysExplicit; // offset 641 | No comment
    int1 PlaceholderReserved[10]; // offset 642 | No comment
    uint4 ProxiedProcessId; // offset 652 | No comment
    _ACTIVATION_CONTEXT_STACK _ActivationStack; // offset 656 | No comment
    uint1 WorkingOnBehalfTicket[8]; // offset 696 | No comment
    int4 ExceptionCode; // offset 704 | No comment
    uint1 Padding0[4]; // offset 708 | No comment
    _ACTIVATION_CONTEXT_STACK *ActivationContextStackPointer; // offset 712 | No comment
    uint8 InstrumentationCallbackSp; // offset 720 | No comment
    uint8 InstrumentationCallbackPreviousPc; // offset 728 | No comment
    uint8 InstrumentationCallbackPreviousSp; // offset 736 | No comment
    uint4 TxFsContext; // offset 744 | No comment
    uint1 InstrumentationCallbackDisabled; // offset 748 | No comment
    uint1 UnalignedLoadStoreExceptions; // offset 749 | No comment
    uint1 Padding1[2]; // offset 750 | No comment
    _GDI_TEB_BATCH GdiTebBatch; // offset 752 | No comment
    _CLIENT_ID RealClientId; // offset 2008 | No comment
    void_t *GdiCachedProcessHandle; // offset 2024 | No comment
    uint4 GdiClientPID; // offset 2032 | No comment
    uint4 GdiClientTID; // offset 2036 | No comment
    void_t *GdiThreadLocalInfo; // offset 2040 | No comment
    uint8 Win32ClientInfo[62]; // offset 2048 | No comment
    void_t *glDispatchTable[233]; // offset 2544 | No comment
    uint8 glReserved1[29]; // offset 4408 | No comment
    void_t *glReserved2; // offset 4640 | No comment
    void_t *glSectionInfo; // offset 4648 | No comment
    void_t *glSection; // offset 4656 | No comment
    void_t *glTable; // offset 4664 | No comment
    void_t *glCurrentRC; // offset 4672 | No comment
    void_t *glContext; // offset 4680 | No comment
    uint4 LastStatusValue; // offset 4688 | No comment
    uint1 Padding2[4]; // offset 4692 | No comment
    _UNICODE_STRING StaticUnicodeString; // offset 4696 | No comment
    wchar_t StaticUnicodeBuffer[261]; // offset 4712 | No comment
    uint1 Padding3[6]; // offset 5234 | No comment
    void_t *DeallocationStack; // offset 5240 | No comment
    void_t *TlsSlots[64]; // offset 5248 | No comment
    _LIST_ENTRY TlsLinks; // offset 5760 | No comment
    void_t *Vdm; // offset 5776 | No comment
    void_t *ReservedForNtRpc; // offset 5784 | No comment
    void_t *DbgSsReserved[2]; // offset 5792 | No comment
    uint4 HardErrorMode; // offset 5808 | No comment
    uint1 Padding4[4]; // offset 5812 | No comment
    void_t *Instrumentation[11]; // offset 5816 | No comment
    _GUID ActivityId; // offset 5904 | No comment
    void_t *SubProcessTag; // offset 5920 | No comment
    void_t *PerflibData; // offset 5928 | No comment
    void_t *EtwTraceData; // offset 5936 | No comment
    void_t *WinSockData; // offset 5944 | No comment
    uint4 GdiBatchCount; // offset 5952 | No comment
    union {
        struct {
            _PROCESSOR_NUMBER CurrentIdealProcessor; // offset 5956 | No comment
        };
        struct {
            uint4 IdealProcessorValue; // offset 5956 | No comment
        };
        struct {
            uint1 ReservedPad0; // offset 5956 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_1[1];
            uint1 ReservedPad1; // offset 5957 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_2[2];
            uint1 ReservedPad2; // offset 5958 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_3[3];
            uint1 IdealProcessor; // offset 5959 | No comment
        };
    };
    uint4 GuaranteedStackBytes; // offset 5960 | No comment
    uint1 Padding5[4]; // offset 5964 | No comment
    void_t *ReservedForPerf; // offset 5968 | No comment
    void_t *ReservedForOle; // offset 5976 | No comment
    uint4 WaitingOnLoaderLock; // offset 5984 | No comment
    uint1 Padding6[4]; // offset 5988 | No comment
    void_t *SavedPriorityState; // offset 5992 | No comment
    uint8 ReservedForCodeCoverage; // offset 6000 | No comment
    void_t *ThreadPoolData; // offset 6008 | No comment
    void_t **TlsExpansionSlots; // offset 6016 | No comment
    ::std::uint8_t recode_padding_4[8]; // layout gap (synthetic)
    void_t *Unused; // offset 6032 | No comment
    uint4 MuiGeneration; // offset 6040 | No comment
    uint4 IsImpersonating; // offset 6044 | No comment
    void_t *NlsCache; // offset 6048 | No comment
    void_t *pShimData; // offset 6056 | No comment
    uint4 HeapData; // offset 6064 | No comment
    uint1 Padding7[4]; // offset 6068 | No comment
    void_t *CurrentTransactionHandle; // offset 6072 | No comment
    _TEB_ACTIVE_FRAME *ActiveFrame; // offset 6080 | No comment
    void_t *FlsData; // offset 6088 | No comment
    void_t *PreferredLanguages; // offset 6096 | No comment
    void_t *UserPrefLanguages; // offset 6104 | No comment
    void_t *MergedPrefLanguages; // offset 6112 | No comment
    uint4 MuiImpersonation; // offset 6120 | No comment
    union {
        struct {
            union {
                struct {
                    ::std::uint16_t SpareCrossTebBits : 16; // offset 6124 | bit offset 0 | No comment
                };
                ::std::uint8_t recode_padding_5[2];
            };
        };
        struct {
            uint2 CrossTebFlags; // offset 6124 | No comment
        };
    };
    union {
        struct {
            union {
                struct {
                    ::std::uint16_t SafeThunkCall : 1; // offset 6126 | bit offset 0 | No comment
                    ::std::uint16_t InDebugPrint : 1; // offset 6126 | bit offset 1 | No comment
                    ::std::uint16_t HasFiberData : 1; // offset 6126 | bit offset 2 | No comment
                    ::std::uint16_t SkipThreadAttach : 1; // offset 6126 | bit offset 3 | No comment
                    ::std::uint16_t WerInShipAssertCode : 1; // offset 6126 | bit offset 4 | No comment
                    ::std::uint16_t RanProcessInit : 1; // offset 6126 | bit offset 5 | No comment
                    ::std::uint16_t ClonedThread : 1; // offset 6126 | bit offset 6 | No comment
                    ::std::uint16_t SuppressDebugMsg : 1; // offset 6126 | bit offset 7 | No comment
                    ::std::uint16_t DisableUserStackWalk : 1; // offset 6126 | bit offset 8 | No comment
                    ::std::uint16_t RtlExceptionAttached : 1; // offset 6126 | bit offset 9 | No comment
                    ::std::uint16_t InitialThread : 1; // offset 6126 | bit offset 10 | No comment
                    ::std::uint16_t SessionAware : 1; // offset 6126 | bit offset 11 | No comment
                    ::std::uint16_t LoadOwner : 1; // offset 6126 | bit offset 12 | No comment
                    ::std::uint16_t LoaderWorker : 1; // offset 6126 | bit offset 13 | No comment
                    ::std::uint16_t SkipLoaderInit : 1; // offset 6126 | bit offset 14 | No comment
                    ::std::uint16_t SkipFileAPIBrokering : 1; // offset 6126 | bit offset 15 | No comment
                };
                ::std::uint8_t recode_padding_6[2];
            };
        };
        struct {
            uint2 SameTebFlags; // offset 6126 | No comment
        };
    };
    void_t *TxnScopeEnterCallback; // offset 6128 | No comment
    void_t *TxnScopeExitCallback; // offset 6136 | No comment
    void_t *TxnScopeContext; // offset 6144 | No comment
    uint4 LockCount; // offset 6152 | No comment
    int4 WowTebOffset; // offset 6156 | No comment
    void_t *ResourceRetValue; // offset 6160 | No comment
    void_t *ReservedForWdf; // offset 6168 | No comment
    uint8 ReservedForCrt; // offset 6176 | No comment
    _GUID EffectiveContainerId; // offset 6184 | No comment
    uint8 LastSleepCounter; // offset 6200 | No comment
    uint4 SpinCallCount; // offset 6208 | No comment
    uint1 Padding8[4]; // offset 6212 | No comment
    uint8 ExtendedFeatureDisableMask; // offset 6216 | No comment
    void_t *SchedulerSharedDataSlot; // offset 6224 | No comment
    void_t *HeapWalkContext; // offset 6232 | No comment
    _GROUP_AFFINITY PrimaryGroupAffinity; // offset 6240 | No comment
    uint4 Rcu[2]; // offset 6256 | No comment
};
#pragma pack(pop)
#ifdef RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT
static_assert(sizeof(_TEB) == 6264, "ReCode type size mismatch: _TEB");
static_assert(alignof(_TEB) == 8, "ReCode type alignment mismatch: _TEB");
static_assert(offsetof(_TEB, NtTib) == 0, "ReCode field offset mismatch: NtTib");
static_assert(offsetof(_TEB, EnvironmentPointer) == 56, "ReCode field offset mismatch: EnvironmentPointer");
static_assert(offsetof(_TEB, ClientId) == 64, "ReCode field offset mismatch: ClientId");
static_assert(offsetof(_TEB, ActiveRpcHandle) == 80, "ReCode field offset mismatch: ActiveRpcHandle");
static_assert(offsetof(_TEB, ThreadLocalStoragePointer) == 88, "ReCode field offset mismatch: ThreadLocalStoragePointer");
static_assert(offsetof(_TEB, ProcessEnvironmentBlock) == 96, "ReCode field offset mismatch: ProcessEnvironmentBlock");
static_assert(offsetof(_TEB, LastErrorValue) == 104, "ReCode field offset mismatch: LastErrorValue");
static_assert(offsetof(_TEB, CountOfOwnedCriticalSections) == 108, "ReCode field offset mismatch: CountOfOwnedCriticalSections");
static_assert(offsetof(_TEB, CsrClientThread) == 112, "ReCode field offset mismatch: CsrClientThread");
static_assert(offsetof(_TEB, Win32ThreadInfo) == 120, "ReCode field offset mismatch: Win32ThreadInfo");
static_assert(offsetof(_TEB, User32Reserved) == 128, "ReCode field offset mismatch: User32Reserved");
static_assert(offsetof(_TEB, UserReserved) == 232, "ReCode field offset mismatch: UserReserved");
static_assert(offsetof(_TEB, WOW32Reserved) == 256, "ReCode field offset mismatch: WOW32Reserved");
static_assert(offsetof(_TEB, CurrentLocale) == 264, "ReCode field offset mismatch: CurrentLocale");
static_assert(offsetof(_TEB, FpSoftwareStatusRegister) == 268, "ReCode field offset mismatch: FpSoftwareStatusRegister");
static_assert(offsetof(_TEB, ReservedForDebuggerInstrumentation) == 272, "ReCode field offset mismatch: ReservedForDebuggerInstrumentation");
static_assert(offsetof(_TEB, SystemReserved1) == 400, "ReCode field offset mismatch: SystemReserved1");
static_assert(offsetof(_TEB, HeapFlsData) == 600, "ReCode field offset mismatch: HeapFlsData");
static_assert(offsetof(_TEB, RngState) == 608, "ReCode field offset mismatch: RngState");
static_assert(offsetof(_TEB, PlaceholderCompatibilityMode) == 640, "ReCode field offset mismatch: PlaceholderCompatibilityMode");
static_assert(offsetof(_TEB, PlaceholderHydrationAlwaysExplicit) == 641, "ReCode field offset mismatch: PlaceholderHydrationAlwaysExplicit");
static_assert(offsetof(_TEB, PlaceholderReserved) == 642, "ReCode field offset mismatch: PlaceholderReserved");
static_assert(offsetof(_TEB, ProxiedProcessId) == 652, "ReCode field offset mismatch: ProxiedProcessId");
static_assert(offsetof(_TEB, _ActivationStack) == 656, "ReCode field offset mismatch: _ActivationStack");
static_assert(offsetof(_TEB, WorkingOnBehalfTicket) == 696, "ReCode field offset mismatch: WorkingOnBehalfTicket");
static_assert(offsetof(_TEB, ExceptionCode) == 704, "ReCode field offset mismatch: ExceptionCode");
static_assert(offsetof(_TEB, Padding0) == 708, "ReCode field offset mismatch: Padding0");
static_assert(offsetof(_TEB, ActivationContextStackPointer) == 712, "ReCode field offset mismatch: ActivationContextStackPointer");
static_assert(offsetof(_TEB, InstrumentationCallbackSp) == 720, "ReCode field offset mismatch: InstrumentationCallbackSp");
static_assert(offsetof(_TEB, InstrumentationCallbackPreviousPc) == 728, "ReCode field offset mismatch: InstrumentationCallbackPreviousPc");
static_assert(offsetof(_TEB, InstrumentationCallbackPreviousSp) == 736, "ReCode field offset mismatch: InstrumentationCallbackPreviousSp");
static_assert(offsetof(_TEB, TxFsContext) == 744, "ReCode field offset mismatch: TxFsContext");
static_assert(offsetof(_TEB, InstrumentationCallbackDisabled) == 748, "ReCode field offset mismatch: InstrumentationCallbackDisabled");
static_assert(offsetof(_TEB, UnalignedLoadStoreExceptions) == 749, "ReCode field offset mismatch: UnalignedLoadStoreExceptions");
static_assert(offsetof(_TEB, Padding1) == 750, "ReCode field offset mismatch: Padding1");
static_assert(offsetof(_TEB, GdiTebBatch) == 752, "ReCode field offset mismatch: GdiTebBatch");
static_assert(offsetof(_TEB, RealClientId) == 2008, "ReCode field offset mismatch: RealClientId");
static_assert(offsetof(_TEB, GdiCachedProcessHandle) == 2024, "ReCode field offset mismatch: GdiCachedProcessHandle");
static_assert(offsetof(_TEB, GdiClientPID) == 2032, "ReCode field offset mismatch: GdiClientPID");
static_assert(offsetof(_TEB, GdiClientTID) == 2036, "ReCode field offset mismatch: GdiClientTID");
static_assert(offsetof(_TEB, GdiThreadLocalInfo) == 2040, "ReCode field offset mismatch: GdiThreadLocalInfo");
static_assert(offsetof(_TEB, Win32ClientInfo) == 2048, "ReCode field offset mismatch: Win32ClientInfo");
static_assert(offsetof(_TEB, glDispatchTable) == 2544, "ReCode field offset mismatch: glDispatchTable");
static_assert(offsetof(_TEB, glReserved1) == 4408, "ReCode field offset mismatch: glReserved1");
static_assert(offsetof(_TEB, glReserved2) == 4640, "ReCode field offset mismatch: glReserved2");
static_assert(offsetof(_TEB, glSectionInfo) == 4648, "ReCode field offset mismatch: glSectionInfo");
static_assert(offsetof(_TEB, glSection) == 4656, "ReCode field offset mismatch: glSection");
static_assert(offsetof(_TEB, glTable) == 4664, "ReCode field offset mismatch: glTable");
static_assert(offsetof(_TEB, glCurrentRC) == 4672, "ReCode field offset mismatch: glCurrentRC");
static_assert(offsetof(_TEB, glContext) == 4680, "ReCode field offset mismatch: glContext");
static_assert(offsetof(_TEB, LastStatusValue) == 4688, "ReCode field offset mismatch: LastStatusValue");
static_assert(offsetof(_TEB, Padding2) == 4692, "ReCode field offset mismatch: Padding2");
static_assert(offsetof(_TEB, StaticUnicodeString) == 4696, "ReCode field offset mismatch: StaticUnicodeString");
static_assert(offsetof(_TEB, StaticUnicodeBuffer) == 4712, "ReCode field offset mismatch: StaticUnicodeBuffer");
static_assert(offsetof(_TEB, Padding3) == 5234, "ReCode field offset mismatch: Padding3");
static_assert(offsetof(_TEB, DeallocationStack) == 5240, "ReCode field offset mismatch: DeallocationStack");
static_assert(offsetof(_TEB, TlsSlots) == 5248, "ReCode field offset mismatch: TlsSlots");
static_assert(offsetof(_TEB, TlsLinks) == 5760, "ReCode field offset mismatch: TlsLinks");
static_assert(offsetof(_TEB, Vdm) == 5776, "ReCode field offset mismatch: Vdm");
static_assert(offsetof(_TEB, ReservedForNtRpc) == 5784, "ReCode field offset mismatch: ReservedForNtRpc");
static_assert(offsetof(_TEB, DbgSsReserved) == 5792, "ReCode field offset mismatch: DbgSsReserved");
static_assert(offsetof(_TEB, HardErrorMode) == 5808, "ReCode field offset mismatch: HardErrorMode");
static_assert(offsetof(_TEB, Padding4) == 5812, "ReCode field offset mismatch: Padding4");
static_assert(offsetof(_TEB, Instrumentation) == 5816, "ReCode field offset mismatch: Instrumentation");
static_assert(offsetof(_TEB, ActivityId) == 5904, "ReCode field offset mismatch: ActivityId");
static_assert(offsetof(_TEB, SubProcessTag) == 5920, "ReCode field offset mismatch: SubProcessTag");
static_assert(offsetof(_TEB, PerflibData) == 5928, "ReCode field offset mismatch: PerflibData");
static_assert(offsetof(_TEB, EtwTraceData) == 5936, "ReCode field offset mismatch: EtwTraceData");
static_assert(offsetof(_TEB, WinSockData) == 5944, "ReCode field offset mismatch: WinSockData");
static_assert(offsetof(_TEB, GdiBatchCount) == 5952, "ReCode field offset mismatch: GdiBatchCount");
static_assert(offsetof(_TEB, CurrentIdealProcessor) == 5956, "ReCode field offset mismatch: CurrentIdealProcessor");
static_assert(offsetof(_TEB, IdealProcessorValue) == 5956, "ReCode field offset mismatch: IdealProcessorValue");
static_assert(offsetof(_TEB, ReservedPad0) == 5956, "ReCode field offset mismatch: ReservedPad0");
static_assert(offsetof(_TEB, ReservedPad1) == 5957, "ReCode field offset mismatch: ReservedPad1");
static_assert(offsetof(_TEB, ReservedPad2) == 5958, "ReCode field offset mismatch: ReservedPad2");
static_assert(offsetof(_TEB, IdealProcessor) == 5959, "ReCode field offset mismatch: IdealProcessor");
static_assert(offsetof(_TEB, GuaranteedStackBytes) == 5960, "ReCode field offset mismatch: GuaranteedStackBytes");
static_assert(offsetof(_TEB, Padding5) == 5964, "ReCode field offset mismatch: Padding5");
static_assert(offsetof(_TEB, ReservedForPerf) == 5968, "ReCode field offset mismatch: ReservedForPerf");
static_assert(offsetof(_TEB, ReservedForOle) == 5976, "ReCode field offset mismatch: ReservedForOle");
static_assert(offsetof(_TEB, WaitingOnLoaderLock) == 5984, "ReCode field offset mismatch: WaitingOnLoaderLock");
static_assert(offsetof(_TEB, Padding6) == 5988, "ReCode field offset mismatch: Padding6");
static_assert(offsetof(_TEB, SavedPriorityState) == 5992, "ReCode field offset mismatch: SavedPriorityState");
static_assert(offsetof(_TEB, ReservedForCodeCoverage) == 6000, "ReCode field offset mismatch: ReservedForCodeCoverage");
static_assert(offsetof(_TEB, ThreadPoolData) == 6008, "ReCode field offset mismatch: ThreadPoolData");
static_assert(offsetof(_TEB, TlsExpansionSlots) == 6016, "ReCode field offset mismatch: TlsExpansionSlots");
static_assert(offsetof(_TEB, Unused) == 6032, "ReCode field offset mismatch: Unused");
static_assert(offsetof(_TEB, MuiGeneration) == 6040, "ReCode field offset mismatch: MuiGeneration");
static_assert(offsetof(_TEB, IsImpersonating) == 6044, "ReCode field offset mismatch: IsImpersonating");
static_assert(offsetof(_TEB, NlsCache) == 6048, "ReCode field offset mismatch: NlsCache");
static_assert(offsetof(_TEB, pShimData) == 6056, "ReCode field offset mismatch: pShimData");
static_assert(offsetof(_TEB, HeapData) == 6064, "ReCode field offset mismatch: HeapData");
static_assert(offsetof(_TEB, Padding7) == 6068, "ReCode field offset mismatch: Padding7");
static_assert(offsetof(_TEB, CurrentTransactionHandle) == 6072, "ReCode field offset mismatch: CurrentTransactionHandle");
static_assert(offsetof(_TEB, ActiveFrame) == 6080, "ReCode field offset mismatch: ActiveFrame");
static_assert(offsetof(_TEB, FlsData) == 6088, "ReCode field offset mismatch: FlsData");
static_assert(offsetof(_TEB, PreferredLanguages) == 6096, "ReCode field offset mismatch: PreferredLanguages");
static_assert(offsetof(_TEB, UserPrefLanguages) == 6104, "ReCode field offset mismatch: UserPrefLanguages");
static_assert(offsetof(_TEB, MergedPrefLanguages) == 6112, "ReCode field offset mismatch: MergedPrefLanguages");
static_assert(offsetof(_TEB, MuiImpersonation) == 6120, "ReCode field offset mismatch: MuiImpersonation");
static_assert(offsetof(_TEB, CrossTebFlags) == 6124, "ReCode field offset mismatch: CrossTebFlags");
static_assert(offsetof(_TEB, SameTebFlags) == 6126, "ReCode field offset mismatch: SameTebFlags");
static_assert(offsetof(_TEB, TxnScopeEnterCallback) == 6128, "ReCode field offset mismatch: TxnScopeEnterCallback");
static_assert(offsetof(_TEB, TxnScopeExitCallback) == 6136, "ReCode field offset mismatch: TxnScopeExitCallback");
static_assert(offsetof(_TEB, TxnScopeContext) == 6144, "ReCode field offset mismatch: TxnScopeContext");
static_assert(offsetof(_TEB, LockCount) == 6152, "ReCode field offset mismatch: LockCount");
static_assert(offsetof(_TEB, WowTebOffset) == 6156, "ReCode field offset mismatch: WowTebOffset");
static_assert(offsetof(_TEB, ResourceRetValue) == 6160, "ReCode field offset mismatch: ResourceRetValue");
static_assert(offsetof(_TEB, ReservedForWdf) == 6168, "ReCode field offset mismatch: ReservedForWdf");
static_assert(offsetof(_TEB, ReservedForCrt) == 6176, "ReCode field offset mismatch: ReservedForCrt");
static_assert(offsetof(_TEB, EffectiveContainerId) == 6184, "ReCode field offset mismatch: EffectiveContainerId");
static_assert(offsetof(_TEB, LastSleepCounter) == 6200, "ReCode field offset mismatch: LastSleepCounter");
static_assert(offsetof(_TEB, SpinCallCount) == 6208, "ReCode field offset mismatch: SpinCallCount");
static_assert(offsetof(_TEB, Padding8) == 6212, "ReCode field offset mismatch: Padding8");
static_assert(offsetof(_TEB, ExtendedFeatureDisableMask) == 6216, "ReCode field offset mismatch: ExtendedFeatureDisableMask");
static_assert(offsetof(_TEB, SchedulerSharedDataSlot) == 6224, "ReCode field offset mismatch: SchedulerSharedDataSlot");
static_assert(offsetof(_TEB, HeapWalkContext) == 6232, "ReCode field offset mismatch: HeapWalkContext");
static_assert(offsetof(_TEB, PrimaryGroupAffinity) == 6240, "ReCode field offset mismatch: PrimaryGroupAffinity");
static_assert(offsetof(_TEB, Rcu) == 6256, "ReCode field offset mismatch: Rcu");
#endif // RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT
// </recode-type>

#endif // RECODE_TYPE_DECL_e9123531b5402222


```
