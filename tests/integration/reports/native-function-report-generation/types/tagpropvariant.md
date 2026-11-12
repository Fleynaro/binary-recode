# Type `tagPROPVARIANT`

## Type information

- **Identity:** `type.pdb.named.bf9c49bcca3aff0318f072c3f146a3834e4530baf4560ba4b79a7ab52146c2a5`
- **Name:** `tagPROPVARIANT`
- **Namespace:** `Global`
- **Kind:** `structure`
- **Path:** `PDB`
- **Size:** `24 bytes`
- **Alignment:** `8 bytes`
- **Signed:** `false`
- **Source archive:** `PDB Universal`

## Fields

| Ordinal | Offset | Field | Type | Storage | Comment |
| ---: | ---: | --- | --- | ---: | --- |
| 0 | `0x0` | `decVal` | [`tagDEC`](tagdec.md) | `16 bytes` |  |
| 1 | `0x0` | `vt` | [`uint2`](uint2.md) | `2 bytes` |  |
| 2 | `0x2` | `wReserved1` | [`uint2`](uint2.md) | `2 bytes` |  |
| 3 | `0x4` | `wReserved2` | [`uint2`](uint2.md) | `2 bytes` |  |
| 4 | `0x6` | `wReserved3` | [`uint2`](uint2.md) | `2 bytes` |  |
| 5 | `0x8` | `__OBSOLETE__VARIANT_BOOL` | [`int2`](int2.md) | `2 bytes` |  |
| 6 | `0x8` | `bVal` | [`uint1`](uint1.md) | `1 bytes` |  |
| 7 | `0x8` | `blob` | [`tagBLOB`](tagblob.md) | `16 bytes` |  |
| 8 | `0x8` | `boolVal` | [`int2`](int2.md) | `2 bytes` |  |
| 9 | `0x8` | `bstrVal` | `PdbSimplePointer_10` | `8 bytes` |  |
| 10 | `0x8` | `bstrblobVal` | [`tagBSTRBLOB`](tagbstrblob.md) | `16 bytes` |  |
| 11 | `0x8` | `cVal` | [`int1`](int1.md) | `1 bytes` |  |
| 12 | `0x8` | `cabool` | [`tagCABOOL`](tagcabool.md) | `16 bytes` |  |
| 13 | `0x8` | `cabstr` | [`tagCABSTR`](tagcabstr.md) | `16 bytes` |  |
| 14 | `0x8` | `cabstrblob` | [`tagCABSTRBLOB`](tagcabstrblob.md) | `16 bytes` |  |
| 15 | `0x8` | `cac` | [`tagCAC`](tagcac.md) | `16 bytes` |  |
| 16 | `0x8` | `caclipdata` | [`tagCACLIPDATA`](tagcaclipdata.md) | `16 bytes` |  |
| 17 | `0x8` | `cacy` | [`tagCACY`](tagcacy.md) | `16 bytes` |  |
| 18 | `0x8` | `cadate` | [`tagCADATE`](tagcadate.md) | `16 bytes` |  |
| 19 | `0x8` | `cadbl` | [`tagCADBL`](tagcadbl.md) | `16 bytes` |  |
| 20 | `0x8` | `cafiletime` | [`tagCAFILETIME`](tagcafiletime.md) | `16 bytes` |  |
| 21 | `0x8` | `caflt` | [`tagCAFLT`](tagcaflt.md) | `16 bytes` |  |
| 22 | `0x8` | `cah` | [`tagCAH`](tagcah.md) | `16 bytes` |  |
| 23 | `0x8` | `cai` | [`tagCAI`](tagcai.md) | `16 bytes` |  |
| 24 | `0x8` | `cal` | [`tagCAL`](tagcal.md) | `16 bytes` |  |
| 25 | `0x8` | `calpstr` | [`tagCALPSTR`](tagcalpstr.md) | `16 bytes` |  |
| 26 | `0x8` | `calpwstr` | [`tagCALPWSTR`](tagcalpwstr.md) | `16 bytes` |  |
| 27 | `0x8` | `capropvar` | [`tagCAPROPVARIANT`](tagcapropvariant.md) | `16 bytes` |  |
| 28 | `0x8` | `cascode` | [`tagCASCODE`](tagcascode.md) | `16 bytes` |  |
| 29 | `0x8` | `caub` | [`tagCAUB`](tagcaub.md) | `16 bytes` |  |
| 30 | `0x8` | `cauh` | [`tagCAUH`](tagcauh.md) | `16 bytes` |  |
| 31 | `0x8` | `caui` | [`tagCAUI`](tagcaui.md) | `16 bytes` |  |
| 32 | `0x8` | `caul` | [`tagCAUL`](tagcaul.md) | `16 bytes` |  |
| 33 | `0x8` | `cauuid` | [`tagCACLSID`](tagcaclsid.md) | `16 bytes` |  |
| 34 | `0x8` | `cyVal` | [`tagCY`](tagcy.md) | `8 bytes` |  |
| 35 | `0x8` | `date` | [`double`](double.md) | `8 bytes` |  |
| 36 | `0x8` | `dblVal` | [`double`](double.md) | `8 bytes` |  |
| 37 | `0x8` | `filetime` | [`_FILETIME`](_filetime.md) | `8 bytes` |  |
| 38 | `0x8` | `fltVal` | [`float`](float.md) | `4 bytes` |  |
| 39 | `0x8` | `hVal` | [`_LARGE_INTEGER`](_large_integer.md) | `8 bytes` |  |
| 40 | `0x8` | `iVal` | [`int2`](int2.md) | `2 bytes` |  |
| 41 | `0x8` | `intVal` | [`int4`](int4.md) | `4 bytes` |  |
| 42 | `0x8` | `lVal` | [`int4`](int4.md) | `4 bytes` |  |
| 43 | `0x8` | `pStorage` | `PdbFunctionType_9067` | `8 bytes` |  |
| 44 | `0x8` | `pStream` | `PdbFunctionType_8717` | `8 bytes` |  |
| 45 | `0x8` | `pVersionedStream` | `PdbFunctionType_9071` | `8 bytes` |  |
| 46 | `0x8` | `parray` | `PdbFunctionType_8151` | `8 bytes` |  |
| 47 | `0x8` | `pbVal` | `PdbSimplePointer_3` | `8 bytes` |  |
| 48 | `0x8` | `pboolVal` | `PdbSimplePointer` | `8 bytes` |  |
| 49 | `0x8` | `pbstrVal` | `PdbFunctionType_4245` | `8 bytes` |  |
| 50 | `0x8` | `pcVal` | `PdbSimplePointer_9` | `8 bytes` |  |
| 51 | `0x8` | `pclipdata` | `PdbFunctionType_8485` | `8 bytes` |  |
| 52 | `0x8` | `pcyVal` | `PdbFunctionType_8153` | `8 bytes` |  |
| 53 | `0x8` | `pdate` | `PdbSimplePointer_8` | `8 bytes` |  |
| 54 | `0x8` | `pdblVal` | `PdbSimplePointer_8` | `8 bytes` |  |
| 55 | `0x8` | `pdecVal` | `PdbFunctionType_8172` | `8 bytes` |  |
| 56 | `0x8` | `pdispVal` | `PdbFunctionType_8143` | `8 bytes` |  |
| 57 | `0x8` | `pfltVal` | `PdbSimplePointer_7` | `8 bytes` |  |
| 58 | `0x8` | `piVal` | `PdbSimplePointer` | `8 bytes` |  |
| 59 | `0x8` | `pintVal` | `PdbSimplePointer_11` | `8 bytes` |  |
| 60 | `0x8` | `plVal` | `PdbSimplePointer_` | `8 bytes` |  |
| 61 | `0x8` | `pparray` | `PdbFunctionType_8166` | `8 bytes` |  |
| 62 | `0x8` | `ppdispVal` | `PdbFunctionType_8162` | `8 bytes` |  |
| 63 | `0x8` | `ppunkVal` | `PdbFunctionType_8157` | `8 bytes` |  |
| 64 | `0x8` | `pscode` | `PdbSimplePointer_` | `8 bytes` |  |
| 65 | `0x8` | `pszVal` | `PdbSimplePointer_9` | `8 bytes` |  |
| 66 | `0x8` | `puiVal` | `PdbSimplePointer_4` | `8 bytes` |  |
| 67 | `0x8` | `puintVal` | `PdbSimplePointer_12` | `8 bytes` |  |
| 68 | `0x8` | `pulVal` | `PdbSimplePointer_5` | `8 bytes` |  |
| 69 | `0x8` | `punkVal` | `PdbFunctionType_8135` | `8 bytes` |  |
| 70 | `0x8` | `puuid` | `PdbFunctionType_9062` | `8 bytes` |  |
| 71 | `0x8` | `pvarVal` | `PdbFunctionType_8695` | `8 bytes` |  |
| 72 | `0x8` | `pwszVal` | `PdbSimplePointer_10` | `8 bytes` |  |
| 73 | `0x8` | `scode` | [`int4`](int4.md) | `4 bytes` |  |
| 74 | `0x8` | `uhVal` | [`_ULARGE_INTEGER`](_ularge_integer.md) | `8 bytes` |  |
| 75 | `0x8` | `uiVal` | [`uint2`](uint2.md) | `2 bytes` |  |
| 76 | `0x8` | `uintVal` | [`uint4`](uint4.md) | `4 bytes` |  |
| 77 | `0x8` | `ulVal` | [`uint4`](uint4.md) | `4 bytes` |  |

## Generated C++

```cpp
// Generated by ReCode C++23 type projection.
#pragma once

#include <cstddef>
#include <cstdint>
// Define RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT to enable recovered ABI layout assertions.
struct IDispatch;
struct IStorage;
struct IStream;
struct IUnknown;
struct _FILETIME;
struct _GUID;
struct _LARGE_INTEGER;
struct _ULARGE_INTEGER;
struct tagBLOB;
struct tagBSTRBLOB;
struct tagCABOOL;
struct tagCABSTR;
struct tagCABSTRBLOB;
struct tagCAC;
struct tagCACLIPDATA;
struct tagCACLSID;
struct tagCACY;
struct tagCADATE;
struct tagCADBL;
struct tagCAFILETIME;
struct tagCAFLT;
struct tagCAH;
struct tagCAI;
struct tagCAL;
struct tagCALPSTR;
struct tagCALPWSTR;
struct tagCAPROPVARIANT;
struct tagCASCODE;
struct tagCAUB;
struct tagCAUH;
struct tagCAUI;
struct tagCAUL;
struct tagCLIPDATA;
struct tagCY;
struct tagDEC;
struct tagPROPVARIANT;
struct tagSAFEARRAY;
struct tagVersionedStream;

#include "types/builtins.h"
#include "types/pdb/_FILETIME_e7da6f86ad81.h"
#include "types/pdb/_LARGE_INTEGER_81481823ada3.h"
#include "types/pdb/_ULARGE_INTEGER_1a29f6e2d990.h"
#include "types/pdb/tagBLOB_2a15a2909d90.h"
#include "types/pdb/tagBSTRBLOB_00ba14ade6f3.h"
#include "types/pdb/tagCABOOL_91b931b56eea.h"
#include "types/pdb/tagCABSTRBLOB_c55c56c0b9e9.h"
#include "types/pdb/tagCABSTR_e752456a5bbe.h"
#include "types/pdb/tagCACLIPDATA_512d2c2a9c04.h"
#include "types/pdb/tagCACLSID_e441532a0e3e.h"
#include "types/pdb/tagCACY_2e443f870e5f.h"
#include "types/pdb/tagCAC_672c5ce88f00.h"
#include "types/pdb/tagCADATE_a8017716f0d8.h"
#include "types/pdb/tagCADBL_f55e8e41f7a5.h"
#include "types/pdb/tagCAFILETIME_098b7ce0c6e9.h"
#include "types/pdb/tagCAFLT_b75ff6da9f4a.h"
#include "types/pdb/tagCAH_b7a58746df23.h"
#include "types/pdb/tagCAI_2d7319be1ec9.h"
#include "types/pdb/tagCALPSTR_edcf27d26ef0.h"
#include "types/pdb/tagCALPWSTR_b31abf64a2d0.h"
#include "types/pdb/tagCAL_4100239b9e99.h"
#include "types/pdb/tagCAPROPVARIANT_54f10351b40a.h"
#include "types/pdb/tagCASCODE_e3c7e1d338b9.h"
#include "types/pdb/tagCAUB_7431954839b0.h"
#include "types/pdb/tagCAUH_ee7ec74d8b67.h"
#include "types/pdb/tagCAUI_740fec51d390.h"
#include "types/pdb/tagCAUL_6f10ccda39e2.h"
#include "types/pdb/tagCY_f4e9b2190d04.h"
#include "types/pdb/tagDEC_de8a64ef33ed.h"

// <recode-type id="type.pdb.named.bf9c49bcca3aff0318f072c3f146a3834e4530baf4560ba4b79a7ab52146c2a5">
#ifndef RECODE_TYPE_DECL_4c57d511b210fbbf
#define RECODE_TYPE_DECL_4c57d511b210fbbf
#pragma pack(push, 1)
struct alignas(8) tagPROPVARIANT {
    union {
        struct {
            tagDEC decVal; // offset 0 | No comment
            ::std::uint8_t recode_padding_0[8]; // alternative extent (synthetic)
        };
        struct {
            uint2 vt; // offset 0 | No comment
            uint2 wReserved1; // offset 2 | No comment
            uint2 wReserved2; // offset 4 | No comment
            uint2 wReserved3; // offset 6 | No comment
            int2 __OBSOLETE__VARIANT_BOOL; // offset 8 | No comment
            ::std::uint8_t recode_padding_1[14]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_2[8]; // alternative gap (synthetic)
            uint1 bVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_3[15]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_4[8]; // alternative gap (synthetic)
            tagBLOB blob; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_5[8]; // alternative gap (synthetic)
            int2 boolVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_6[14]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_7[8]; // alternative gap (synthetic)
            wchar_t *bstrVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_8[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_9[8]; // alternative gap (synthetic)
            tagBSTRBLOB bstrblobVal; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_10[8]; // alternative gap (synthetic)
            int1 cVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_11[15]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_12[8]; // alternative gap (synthetic)
            tagCABOOL cabool; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_13[8]; // alternative gap (synthetic)
            tagCABSTR cabstr; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_14[8]; // alternative gap (synthetic)
            tagCABSTRBLOB cabstrblob; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_15[8]; // alternative gap (synthetic)
            tagCAC cac; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_16[8]; // alternative gap (synthetic)
            tagCACLIPDATA caclipdata; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_17[8]; // alternative gap (synthetic)
            tagCACY cacy; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_18[8]; // alternative gap (synthetic)
            tagCADATE cadate; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_19[8]; // alternative gap (synthetic)
            tagCADBL cadbl; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_20[8]; // alternative gap (synthetic)
            tagCAFILETIME cafiletime; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_21[8]; // alternative gap (synthetic)
            tagCAFLT caflt; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_22[8]; // alternative gap (synthetic)
            tagCAH cah; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_23[8]; // alternative gap (synthetic)
            tagCAI cai; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_24[8]; // alternative gap (synthetic)
            tagCAL cal; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_25[8]; // alternative gap (synthetic)
            tagCALPSTR calpstr; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_26[8]; // alternative gap (synthetic)
            tagCALPWSTR calpwstr; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_27[8]; // alternative gap (synthetic)
            tagCAPROPVARIANT capropvar; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_28[8]; // alternative gap (synthetic)
            tagCASCODE cascode; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_29[8]; // alternative gap (synthetic)
            tagCAUB caub; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_30[8]; // alternative gap (synthetic)
            tagCAUH cauh; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_31[8]; // alternative gap (synthetic)
            tagCAUI caui; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_32[8]; // alternative gap (synthetic)
            tagCAUL caul; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_33[8]; // alternative gap (synthetic)
            tagCACLSID cauuid; // offset 8 | No comment
        };
        struct {
            ::std::uint8_t recode_padding_34[8]; // alternative gap (synthetic)
            tagCY cyVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_35[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_36[8]; // alternative gap (synthetic)
            double date; // offset 8 | No comment
            ::std::uint8_t recode_padding_37[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_38[8]; // alternative gap (synthetic)
            double dblVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_39[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_40[8]; // alternative gap (synthetic)
            _FILETIME filetime; // offset 8 | No comment
            ::std::uint8_t recode_padding_41[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_42[8]; // alternative gap (synthetic)
            float fltVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_43[12]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_44[8]; // alternative gap (synthetic)
            _LARGE_INTEGER hVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_45[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_46[8]; // alternative gap (synthetic)
            int2 iVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_47[14]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_48[8]; // alternative gap (synthetic)
            int4 intVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_49[12]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_50[8]; // alternative gap (synthetic)
            int4 lVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_51[12]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_52[8]; // alternative gap (synthetic)
            IStorage *pStorage; // offset 8 | No comment
            ::std::uint8_t recode_padding_53[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_54[8]; // alternative gap (synthetic)
            IStream *pStream; // offset 8 | No comment
            ::std::uint8_t recode_padding_55[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_56[8]; // alternative gap (synthetic)
            tagVersionedStream *pVersionedStream; // offset 8 | No comment
            ::std::uint8_t recode_padding_57[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_58[8]; // alternative gap (synthetic)
            tagSAFEARRAY *parray; // offset 8 | No comment
            ::std::uint8_t recode_padding_59[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_60[8]; // alternative gap (synthetic)
            uint1 *pbVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_61[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_62[8]; // alternative gap (synthetic)
            int2 *pboolVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_63[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_64[8]; // alternative gap (synthetic)
            wchar_t **pbstrVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_65[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_66[8]; // alternative gap (synthetic)
            int1 *pcVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_67[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_68[8]; // alternative gap (synthetic)
            tagCLIPDATA *pclipdata; // offset 8 | No comment
            ::std::uint8_t recode_padding_69[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_70[8]; // alternative gap (synthetic)
            tagCY *pcyVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_71[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_72[8]; // alternative gap (synthetic)
            double *pdate; // offset 8 | No comment
            ::std::uint8_t recode_padding_73[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_74[8]; // alternative gap (synthetic)
            double *pdblVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_75[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_76[8]; // alternative gap (synthetic)
            tagDEC *pdecVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_77[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_78[8]; // alternative gap (synthetic)
            IDispatch *pdispVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_79[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_80[8]; // alternative gap (synthetic)
            float *pfltVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_81[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_82[8]; // alternative gap (synthetic)
            int2 *piVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_83[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_84[8]; // alternative gap (synthetic)
            int4 *pintVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_85[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_86[8]; // alternative gap (synthetic)
            int4 *plVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_87[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_88[8]; // alternative gap (synthetic)
            tagSAFEARRAY **pparray; // offset 8 | No comment
            ::std::uint8_t recode_padding_89[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_90[8]; // alternative gap (synthetic)
            IDispatch **ppdispVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_91[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_92[8]; // alternative gap (synthetic)
            IUnknown **ppunkVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_93[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_94[8]; // alternative gap (synthetic)
            int4 *pscode; // offset 8 | No comment
            ::std::uint8_t recode_padding_95[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_96[8]; // alternative gap (synthetic)
            int1 *pszVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_97[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_98[8]; // alternative gap (synthetic)
            uint2 *puiVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_99[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_100[8]; // alternative gap (synthetic)
            uint4 *puintVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_101[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_102[8]; // alternative gap (synthetic)
            uint4 *pulVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_103[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_104[8]; // alternative gap (synthetic)
            IUnknown *punkVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_105[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_106[8]; // alternative gap (synthetic)
            _GUID *puuid; // offset 8 | No comment
            ::std::uint8_t recode_padding_107[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_108[8]; // alternative gap (synthetic)
            tagPROPVARIANT *pvarVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_109[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_110[8]; // alternative gap (synthetic)
            wchar_t *pwszVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_111[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_112[8]; // alternative gap (synthetic)
            int4 scode; // offset 8 | No comment
            ::std::uint8_t recode_padding_113[12]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_114[8]; // alternative gap (synthetic)
            _ULARGE_INTEGER uhVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_115[8]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_116[8]; // alternative gap (synthetic)
            uint2 uiVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_117[14]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_118[8]; // alternative gap (synthetic)
            uint4 uintVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_119[12]; // alternative extent (synthetic)
        };
        struct {
            ::std::uint8_t recode_padding_120[8]; // alternative gap (synthetic)
            uint4 ulVal; // offset 8 | No comment
            ::std::uint8_t recode_padding_121[12]; // alternative extent (synthetic)
        };
    };
};
#pragma pack(pop)
#ifdef RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT
static_assert(sizeof(tagPROPVARIANT) == 24, "ReCode type size mismatch: tagPROPVARIANT");
static_assert(alignof(tagPROPVARIANT) == 8, "ReCode type alignment mismatch: tagPROPVARIANT");
static_assert(offsetof(tagPROPVARIANT, decVal) == 0, "ReCode field offset mismatch: decVal");
static_assert(offsetof(tagPROPVARIANT, vt) == 0, "ReCode field offset mismatch: vt");
static_assert(offsetof(tagPROPVARIANT, wReserved1) == 2, "ReCode field offset mismatch: wReserved1");
static_assert(offsetof(tagPROPVARIANT, wReserved2) == 4, "ReCode field offset mismatch: wReserved2");
static_assert(offsetof(tagPROPVARIANT, wReserved3) == 6, "ReCode field offset mismatch: wReserved3");
static_assert(offsetof(tagPROPVARIANT, __OBSOLETE__VARIANT_BOOL) == 8, "ReCode field offset mismatch: __OBSOLETE__VARIANT_BOOL");
static_assert(offsetof(tagPROPVARIANT, bVal) == 8, "ReCode field offset mismatch: bVal");
static_assert(offsetof(tagPROPVARIANT, blob) == 8, "ReCode field offset mismatch: blob");
static_assert(offsetof(tagPROPVARIANT, boolVal) == 8, "ReCode field offset mismatch: boolVal");
static_assert(offsetof(tagPROPVARIANT, bstrVal) == 8, "ReCode field offset mismatch: bstrVal");
static_assert(offsetof(tagPROPVARIANT, bstrblobVal) == 8, "ReCode field offset mismatch: bstrblobVal");
static_assert(offsetof(tagPROPVARIANT, cVal) == 8, "ReCode field offset mismatch: cVal");
static_assert(offsetof(tagPROPVARIANT, cabool) == 8, "ReCode field offset mismatch: cabool");
static_assert(offsetof(tagPROPVARIANT, cabstr) == 8, "ReCode field offset mismatch: cabstr");
static_assert(offsetof(tagPROPVARIANT, cabstrblob) == 8, "ReCode field offset mismatch: cabstrblob");
static_assert(offsetof(tagPROPVARIANT, cac) == 8, "ReCode field offset mismatch: cac");
static_assert(offsetof(tagPROPVARIANT, caclipdata) == 8, "ReCode field offset mismatch: caclipdata");
static_assert(offsetof(tagPROPVARIANT, cacy) == 8, "ReCode field offset mismatch: cacy");
static_assert(offsetof(tagPROPVARIANT, cadate) == 8, "ReCode field offset mismatch: cadate");
static_assert(offsetof(tagPROPVARIANT, cadbl) == 8, "ReCode field offset mismatch: cadbl");
static_assert(offsetof(tagPROPVARIANT, cafiletime) == 8, "ReCode field offset mismatch: cafiletime");
static_assert(offsetof(tagPROPVARIANT, caflt) == 8, "ReCode field offset mismatch: caflt");
static_assert(offsetof(tagPROPVARIANT, cah) == 8, "ReCode field offset mismatch: cah");
static_assert(offsetof(tagPROPVARIANT, cai) == 8, "ReCode field offset mismatch: cai");
static_assert(offsetof(tagPROPVARIANT, cal) == 8, "ReCode field offset mismatch: cal");
static_assert(offsetof(tagPROPVARIANT, calpstr) == 8, "ReCode field offset mismatch: calpstr");
static_assert(offsetof(tagPROPVARIANT, calpwstr) == 8, "ReCode field offset mismatch: calpwstr");
static_assert(offsetof(tagPROPVARIANT, capropvar) == 8, "ReCode field offset mismatch: capropvar");
static_assert(offsetof(tagPROPVARIANT, cascode) == 8, "ReCode field offset mismatch: cascode");
static_assert(offsetof(tagPROPVARIANT, caub) == 8, "ReCode field offset mismatch: caub");
static_assert(offsetof(tagPROPVARIANT, cauh) == 8, "ReCode field offset mismatch: cauh");
static_assert(offsetof(tagPROPVARIANT, caui) == 8, "ReCode field offset mismatch: caui");
static_assert(offsetof(tagPROPVARIANT, caul) == 8, "ReCode field offset mismatch: caul");
static_assert(offsetof(tagPROPVARIANT, cauuid) == 8, "ReCode field offset mismatch: cauuid");
static_assert(offsetof(tagPROPVARIANT, cyVal) == 8, "ReCode field offset mismatch: cyVal");
static_assert(offsetof(tagPROPVARIANT, date) == 8, "ReCode field offset mismatch: date");
static_assert(offsetof(tagPROPVARIANT, dblVal) == 8, "ReCode field offset mismatch: dblVal");
static_assert(offsetof(tagPROPVARIANT, filetime) == 8, "ReCode field offset mismatch: filetime");
static_assert(offsetof(tagPROPVARIANT, fltVal) == 8, "ReCode field offset mismatch: fltVal");
static_assert(offsetof(tagPROPVARIANT, hVal) == 8, "ReCode field offset mismatch: hVal");
static_assert(offsetof(tagPROPVARIANT, iVal) == 8, "ReCode field offset mismatch: iVal");
static_assert(offsetof(tagPROPVARIANT, intVal) == 8, "ReCode field offset mismatch: intVal");
static_assert(offsetof(tagPROPVARIANT, lVal) == 8, "ReCode field offset mismatch: lVal");
static_assert(offsetof(tagPROPVARIANT, pStorage) == 8, "ReCode field offset mismatch: pStorage");
static_assert(offsetof(tagPROPVARIANT, pStream) == 8, "ReCode field offset mismatch: pStream");
static_assert(offsetof(tagPROPVARIANT, pVersionedStream) == 8, "ReCode field offset mismatch: pVersionedStream");
static_assert(offsetof(tagPROPVARIANT, parray) == 8, "ReCode field offset mismatch: parray");
static_assert(offsetof(tagPROPVARIANT, pbVal) == 8, "ReCode field offset mismatch: pbVal");
static_assert(offsetof(tagPROPVARIANT, pboolVal) == 8, "ReCode field offset mismatch: pboolVal");
static_assert(offsetof(tagPROPVARIANT, pbstrVal) == 8, "ReCode field offset mismatch: pbstrVal");
static_assert(offsetof(tagPROPVARIANT, pcVal) == 8, "ReCode field offset mismatch: pcVal");
static_assert(offsetof(tagPROPVARIANT, pclipdata) == 8, "ReCode field offset mismatch: pclipdata");
static_assert(offsetof(tagPROPVARIANT, pcyVal) == 8, "ReCode field offset mismatch: pcyVal");
static_assert(offsetof(tagPROPVARIANT, pdate) == 8, "ReCode field offset mismatch: pdate");
static_assert(offsetof(tagPROPVARIANT, pdblVal) == 8, "ReCode field offset mismatch: pdblVal");
static_assert(offsetof(tagPROPVARIANT, pdecVal) == 8, "ReCode field offset mismatch: pdecVal");
static_assert(offsetof(tagPROPVARIANT, pdispVal) == 8, "ReCode field offset mismatch: pdispVal");
static_assert(offsetof(tagPROPVARIANT, pfltVal) == 8, "ReCode field offset mismatch: pfltVal");
static_assert(offsetof(tagPROPVARIANT, piVal) == 8, "ReCode field offset mismatch: piVal");
static_assert(offsetof(tagPROPVARIANT, pintVal) == 8, "ReCode field offset mismatch: pintVal");
static_assert(offsetof(tagPROPVARIANT, plVal) == 8, "ReCode field offset mismatch: plVal");
static_assert(offsetof(tagPROPVARIANT, pparray) == 8, "ReCode field offset mismatch: pparray");
static_assert(offsetof(tagPROPVARIANT, ppdispVal) == 8, "ReCode field offset mismatch: ppdispVal");
static_assert(offsetof(tagPROPVARIANT, ppunkVal) == 8, "ReCode field offset mismatch: ppunkVal");
static_assert(offsetof(tagPROPVARIANT, pscode) == 8, "ReCode field offset mismatch: pscode");
static_assert(offsetof(tagPROPVARIANT, pszVal) == 8, "ReCode field offset mismatch: pszVal");
static_assert(offsetof(tagPROPVARIANT, puiVal) == 8, "ReCode field offset mismatch: puiVal");
static_assert(offsetof(tagPROPVARIANT, puintVal) == 8, "ReCode field offset mismatch: puintVal");
static_assert(offsetof(tagPROPVARIANT, pulVal) == 8, "ReCode field offset mismatch: pulVal");
static_assert(offsetof(tagPROPVARIANT, punkVal) == 8, "ReCode field offset mismatch: punkVal");
static_assert(offsetof(tagPROPVARIANT, puuid) == 8, "ReCode field offset mismatch: puuid");
static_assert(offsetof(tagPROPVARIANT, pvarVal) == 8, "ReCode field offset mismatch: pvarVal");
static_assert(offsetof(tagPROPVARIANT, pwszVal) == 8, "ReCode field offset mismatch: pwszVal");
static_assert(offsetof(tagPROPVARIANT, scode) == 8, "ReCode field offset mismatch: scode");
static_assert(offsetof(tagPROPVARIANT, uhVal) == 8, "ReCode field offset mismatch: uhVal");
static_assert(offsetof(tagPROPVARIANT, uiVal) == 8, "ReCode field offset mismatch: uiVal");
static_assert(offsetof(tagPROPVARIANT, uintVal) == 8, "ReCode field offset mismatch: uintVal");
static_assert(offsetof(tagPROPVARIANT, ulVal) == 8, "ReCode field offset mismatch: ulVal");
#endif // RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT
// </recode-type>

#endif // RECODE_TYPE_DECL_4c57d511b210fbbf


```
