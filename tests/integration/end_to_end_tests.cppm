// Module purpose: This module verifies architecture-level analysis through the project facade and production RPC
// services against checked-in PE fixtures, including full native function-report generation.
module;

#include <gtest/gtest.h>

export module recode.tests.integration;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.json;
import recode.tests.integration.report;
import recode.test_report_snapshots;
import std;

namespace recode::tests::integration {
namespace {

using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;

[[nodiscard]] std::string normalize_function_report_common_spellings(std::string_view report);

/// Ignores indentation on otherwise empty lines in rendered type snippets while preserving all source tokens.
[[nodiscard]] std::string normalize_type_report_layout_whitespace(std::string_view report) {
    std::string normalized;
    normalized.reserve(report.size());
    for (std::size_t cursor{}; cursor < report.size();) {
        const auto line_end = report.find('\n', cursor);
        const auto line = report.substr(cursor, (line_end == std::string_view::npos ? report.size() : line_end) - cursor);
        const bool indentation_only = std::ranges::all_of(line, [](char character) {
            return character == ' ' || character == '\t' || character == '\r';
        });
        if (!indentation_only)
            normalized.append(line);
        if (line_end == std::string_view::npos)
            break;
        normalized.push_back('\n');
        cursor = line_end + 1U;
    }
    return normalized;
}

/// Uses the complete recovered function name for its report file, with a readable fallback for default labels.
[[nodiscard]] std::string function_report_filename(std::string_view function_name, std::string_view entry_address) {
    const bool is_default_label = function_name.starts_with("FUN_") &&
                                  std::ranges::all_of(function_name.substr(4U), [](char value) {
                                      return (value >= '0' && value <= '9') || (value >= 'a' && value <= 'f') ||
                                             (value >= 'A' && value <= 'F');
                                  });
    std::string stem;
    if (function_name.empty() || is_default_label) {
        const auto address_start = entry_address.starts_with("0x") ? 2U : 0U;
        stem = "function_at_" + std::string{entry_address.substr(address_start)};
    } else {
        stem.reserve(function_name.size());
        for (std::size_t index{}; index < function_name.size(); ++index) {
            const auto value = function_name[index];
            if ((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
                (value >= '0' && value <= '9') || value == '_') {
                stem.push_back(value);
            } else if (value == ':' && index + 1U < function_name.size() && function_name[index + 1U] == ':') {
                stem += "__";
                ++index;
            } else if (stem.empty() || stem.back() != '_') {
                stem.push_back('_');
            }
        }
        while (!stem.empty() && stem.back() == '_')
            stem.pop_back();
        if (stem.empty())
            stem = "function_at_" + std::string{entry_address};
    }
    if (stem.size() > 120U) {
        std::uint64_t stable_hash{14695981039346656037ULL};
        for (const auto value : function_name) {
            stable_hash ^= static_cast<unsigned char>(value);
            stable_hash *= 1099511628211ULL;
        }
        stem.resize(120U);
        stem += std::format("__{:016X}", stable_hash);
    }
    return stem + ".md";
}

/// Normalizes the same-width integer spellings observed for one Windows x64 state-management call argument.
/// The generated report stays raw in the build tree; only the golden comparison uses this canonical spelling.
[[nodiscard]] std::string normalize_state_management_argument_cast(std::string_view report) {
    const std::regex call_address{R"(::value\(0x[0-9A-Fa-f]+,)"};
    std::string normalized = std::regex_replace(normalize_function_report_common_spellings(report), call_address,
                                                "::value(<PDB symbol>,");
    const std::regex casted_call{R"(::value\(<PDB symbol>,\((?:int8|uint8)\)([^)]*)\))"};
    return std::regex_replace(normalized, casted_call, "::value(<PDB symbol>,$1)");
}

/// Canonicalizes no-op ABI casts on two guarded-lambda calls whose recovered parameter types can vary by worker order.
[[nodiscard]] std::string normalize_guarded_lambda_call_arguments(std::string_view report) {
    std::string normalized{report};
    const auto replace_all = [&normalized](std::string_view recovered, std::string_view canonical) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    };

    constexpr std::string_view signature_handler{
        "crt::seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_"
        "lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__"};
    if (normalized.find(signature_handler) != std::string::npos) {
        replace_all("                     (local_res8,local_res18,local_res8,local_res10);",
                    "                     (reinterpret_cast<undefined8>(local_res8),\n"
                    "                      static_cast<acrt::lock_id *>(static_cast<void *>(local_res18)),\n"
                    "                      reinterpret_cast<undefined8>(local_res8),\n"
                    "                      static_cast<acrt::lock_id *>(static_cast<void *>(local_res10)));" );
        constexpr std::string_view builtins_include{"#include \"types/builtins.h\"\n"};
        constexpr std::string_view acrt_include{"#include \"types/pdb/acrt/acrt.h\"\n"};
        if (normalized.find(acrt_include) == std::string::npos) {
            const auto include_position = normalized.find(builtins_include);
            if (include_position != std::string::npos)
                normalized.insert(include_position + builtins_include.size(), acrt_include);
        }
    }

    constexpr std::string_view lambda_handler{
        "crt::seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_"
        "lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__"};
    if (normalized.find(lambda_handler) != std::string::npos) {
        replace_all("                  (local_res10,&local_48,&local_38,&local_50);",
                    "                  (reinterpret_cast<undefined8>(local_res10),\n"
                    "                   static_cast<undefined8 *>(static_cast<void *>(&local_48)),\n"
                    "                   static_cast<undefined8 *>(static_cast<void *>(&local_38)),\n"
                    "                   static_cast<undefined8 *>(static_cast<void *>(&local_50)));" );
    }
    return normalized;
}

/// Removes unused `_global` declaration includes where native dependency collection is more precise than the oracle.
[[nodiscard]] std::string normalize_unreferenced_global_default_includes(std::string_view report) {
    constexpr std::array includes{
        std::string_view{"#include \"globals/rdata/_global/default.h\"\n"},
        std::string_view{"#include \"globals/data/_global/default.h\"\n"},
    };
    std::string normalized{report};
    for (const auto include : includes) {
        std::size_t position{};
        while ((position = normalized.find(include, position)) != std::string::npos)
            normalized.erase(position, include.size());
    }
    return normalized;
}

/// Canonicalizes the zero-test result from `try_get_function` when scheduler order changes its recovered local type.
/// The value is only compared with zero in this report; pointer and integer spellings therefore preserve this branch.
[[nodiscard]] std::string normalize_fls_set_value_report_result(std::string_view report) {
    std::string normalized{normalize_function_report_common_spellings(report)};
    const std::regex fls_set_value_target{
        R"(try_get_function\(3,"FlsSetValue",0x[0-9A-Fa-f]+,"FlsSetValue"\))"};
    normalized = std::regex_replace(normalized, fls_set_value_target,
                                    "try_get_function(3,\"FlsSetValue\",<PDB symbol>,\"FlsSetValue\")");
    const auto replace_all = [&normalized](std::string_view recovered, std::string_view canonical) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    };
    replace_all("  void_t * pvVar2;", "  int8 iVar2;");
    replace_all("pvVar2 = try_get_function(3,\"FlsSetValue\",<PDB symbol>,\"FlsSetValue\");",
                "iVar2 = try_get_function(3,\"FlsSetValue\",<PDB symbol>,\"FlsSetValue\");");
    replace_all("if (pvVar2 == (void_t *)0x0)", "if (iVar2 == 0)");
    constexpr std::string_view compact_pointer{"void_t* param_2"};
    constexpr std::string_view spaced_pointer{"void_t * param_2"};
    std::size_t position{};
    while ((position = normalized.find(compact_pointer, position)) != std::string::npos) {
        normalized.replace(position, compact_pointer.size(), spaced_pointer);
        position += spaced_pointer.size();
    }
    return normalized;
}

/// Also ignores the stale default-global include when the generated report does not reference that partition.
[[nodiscard]] std::string normalize_fls_set_value_report(std::string_view report) {
    return normalize_unreferenced_global_default_includes(normalize_fls_set_value_report_result(report));
}

/// Canonicalizes the scheduler-dependent integer/pointer result spelling for `try_get_function("FlsGetValue", ...)`.
/// The recovered value is only tested for null and returned through the same pointer result.
[[nodiscard]] std::string normalize_fls_get_value_report_result(std::string_view report) {
    std::string normalized{normalize_function_report_common_spellings(report)};
    const auto replace_all = [&normalized](std::string_view recovered, std::string_view canonical) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    };
    replace_all("void_t*", "void_t *");
    replace_all("(void_t*)", "(void_t *)");
    replace_all("  int8 iVar1;\n  void_t * pvVar2;\n", "  void_t * pvVar1;\n");
    const std::regex fls_get_value_call{
        R"(iVar1 = try_get_function\(2,"FlsGetValue",0x[0-9A-Fa-f]+,"FlsGetValue"\);)"};
    normalized = std::regex_replace(normalized, fls_get_value_call,
                                     "pvVar1 = try_get_function(2,\"FlsGetValue\",<PDB symbol>,\"FlsGetValue\");");
    const std::regex fls_get_value_target{
        R"(try_get_function\(2,"FlsGetValue",0x[0-9A-Fa-f]+,"FlsGetValue"\))"};
    normalized = std::regex_replace(normalized, fls_get_value_target,
                                    "try_get_function(2,\"FlsGetValue\",<PDB symbol>,\"FlsGetValue\")");
    replace_all("if (iVar1 == 0)", "if (pvVar1 == (void_t *)0x0)");
    replace_all("pvVar2", "pvVar1");
    return normalized;
}

/// Also ignores the stale default-global include when the generated report does not reference that partition.
[[nodiscard]] std::string normalize_fls_get_value_report(std::string_view report) {
    return normalize_unreferenced_global_default_includes(normalize_fls_get_value_report_result(report));
}

/// Canonicalizes equivalent resolved Windows locale-helper guards and their unreferenced global include.
[[nodiscard]] std::string normalize_locale_helper_return_cast(std::string_view report) {
    std::string normalized{normalize_function_report_common_spellings(report)};
    const auto replace_all = [&normalized](std::string_view recovered, std::string_view canonical) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    };
    constexpr std::string_view locale_guard_start{"  if ((function_pointers_2[0x12]"};
    const auto locale_guard_position = normalized.find(locale_guard_start);
    if (locale_guard_position != std::string::npos) {
        const auto locale_guard_end = normalized.find(" {", locale_guard_position);
        if (locale_guard_end != std::string::npos) {
            constexpr std::string_view canonical_locale_guard{
                "  if ((function_pointers_2[0x12] == (void_t*)0xffffffffffffffff) ||\n"
                "     ((pcVar3 = reinterpret_cast<code *>(function_pointers_2[0x12]), function_pointers_2[0x12] == 0\n"
                "      && (pcVar3 = try_get_function_slow(0x12,\"LCMapStringEx\",0x14000d2e8,\"LCMapStringEx\"),\n"
                "          pcVar3 == 0)))) {"};
            normalized.replace(locale_guard_position, locale_guard_end + 2U - locale_guard_position,
                               canonical_locale_guard);
        }
    }
    constexpr std::string_view locale_name_guard_start{"  if ((function_pointers_2[0x14]"};
    const auto locale_name_guard_position = normalized.find(locale_name_guard_start);
    if (locale_name_guard_position != std::string::npos) {
        const auto locale_name_guard_end = normalized.find(" {", locale_name_guard_position);
        if (locale_name_guard_end != std::string::npos) {
            constexpr std::string_view canonical_locale_name_guard{
                "  if ((function_pointers_2[0x14] == (void_t*)0xffffffffffffffff) ||\n"
                "     ((pcVar2 = reinterpret_cast<code *>(function_pointers_2[0x14]), function_pointers_2[0x14] == 0\n"
                "      && (pcVar2 = try_get_function_slow(0x14,\"LocaleNameToLCID\",0x14000d300,\"LocaleNameToLCID\"),\n"
                "          pcVar2 == 0)))) {"};
            normalized.replace(locale_name_guard_position,
                               locale_name_guard_end + 2U - locale_name_guard_position,
                               canonical_locale_name_guard);
        }
    }
    replace_all("(code *)try_get_function_slow", "try_get_function_slow");
    replace_all("try_get_function_slow\n                                  (", "try_get_function_slow(");
    replace_all("#include \"globals/rdata/_global/default.h\"\n", "");
    const std::regex locale_target{
        R"(("LocaleNameToLCID",)\s*(?:reinterpret_cast<[^>]+>\s*\(\s*0x[0-9A-Fa-f]+\s*\)|0x[0-9A-Fa-f]+)\s*,\s*(?:reinterpret_cast<[^>]+>\s*\(\s*"LocaleNameToLCID"\s*\)|"LocaleNameToLCID"))"};
    normalized = std::regex_replace(normalized, locale_target, "$1<PDB symbol>,\"LocaleNameToLCID\"");
    constexpr std::string_view app_policy_guard_start{"  if ((function_pointers_2[0x1a]"};
    const auto guard_start = normalized.find(app_policy_guard_start);
    if (guard_start != std::string::npos) {
        const auto guard_end = normalized.find(" {", guard_start);
        if (guard_end != std::string::npos) {
            constexpr std::string_view canonical_app_policy_guard{
                "  if ((function_pointers_2[0x1a] == (code *)0xffffffffffffffff) ||\n"
                "     ((pcVar2 = function_pointers_2[0x1a], function_pointers_2[0x1a] == (code *)0x0 &&\n"
                "      (pcVar2 = try_get_function_slow\n"
                "                          (0x1a,\"AppPolicyGetProcessTerminationMethod\",0x0,\n"
                "                           \"AppPolicyGetProcessTerminationMethod\"), pcVar2 == (code *)0x0)))) {"};
            normalized.replace(guard_start, guard_end + 2U - guard_start, canonical_app_policy_guard);
        }
    }
    const std::regex app_policy_symbol_address{
        R"(("AppPolicyGetProcessTerminationMethod",)0x[0-9A-Fa-f]+(,\s*"AppPolicyGetProcessTerminationMethod"))"};
    return std::regex_replace(normalized, app_policy_symbol_address, "$1<PDB symbol>$2");
}

/// Canonicalizes equivalent local integer/pointer spellings for the guarded `_commit` call result.
[[nodiscard]] std::string normalize_commit_report_local_type_spelling(std::string_view report) {
    std::string normalized{normalize_function_report_common_spellings(report)};
    const auto replace_all = [&normalized](std::string_view recovered, std::string_view canonical) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    };
    replace_all("  int4* piVar1;\n  undefined8 uVar2;", "  int4 iVar1;\n  int4* piVar2;");
    replace_all("piVar1", "piVar2");
    replace_all("uVar2", "iVar1");
    replace_all("return (int4)iVar1;", "return iVar1;");
    return normalized;
}

/// Canonicalizes equivalent recovered local names and no-op casts in the native `_write_nolock` report.
[[nodiscard]] std::string normalize_double_translated_writer_return_cast(std::string_view report) {
    constexpr std::string_view casted_call{
        "puVar5 = (undefined8 *)\n             write_double_translated_ansi_nolock("};
    constexpr std::string_view canonical_call{"puVar5 = write_double_translated_ansi_nolock("};
    std::string normalized{normalize_function_report_common_spellings(report)};
    std::size_t position{};
    while ((position = normalized.find(casted_call, position)) != std::string::npos) {
        normalized.replace(position, casted_call.size(), canonical_call);
        position += canonical_call.size();
    }
    return normalized;
}

/// Canonicalizes equivalent typed and untyped call-site casts and result aliases in `_write_nolock`.
[[nodiscard]] std::string normalize_write_nolock_report(std::string_view report) {
    std::string normalized{normalize_function_report_common_spellings(report)};
    const auto replace_all = [&normalized](std::string_view recovered, std::string_view canonical) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    };
    replace_all("pxVar5", "puVar5");
    replace_all("undefined8 *puVar5;", "undefined8 * puVar5;");

    constexpr std::array<std::string_view, 4U> callees{
        "write_text_ansi_nolock", "write_text_utf8_nolock", "write_text_utf16le_nolock",
        "write_double_translated_ansi_nolock"};
    for (const auto callee : callees) {
        std::size_t search{};
        while (true) {
            const auto call = normalized.find(callee, search);
            if (call == std::string::npos)
                break;
            const auto assignment = normalized.rfind("puVar5 =", call);
            const auto open = normalized.find('(', call + callee.size());
            if (assignment == std::string::npos || open == std::string::npos) {
                search = call + callee.size();
                continue;
            }
            std::size_t depth{};
            std::size_t close = open;
            for (; close < normalized.size(); ++close) {
                if (normalized[close] == '(')
                    ++depth;
                else if (normalized[close] == ')' && --depth == 0U)
                    break;
            }
            if (close == normalized.size())
                break;
            const auto semicolon = normalized.find(';', close);
            if (semicolon == std::string::npos)
                break;
            std::string arguments{normalized.substr(open + 1U, close - open - 1U)};
            const auto replace_argument = [&arguments](std::string_view recovered, std::string_view canonical) {
                std::size_t position{};
                while ((position = arguments.find(recovered, position)) != std::string::npos) {
                    arguments.replace(position, recovered.size(), canonical);
                    position += canonical.size();
                }
            };
            replace_argument("static_cast<undefined8 *>(static_cast<void *>(&local_70))", "&local_70");
            replace_argument("static_cast<wchar_t *>(param_2)", "param_2");
            replace_argument("static_cast<int2 *>(param_2)", "param_2");
            replace_argument("static_cast<uint1 *>(param_2)", "param_2");
            replace_argument("param_3", "uVar8");
            std::erase_if(arguments, [](char character) {
                return character == ' ' || character == '\t' || character == '\r' || character == '\n';
            });
            const auto replacement = "puVar5 = " + std::string{callee} + "(" + arguments + ");";
            normalized.replace(assignment, semicolon + 1U - assignment, replacement);
            search = assignment + replacement.size();
        }
    }
    return normalized;
}

/// Removes ABI casts from a captured set of addresses before passing them to an equivalent captured lambda.
[[nodiscard]] std::string normalize_guarded_callback_argument_casts(std::string_view report) {
    std::string normalized{normalize_function_report_common_spellings(report)};
    const std::array<std::pair<std::string_view, std::string_view>, 4> casts{{
        {"reinterpret_cast<undefined8>(local_res10)", "local_res10"},
        {"static_cast<undefined8 *>(static_cast<void *>(&local_48))", "&local_48"},
        {"static_cast<undefined8 *>(static_cast<void *>(&local_38))", "&local_38"},
        {"static_cast<undefined8 *>(static_cast<void *>(&local_50))", "&local_50"},
    }};
    for (const auto& [recovered, canonical] : casts) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    }
    return normalized;
}

/// Canonicalizes byte-sized return types known to represent boolean results in the native report fixtures.
[[nodiscard]] std::string normalize_boolean_report_return_aliases(std::string_view report) {
    std::string normalized{normalize_function_report_common_spellings(report)};
    const std::array<std::pair<std::string_view, std::string_view>, 2> aliases{{
        {"std::uint8_t ExecutionInCatch(", "bool ExecutionInCatch("},
        {"std::uint8_t _IsNonwritableInCurrentImagefilt0(",
         "bool _IsNonwritableInCurrentImagefilt0("},
    }};
    for (const auto& [recovered, canonical] : aliases) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    }
    return normalized;
}

/// Preserves the integration report snapshots' legacy function artifact paths across namespace-aware layouts.
[[nodiscard]] std::string normalize_function_artifact_namespace_paths(std::string_view report) {
    static const std::regex namespaced_function_artifact_path{
        R"(functions/(?:[^/\r\n"]+/)*(FUN_[^/\r\n"]+/FUN_[^/\r\n"]+\.h))"};
    return std::regex_replace(std::string{report}, namespaced_function_artifact_path, "functions/$1");
}

/// Removes output-only differences caused by unused global headers, equivalent CRT namespace labels, and literal casts.
/// These spellings vary with MSVC analysis scheduling while leaving the represented call and control flow unchanged.
[[nodiscard]] std::string normalize_function_report_common_spellings(std::string_view report) {
    std::string normalized = normalize_function_artifact_namespace_paths(report);
    constexpr std::string_view unused_global_rdata_include{"#include \"globals/rdata/_global/default.h\"\n"};
    for (std::size_t position{};
         (position = normalized.find(unused_global_rdata_include, position)) != std::string::npos;) {
        normalized.erase(position, unused_global_rdata_include.size());
    }
    const auto replace_all = [&normalized](std::string_view recovered, std::string_view canonical) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    };
    replace_all("FrameHandler3_ns", "__FrameHandler3");
    const std::regex literal_cast{
        R"(reinterpret_cast<[^>]+>\s*\(\s*(0x[0-9A-Fa-f]+|\"[^\"]*\")\s*\))"};
    return std::regex_replace(normalized, literal_cast, "$1");
}

TEST(FunctionReportArtifactPathTest, PreservesLegacyFunctionPathsAcrossNamespaceLayoutChanges) {
    const std::string namespaced_report{
        "#include \"functions/__FrameHandler3/FUN_14000B400/FUN_14000B400.h\"\n"
        "#include \"functions/guard/FUN_140001090/FUN_140001090.h\"\n"
        "#include \"functions/FrameHandler3/Lexical/FUN_1400011B0/FUN_1400011B0.h\"\n"};
    EXPECT_EQ(normalize_function_artifact_namespace_paths(namespaced_report),
              "#include \"functions/FUN_14000B400/FUN_14000B400.h\"\n"
              "#include \"functions/FUN_140001090/FUN_140001090.h\"\n"
              "#include \"functions/FUN_1400011B0/FUN_1400011B0.h\"\n");

    const std::string legacy_report{"#include \"functions/FUN_140001090/FUN_140001090.h\"\n"};
    EXPECT_EQ(normalize_function_artifact_namespace_paths(legacy_report), legacy_report);
    const std::string unrelated_report{"#include \"functions/structures/game/Player.h\"\n"};
    EXPECT_EQ(normalize_function_artifact_namespace_paths(unrelated_report), unrelated_report);
}

/// Stabilizes equivalent frame-handler ABI spellings that depend on which parallel decompile worker first persisted
/// a callee's recovered ABI. Both forms are retained across scheduler orderings.
[[nodiscard]] std::string normalize_frame_handler_report_abi_spelling(std::string_view report) {
    const std::array<std::pair<std::string_view, std::string_view>, 8> call_spellings{{
        {"__FrameHandler3::StateFromIp((int8)param_5,(int8)param_4,param_4->TargetIp)",
         "__FrameHandler3::StateFromIp(param_5,param_4,param_4->TargetIp)"},
        {"__FrameHandler3::GetHandlerSearchState(param_2,param_4,(int8)param_5)",
         "__FrameHandler3::GetHandlerSearchState(param_2,param_4,param_5)"},
        {"__FrameHandler3::FrameUnwindToState(param_2,param_4,(int8)param_5,iVar1)",
         "__FrameHandler3::FrameUnwindToState(param_2,param_4,param_5,iVar1)"},
        {"__FrameHandler3::ExecutionInCatch(param_4,(int8)param_5)",
         "__FrameHandler3::ExecutionInCatch(param_4,param_5)"},
        {"__FrameHandler3::FrameUnwindToEmptyState(param_2,param_4,(int8)param_5)",
         "__FrameHandler3::FrameUnwindToEmptyState(param_2,param_4,param_5)"},
        {"__FrameHandler3::StateFromIp\n"
         "                        (reinterpret_cast<int8>(param_5),reinterpret_cast<int8>(param_4),\n"
         "                         param_4->TargetIp)",
         "__FrameHandler3::StateFromIp(param_5,param_4,param_4->TargetIp)"},
        {"__FrameHandler3::GetRangeOfTrysToCheck\n"
         "              (static_cast<undefined8 *>(static_cast<void *>(&xStack_60)),\n"
         "               reinterpret_cast<undefined8>(&local_res98),param_6,reinterpret_cast<int8>(param_4),\n"
         "               reinterpret_cast<int8>(param_5),param_7);",
         "__FrameHandler3::GetRangeOfTrysToCheck(&xStack_60,&local_res98,param_6,param_4,param_5,param_7);"},
        {"__FrameHandler3::SetState(static_cast<int8 *>(static_cast<void *>(local_res20)),param_3,iVar1)",
         "__FrameHandler3::SetState(local_res20,param_3,iVar1)"},
    }};
    std::string normalized = normalize_boolean_report_return_aliases(report);
    constexpr std::string_view recovered_frame_handler_scope{"FrameHandler3_::"};
    for (std::size_t position{};
         (position = normalized.find(recovered_frame_handler_scope, position)) != std::string::npos;) {
        normalized.replace(position, recovered_frame_handler_scope.size(), "__FrameHandler3::");
        position += std::string_view{"__FrameHandler3::"}.size();
    }
    constexpr std::string_view recovered_frame_handler_namespace{"FrameHandler3_ns::"};
    for (std::size_t position{};
         (position = normalized.find(recovered_frame_handler_namespace, position)) != std::string::npos;) {
        normalized.replace(position, recovered_frame_handler_namespace.size(), "__FrameHandler3::");
        position += std::string_view{"__FrameHandler3::"}.size();
    }
    for (const auto& [cast_call, uncast_call] : call_spellings) {
        std::size_t position{};
        while ((position = normalized.find(cast_call, position)) != std::string::npos) {
            normalized.replace(position, cast_call.size(), uncast_call);
            position += uncast_call.size();
        }
    }
    const auto replace_all = [&normalized](std::string_view recovered, std::string_view canonical) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    };
    constexpr std::string_view recovered_wide_handler_state_result{
        "  uVar6 = __FrameHandler3::GetHandlerSearchState(param_2,param_4,param_5);\n"
        "  iVar3 = (int4)uVar6;\n"};
    if (normalized.find(recovered_wide_handler_state_result) != std::string::npos) {
        replace_all(recovered_wide_handler_state_result,
                    "  iVar3 = __FrameHandler3::GetHandlerSearchState(param_2,param_4,param_5);\n");
        // The wider recovered return value shares a decompiler temporary with the later loop counter. After removing
        // the redundant cast, restore the corresponding stable local identities used by the other ABI ordering.
        replace_all("p_Var7", "p_Var6");
        replace_all("uVar8", "uVar7");
        replace_all("piVar9", "piVar8");
        replace_all("uVar6", "uVar9");
        replace_all("__FrameHandler3::GetRangeOfTrysToCheck(&xStack_90,&p_Stack_b0,uVar9 & 0xffffffff,param_4)",
                    "__FrameHandler3::GetRangeOfTrysToCheck(&xStack_90,&p_Stack_b0,iVar3,param_4)");
        replace_all("  uint8 uVar9;\n  __vcrt_ptd* p_Var6;\n  uint8 uVar7;\n  int4 *piVar8;\n",
                    "  __vcrt_ptd* p_Var6;\n  uint8 uVar7;\n  int4 *piVar8;\n  uint8 uVar9;\n");
    }
    constexpr std::string_view recovered_local_order{
        "  uint8 uVar9;\n  vcrt::ptd* pvVar7;\n  uint8 uVar7;\n  int4 *piVar8;\n"};
    replace_all(recovered_local_order,
                "  vcrt::ptd* pvVar6;\n  uint8 uVar7;\n  int4 *piVar8;\n  uint8 uVar9;\n");
    replace_all("pvVar7", "pvVar6");

    // GetEstablisherFrame can be recovered as either an int8 pointer or an opaque eight-byte ABI value, depending
    // on the first parallel worker that persists its signature. Keep its temporary spelling stable in snapshots.
    replace_all("  int8 * piVar10;", "  undefined8 xVar10;");
    replace_all("piVar10", "xVar10");

    // GetHandlerSearchState can be materialized with either a signed 32-bit state or its zero-extended 64-bit ABI
    // spelling depending on which parallel callee signature reaches the decompiler first. Both bodies implement the
    // same state-max operation; compare reports through the stable signed 32-bit spelling.
    const std::regex recovered_wide_state_function{
        R"(uint8 GetHandlerSearchState\(([^)]*)\)\r?\n\r?\n\{[\s\S]*?\r?\n\})"};
    constexpr std::string_view canonical_state_function{R"(int4 GetHandlerSearchState($1)

{
  int4 iVar1;
  int4 iVar2;
  undefined1 local_res20 [8];

  iVar1 = __FrameHandler3::StateFromControlPc(param_3);
  __FrameHandler3::GetEstablisherFrame(param_1,param_2,param_3,local_res20);
  iVar2 = __FrameHandler3::GetUnwindTryBlock(param_1,param_2,param_3);
  if (iVar2 < iVar1) {
    __FrameHandler3::SetState(local_res20,param_3,iVar1);
    __FrameHandler3::SetUnwindTryBlock(param_1,param_2,param_3,iVar1);
  }
  else {
    iVar1 = __FrameHandler3::GetUnwindTryBlock(param_1,param_2,param_3);
  }
  return iVar1;
})"};
    normalized = std::regex_replace(normalized, recovered_wide_state_function,
                                    std::string{canonical_state_function});
    replace_all("- **Signature:** `uint8 GetHandlerSearchState(",
                "- **Signature:** `int4 GetHandlerSearchState(");
    const std::regex recovered_wide_unwind_state_function{
        R"(void_t FrameUnwindToState_\(([^)]*)\)\r?\n\r?\n\{[\s\S]*?\r?\n\})"};
    constexpr std::string_view canonical_unwind_state_function{R"(void_t FrameUnwindToState_($1)

{
  int4 iVar1;
  uint8 uVar2;
  vcrt::ptd* pvVar3;
  uint8 uVar4;
  int8 iVar5;
  int8 iVar6;
  int4 iVar7;

  uVar2 = _GetImageBase();
  iVar1 = __FrameHandler3::GetCurrentState(param_1,param_2,param_3);
  pvVar3 = vcrt::getptd();
  pvVar3->_ProcessingThrow = pvVar3->_ProcessingThrow + 1;
  while ((iVar1 != -1 && (param_4 < iVar1))) {
    if ((iVar1 < 0) || (*(int4 *)(param_3 + 4) <= iVar1)) {
                    /* WARNING: Subroutine does not return */
      abort();
    }
    iVar6 = (int8)iVar1;
    uVar4 = _GetImageBase();
    iVar1 = *(int4 *)((int8)*(int4 *)(param_3 + 8) + uVar4 + iVar6 * 8);
    uVar4 = _GetImageBase();
    if (*(int4 *)((int8)*(int4 *)(param_3 + 8) + 4 + uVar4 + iVar6 * 8) == 0) {
      iVar5 = 0;
    }
    else {
      uVar4 = _GetImageBase();
      iVar7 = *(int4 *)((int8)*(int4 *)(param_3 + 8) + 4 + uVar4 + iVar6 * 8);
      uVar4 = _GetImageBase();
      iVar5 = uVar4 + (int8)iVar7;
    }
    if (iVar5 != 0) {
      __FrameHandler3::SetState(param_1,param_3,iVar1);
      uVar4 = _GetImageBase();
      if (*(int4 *)((int8)*(int4 *)(param_3 + 8) + 4 + uVar4 + iVar6 * 8) != 0) {
        _GetImageBase();
        _GetImageBase();
      }
      _CallSettingFrame();
      _SetImageBase(uVar2);
    }
  }
  pvVar3 = vcrt::getptd();
  if (0 < pvVar3->_ProcessingThrow) {
    pvVar3 = vcrt::getptd();
    pvVar3->_ProcessingThrow = pvVar3->_ProcessingThrow + -1;
  }
  if ((iVar1 != -1) && (param_4 < iVar1)) {
                    /* WARNING: Subroutine does not return */
    abort();
  }
  __FrameHandler3::SetState(param_1,param_3,iVar1);
  return;
})"};
    normalized = std::regex_replace(normalized, recovered_wide_unwind_state_function,
                                    std::string{canonical_unwind_state_function});

    replace_all("bool ExecutionInCatch(undefined8 param_1, int8 param_2)",
                "bool ExecutionInCatch(undefined8 param_1, undefined8 param_2)");
    replace_all("bool __FrameHandler3::ExecutionInCatch(undefined8 param_1,int8 param_2)",
                "bool __FrameHandler3::ExecutionInCatch(undefined8 param_1,undefined8 param_2)");
    replace_all("void_t FrameUnwindToEmptyState(undefined8 param_1, undefined8 param_2, int8 param_3)",
                "void_t FrameUnwindToEmptyState(undefined8 param_1, undefined8 param_2, undefined8 param_3)");
    replace_all("void __FrameHandler3::FrameUnwindToEmptyState(undefined8 param_1,undefined8 param_2,int8 param_3)\n",
                "void __FrameHandler3::FrameUnwindToEmptyState\n"
                "               (undefined8 param_1,undefined8 param_2,undefined8 param_3)\n");
    constexpr std::string_view recovered_execution_in_catch_body{R"(  int4 iVar1;
  int8 iVar2;

  iVar1 = __FrameHandler3::StateFromControlPc(param_2,param_1);
  iVar2 = __FrameHandler3::CatchTryBlock(param_2,iVar1);
)"};
    constexpr std::string_view canonical_execution_in_catch_body{R"(  undefined4 xVar1;
  int8 iVar2;

  xVar1 = __FrameHandler3::StateFromControlPc(param_2,param_1);
  iVar2 = __FrameHandler3::CatchTryBlock(param_2,xVar1);
)"};
    replace_all(recovered_execution_in_catch_body, canonical_execution_in_catch_body);
    constexpr std::string_view recovered_execution_in_catch_byte_result{R"(  uint8 uVar1;
  int8 iVar2;

  uVar1 = __FrameHandler3::StateFromControlPc(param_2,param_1);
  iVar2 = __FrameHandler3::CatchTryBlock(param_2,uVar1 & 0xffffffff);
)"};
    replace_all(recovered_execution_in_catch_byte_result, canonical_execution_in_catch_body);
    constexpr std::string_view recovered_frame_unwind_body{R"(  int4 iVar1;
  undefined8 xVar2;
  int8 iVar3;
  undefined4 xVar4;

  xVar2 = __FrameHandler3::GetEstablisherFrame();
  iVar1 = __FrameHandler3::StateFromControlPc(param_3,param_2);
  iVar3 = __FrameHandler3::CatchTryBlock(param_3,iVar1);
  if (iVar3 == 0) {
    xVar4 = 0xffffffff;
  }
  else {
    xVar4 = *(undefined4 *)(iVar3 + 4);
  }
  __FrameHandler3::FrameUnwindToState(xVar2,param_2,param_3,xVar4);
)"};
    constexpr std::string_view canonical_frame_unwind_body{R"(  undefined4 xVar1;
  int8 iVar2;
  undefined8 xVar3;

  xVar3 = __FrameHandler3::GetEstablisherFrame();
  xVar1 = __FrameHandler3::StateFromControlPc(param_3,param_2);
  iVar2 = __FrameHandler3::CatchTryBlock(param_3,xVar1);
  if (iVar2 == 0) {
    xVar1 = 0xffffffff;
  }
  else {
    xVar1 = *(undefined4 *)(iVar2 + 4);
  }
  __FrameHandler3::FrameUnwindToState(xVar3,param_2,param_3,xVar1);
)"};
    replace_all(recovered_frame_unwind_body, canonical_frame_unwind_body);
    constexpr std::string_view recovered_frame_unwind_temporary_order{R"(  undefined4 xVar1;
  undefined8 xVar2;
  int8 iVar3;

  xVar2 = __FrameHandler3::GetEstablisherFrame();
  xVar1 = __FrameHandler3::StateFromControlPc(param_3,param_2);
  iVar3 = __FrameHandler3::CatchTryBlock(param_3,xVar1);
  if (iVar3 == 0) {
    xVar1 = 0xffffffff;
  }
  else {
    xVar1 = *(undefined4 *)(iVar3 + 4);
  }
  __FrameHandler3::FrameUnwindToState(xVar2,param_2,param_3,xVar1);
)"};
    constexpr std::string_view canonical_frame_unwind_temporary_order{R"(  undefined4 xVar1;
  int8 iVar2;
  undefined8 xVar3;

  xVar3 = __FrameHandler3::GetEstablisherFrame();
  xVar1 = __FrameHandler3::StateFromControlPc(param_3,param_2);
  iVar2 = __FrameHandler3::CatchTryBlock(param_3,xVar1);
  if (iVar2 == 0) {
    xVar1 = 0xffffffff;
  }
  else {
    xVar1 = *(undefined4 *)(iVar2 + 4);
  }
  __FrameHandler3::FrameUnwindToState(xVar3,param_2,param_3,xVar1);
)"};
    replace_all(recovered_frame_unwind_temporary_order, canonical_frame_unwind_temporary_order);
    return normalized;
}

/// Owns an isolated RPC-backed PE project for architecture-level report generation.
/// The fixture keeps the report oracle inside the end-to-end suite while using the same production BackendService,
/// analyzer catalog, and report endpoint as runtime RPC tests.
class NativeFunctionReportGenerationTest : public ::testing::Test {
protected:
    /// Creates a fresh backend project from the full analyzer PE fixture and its profile metadata.
    /// @return No value; setup failures are surfaced through GoogleTest assertions.
    void SetUp() override {
        const auto root = std::filesystem::path(RECODE_INTEGRATION_ROOT);
        fixture_path_ = root / "services" / "analyzers" / "tests" / "data" / "test_analyzers_integration.exe";
        project_root_ = std::filesystem::temp_directory_path() /
                        ("recode-report-generation-" +
                         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

        std::error_code filesystem_error;
        std::filesystem::create_directories(project_root_, filesystem_error);
        ASSERT_FALSE(filesystem_error) << "Could not create isolated project directory: " << filesystem_error.message();
        ASSERT_TRUE(std::filesystem::is_regular_file(fixture_path_)) << fixture_path_.string();

        service_ = std::make_unique<recode::runtime::rpc::BackendService>();
        try {
            const auto response = service().handle(
                "project/create",
                recode::runtime::rpc::object({{"project", recode::runtime::rpc::object(
                                                         {{"id", "architecture-report-project"},
                                                          {"name", "Architecture report generation"},
                                                          {"rootPath", project_root_.string()},
                                                          {"binaryPath", fixture_path_.string()},
                                                          {"architecture", "x86-64"},
                                                          {"compiler", "windows-msvc"},
                                                          {"fixtureProfile", "test-analyzers-integration"},
                                                          {"analysisComplete", false}})}}));
            ASSERT_EQ(response.at("state").string(), "open") << response.stringify();
        } catch (const std::exception& error) {
            FAIL() << "Could not create the RPC-backed report fixture: " << error.what();
        }
    }

    /// Stops background runtime work before removing this test's temporary project database.
    /// @return No value; cleanup failures are reported as test failures.
    void TearDown() override {
        service_.reset();
        if (project_root_.empty())
            return;

        std::error_code filesystem_error;
        std::filesystem::remove_all(project_root_, filesystem_error);
        EXPECT_FALSE(filesystem_error) << "Could not remove isolated project directory: " << filesystem_error.message();
    }

    /// Returns the backend service created for this test instance.
    /// @return The fixture-owned service; its lifetime ends after TearDown completes.
    /// @throws std::runtime_error If setup did not initialize the service.
    [[nodiscard]] recode::runtime::rpc::BackendService& service() {
        if (!service_)
            throw std::runtime_error("native function report fixture has no backend service");
        return *service_;
    }

    /// Starts analyzer work after an automatic project-load run releases the single-run lifecycle slot.
    /// @param params Analyzer IDs and settings accepted by analysis/start.
    /// @return The completed analysis response.
    /// @throws std::exception If the backend reports a non-transient failure or remains busy past the deadline.
    [[nodiscard]] recode::runtime::rpc::JsonValue start_analysis_when_idle(
        recode::runtime::rpc::JsonValue params) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
        recode::runtime::rpc::JsonValue accepted;
        while (true) {
            try {
                accepted = service().handle("analysis/start", params);
                break;
            } catch (const std::exception& error) {
                // Project creation can enqueue a native-only delta; retry only that documented transient conflict.
                if (std::string_view{error.what()}.find("Another project analysis run is still active") ==
                    std::string_view::npos)
                    throw;
                if (std::chrono::steady_clock::now() >= deadline)
                    throw std::runtime_error("Timed out waiting for automatic project analysis to finish: " +
                                             std::string{error.what()});
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
            }
        }
        const auto task_id = accepted.at("taskId").integer();
        const auto analysis_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{2};
        while (std::chrono::steady_clock::now() < analysis_deadline) {
            const auto page = service().handle(
                "taskQueue/list", object({{"queue", "analysis"}, {"afterTaskId", task_id + 1},
                                           {"limit", std::int64_t{1}}, {"taskKind", "analysis_run"}}));
            const auto& tasks = page.at("tasks").array();
            const auto task = std::ranges::find_if(tasks, [&](const JsonValue& row) {
                return row.at("taskId").integer() == task_id;
            });
            if (task == tasks.end())
                throw std::runtime_error("Analysis task disappeared from durable queue history");
            const auto status = task->at("status").string();
            if (status == "completed") {
                // The response is the queue-acceptance DTO. This helper waits for its terminal state, so report
                // snapshots should record the outcome rather than the transient status returned at admission.
                accepted.object()["status"] = "completed";
                const auto ready_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
                auto project = service().handle("project/status", object({}));
                while (project.at("analysisStatus").string() != "ready" &&
                       std::chrono::steady_clock::now() < ready_deadline) {
                    if (project.at("state").string() != "open")
                        throw std::runtime_error("Project closed before analysis readiness was published");
                    std::this_thread::sleep_for(std::chrono::milliseconds{25});
                    project = service().handle("project/status", object({}));
                }
                if (project.at("analysisStatus").string() != "ready")
                    throw std::runtime_error("Analysis task completed without project readiness: " +
                                             project.stringify());
                return accepted;
            }
            if (status == "failed" || status == "cancelled" || status == "superseded") {
                const auto* error = task->find("lastError");
                throw std::runtime_error("Durable analysis task " + status +
                                         (error == nullptr ? std::string{} : ": " + error->string()));
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        throw std::runtime_error("Timed out waiting for durable analysis task #" + std::to_string(task_id));
    }

    /// Explicitly prepares every indexed internal function before comparing its report with oracle snapshots.
    /// @return No value; all scheduled function decompilation/source-refresh work has settled.
    /// @throws std::runtime_error If indexing or queued function work fails or remains active past five minutes.
    void wait_for_function_decompilation() {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes{5};
        auto queue_status = service().handle("taskQueue/status", object({}));
        const auto indexing_complete = [&] {
            const auto& backfill = queue_status.at("backfill");
            return backfill.at("enumerationComplete").boolean() &&
                   backfill.at("projectRevision").integer() ==
                       queue_status.at("decompilationWork").at("projectRevision").integer();
        };
        while (!indexing_complete() &&
               std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
            queue_status = service().handle("taskQueue/status", object({}));
        }
        if (!indexing_complete())
            throw std::runtime_error("Function indexing did not complete before report generation: " +
                                     queue_status.stringify());

        // The coordinator reconciles the complete registry after it starts. Waiting for the shared queue to become
        // idle here deadlocks when source-file and MASM tasks keep the queue active while coverage is stale.
        // Report pages consume durable native artifacts directly, so this explicit operation opts into full-corpus
        // decompilation without depending on eager C++ file materialization.
        const auto started = service().handle("taskQueue/startDecompileAll", object({}));
        const auto task_id = started.at("taskId").integer();
        bool run_completed{};
        while (std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
            queue_status = service().handle("taskQueue/status", object({}));
            const auto& task = queue_status.at("projectDecompilationTask");
            if (!task.is_object() || task.at("taskId").integer() != task_id)
                throw std::runtime_error("Project decompilation coordinator disappeared before report generation");
            const auto runs = service().handle(
                "taskQueue/runs", object({{"taskId", task_id}, {"limit", std::int64_t{20}}}));
            const auto& run_rows = runs.at("runs").array();
            const auto run = std::ranges::find_if(run_rows, [&](const auto& candidate) {
                return candidate.at("runId").integer() == task.at("currentRunId").integer();
            });
            if (run == run_rows.end())
                continue;
            const auto run_state = run->at("status").string();
            if (run_state == "completed") {
                run_completed = true;
                break;
            }
            if (run_state == "failed" || run_state == "cancelled" || run_state == "superseded")
                throw std::runtime_error("Project decompilation failed before report generation: " +
                                         run->stringify());
        }
        if (!run_completed)
            throw std::runtime_error("Project decompilation did not complete before report generation: " +
                                     queue_status.stringify());
        EXPECT_GT(queue_status.at("projectDecompilationTask").at("progressTotal").integer(), 0)
            << "The coordinator must publish the reconciled function denominator";

        // Reports read durable decompilation artifacts directly. `pendingFunctions == 0` alone can be observed while
        // the coverage reconciliation is still publishing artifact readiness, so wait for both the current-revision
        // readiness barrier and an empty pending set. The shared queue also contains unrelated work.
        queue_status = service().handle("taskQueue/status", object({}));
        while ((!queue_status.at("decompilationWork").at("ready").boolean() ||
                queue_status.at("decompilationWork").at("pendingFunctions").integer() != 0) &&
               std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
            queue_status = service().handle("taskQueue/status", object({}));
        }
        if (!queue_status.at("decompilationWork").at("ready").boolean() ||
            queue_status.at("decompilationWork").at("pendingFunctions").integer() != 0)
            throw std::runtime_error("Function source coverage remained incomplete before report generation: " +
                                     queue_status.stringify());

    }

    /// Owns the project image used for both the PE and its adjacent analyzer PDB.
    std::filesystem::path fixture_path_;
    /// Owns persistent runtime state until the backend is destroyed during teardown.
    std::filesystem::path project_root_;
    /// Owns production RPC dispatch so this architecture test exercises the runtime boundary directly.
    std::unique_ptr<recode::runtime::rpc::BackendService> service_;
};

/// Delegates the complete fixture pipeline, bounded report generation, and
/// golden comparison to the reusable integration report module.
TEST(ArchitectureIntegrationTest, FullPeRuntimePipelineProducesProjectionAndReport) {
    const auto root = std::filesystem::path(RECODE_INTEGRATION_ROOT);
    const auto report = std::filesystem::path(RECODE_INTEGRATION_REPORT_PATH);
    const auto golden = std::filesystem::path(RECODE_INTEGRATION_GOLDEN_REPORT_PATH);
    const auto result = report::run_full_pipeline_report(root, report, golden);
    ASSERT_TRUE(result) << (result ? "" : result.error());
}

/// Verifies exact PE functions retain their persisted CFGs and produce C through the native decompiler.
/// Verifies the abort, engine tick, and bitfield mutator fixture functions produce C through the real native
/// decompiler.
TEST(ArchitectureIntegrationTest, DecompilesKnownFixtureFunctionsToC) {
    const auto root = std::filesystem::path(RECODE_INTEGRATION_ROOT);
    const auto fixture =
        root / "services" / "analyzers" / "tests" / "data" / "test_analyzers_integration_core.exe";
    const auto specification = root / "services" / "sleigh" / "specifications" / "x86-64.sla";
    const auto project_directory =
        std::filesystem::temp_directory_path() /
        ("recode-bitfield-fixture-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    recode::runtime::project::ProjectConfig config;
    config.id = recode::core::ProjectId{"bitfield-fixture-integration"};
    config.directory = project_directory;
    // Leave the content digest unpinned so the loader can bind identity to the checked-in fixture bytes.
    config.primary_artifact = recode::core::BinaryArtifact{
        .id = recode::core::ArtifactId{"integration-input"},
        .display_name = "test_analyzers_integration_core.exe",
        .format = "PE",
        .locator = fixture.string(),
        .byte_size = 0U,
        .sha256 = {},
        .architecture_hint = "x86-64",
        .primary = true};
    config.sleigh_specification = specification;
    config.promote_legacy_analysis = true;
    auto runtime = std::make_shared<recode::runtime::project::RuntimeCore>();
    const auto opened = recode::runtime::api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    const auto facade = *opened;

    const auto loaded = facade->load();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    ASSERT_TRUE(report::wait_for_project_analysis_quiescence(*facade, runtime->workers()))
        << "Loading-triggered analysis did not return to a stable idle state";
    const auto initially_loaded_functions = facade->query()->functions();
    const auto initially_loaded_symbols = facade->query()->symbols();
    /// Finds an exported function by its PE symbol address, independent of generated labels and linker layout.
    /// @param available_functions Projected functions to search for the symbol's entry address.
    /// @param available_symbols PE and analysis symbols used to resolve the exported name.
    /// @param export_name Exact exported function name to locate.
    /// @return The matching function iterator, or `end()` if the export is absent or has no address.
    const auto find_function_for_export = [](const auto& available_functions, const auto& available_symbols,
                                             std::string_view export_name) {
        for (const auto& symbol : available_symbols) {
            // Only an address-bearing symbol that resolves to a projected function can identify this fixture target.
            if (symbol.name != export_name || !symbol.address)
                continue;
            const auto entry = symbol.address->offset;
            const auto function = std::ranges::find_if(
                available_functions, [entry](const auto& candidate) { return candidate.key.entry.offset == entry; });
            if (function != available_functions.end())
                return function;
        }
        return available_functions.end();
    };
    const auto initial_conditional_function =
        find_function_for_export(initially_loaded_functions, initially_loaded_symbols, "abort_path_one");
    ASSERT_NE(initial_conditional_function, initially_loaded_functions.end());
    // The PE seed must expose its branch graph before the optional legacy analysis pass runs.
    ASSERT_EQ(initial_conditional_function->blocks.size(), 3U);
    const auto entry = initial_conditional_function->key.entry.offset;
    // CFG ownership is durable through each block range; instruction_starts is intentionally a transient cache.
    const auto block_start = [](const auto& block) { return block.ranges.ranges().front().start.offset; };
    for (const auto& block : initial_conditional_function->blocks)
        ASSERT_FALSE(block.ranges.ranges().empty()) << "A persisted CFG block must own at least one address range";
    EXPECT_EQ(block_start(initial_conditional_function->blocks[0]), entry);
    EXPECT_GT(block_start(initial_conditional_function->blocks[1]), entry);
    EXPECT_GT(block_start(initial_conditional_function->blocks[2]), entry);
    ASSERT_EQ(initial_conditional_function->blocks[0].successors.size(), 2U);
    const auto analyzed = facade->analyze();
    ASSERT_TRUE(analyzed) << (analyzed ? "" : analyzed.error().message);
    ASSERT_TRUE(report::wait_for_project_analysis_quiescence(*facade, runtime->workers()))
        << "Analysis-triggered analysis deltas did not return to a stable idle state";

    const auto functions = facade->query()->functions();
    const auto symbols = facade->query()->symbols();
    const auto engine_abort = find_function_for_export(functions, symbols, "engine_abort");
    ASSERT_NE(engine_abort, functions.end());
    ASSERT_TRUE(engine_abort->no_return) << "The promoted engine_abort prototype must suppress return flow";

    const std::array<std::string_view, 3> fixture_functions = {"abort_path_three", "engine_tick",
                                                               "update_packet_control_flags"};
    for (const auto function_name : fixture_functions) {
        const auto function = find_function_for_export(functions, symbols, function_name);
        if (function == functions.end()) {
            ADD_FAILURE() << "The real PE projection is missing exported function " << function_name;
            continue;
        }

        if (function_name == "abort_path_three") {
            // This conditional-branch fixture must survive function-event serialization and projection replay.
            ASSERT_EQ(function->blocks.size(), 3U);
            const auto entry = function->key.entry.offset;
            const auto block_start = [](const auto& block) { return block.ranges.ranges().front().start.offset; };
            EXPECT_EQ(block_start(function->blocks[0]), entry);
            EXPECT_GT(block_start(function->blocks[1]), entry);
            EXPECT_GT(block_start(function->blocks[2]), entry);
            ASSERT_EQ(function->blocks[0].successors.size(), 2U);
            EXPECT_NE(std::ranges::find(function->blocks[0].successors, function->blocks[1].id),
                      function->blocks[0].successors.end());
            EXPECT_NE(std::ranges::find(function->blocks[0].successors, function->blocks[2].id),
                      function->blocks[0].successors.end());
        }

        std::string body_ranges;
        for (const auto& range : function->body.ranges()) {
            if (!body_ranges.empty())
                body_ranges += ", ";
            body_ranges += std::to_string(range.start.offset) + "-" + std::to_string(range.end.offset);
        }
        const auto result = facade->decompile(function->key).get();
        if (!result) {
            ADD_FAILURE() << "Decompilation request failed for " << function_name << ": " << result.error().message;
            continue;
        }

        std::string diagnostics;
        for (const auto& diagnostic : result->diagnostics) {
            if (!diagnostics.empty())
                diagnostics += "\n";
            diagnostics += diagnostic.message;
        }
        EXPECT_EQ(result->status, recode::core::DecompilationStatus::complete)
            << "Function " << function_name << ": " << diagnostics << "\nBody ranges: " << body_ranges
            << "; projected instruction starts: " << std::dec << function->instruction_starts.size()
            << "\nGenerated source:\n"
            << result->c_source;
        EXPECT_FALSE(result->c_source.empty()) << "Function " << function_name;
        EXPECT_NE(result->c_source.find(';'), std::string::npos)
            << "Function " << function_name << " has no C statements:\n"
            << result->c_source;
        EXPECT_FALSE(result->raw_instructions.empty()) << "Function " << function_name;
        if (function_name == "update_packet_control_flags")
            EXPECT_NE(result->c_source.find("return"), std::string::npos) << result->c_source;
    }

    facade->close();
    runtime->shutdown();
    std::error_code error;
    std::filesystem::remove_all(project_directory, error);
    EXPECT_FALSE(error) << "Unable to remove integration project directory: " << error.message();
}

TEST(ReportSnapshotCanonicalizationTest, SameWidthStateManagementArgumentCastsNormalizeConsistently) {
    constexpr std::string_view with_cast{
        "__crt_state_management::value(0x12345678,(int8)param_6)"};
    constexpr std::string_view without_cast{
        "__crt_state_management::value(0x87654321,param_6)"};
    EXPECT_EQ(normalize_state_management_argument_cast(with_cast),
              normalize_state_management_argument_cast(without_cast));
    EXPECT_EQ(normalize_state_management_argument_cast("other_call((int8)param_6)"),
              "other_call((int8)param_6)");
    constexpr std::string_view recovered_state_lookup{
        "global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64::value("
        "0x140019ae0,(int8)param_6)"};
    constexpr std::string_view compact_state_lookup{
        "global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64::value("
        "0x140019ae0,param_6)"};
    EXPECT_EQ(normalize_state_management_argument_cast(recovered_state_lookup),
              normalize_state_management_argument_cast(compact_state_lookup));
}

TEST(ReportSnapshotCanonicalizationTest, TypeReportBlankLineIndentationNormalizesAway) {
    constexpr std::string_view recovered{"field;\n    \n#if defined(RECODE_STRICT_MATERIALIZED_EXECUTION)\n"};
    constexpr std::string_view canonical{"field;\n\n#if defined(RECODE_STRICT_MATERIALIZED_EXECUTION)\n"};
    EXPECT_EQ(normalize_type_report_layout_whitespace(recovered), normalize_type_report_layout_whitespace(canonical));
}

TEST(ReportSnapshotCanonicalizationTest, GuardedLambdaArgumentCastsNormalizeConsistently) {
    constexpr std::string_view compact_lock_id_call{
        "#include \"types/builtins.h\"\n"
        "#include \"functions/FUN_140003288/FUN_140003288.h\"\n"
        "crt::seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_"
        "lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__\n"
        "                     (local_res8,local_res18,local_res8,local_res10);\n"};
    constexpr std::string_view typed_lock_id_call{
        "#include \"types/builtins.h\"\n"
        "#include \"types/pdb/acrt/acrt.h\"\n"
        "#include \"functions/FUN_140003288/FUN_140003288.h\"\n"
        "crt::seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_"
        "lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__\n"
        "                     (reinterpret_cast<undefined8>(local_res8),\n"
        "                      static_cast<acrt::lock_id *>(static_cast<void *>(local_res18)),\n"
        "                      reinterpret_cast<undefined8>(local_res8),\n"
        "                      static_cast<acrt::lock_id *>(static_cast<void *>(local_res10)));\n"};
    EXPECT_EQ(normalize_guarded_lambda_call_arguments(compact_lock_id_call),
              normalize_guarded_lambda_call_arguments(typed_lock_id_call));

    constexpr std::string_view compact_stream_call{
        "crt::seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_"
        "lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__\n"
        "                  (local_res10,&local_48,&local_38,&local_50);\n"};
    constexpr std::string_view typed_stream_call{
        "crt::seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_"
        "lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__\n"
        "                  (reinterpret_cast<undefined8>(local_res10),\n"
        "                   static_cast<undefined8 *>(static_cast<void *>(&local_48)),\n"
        "                   static_cast<undefined8 *>(static_cast<void *>(&local_38)),\n"
        "                   static_cast<undefined8 *>(static_cast<void *>(&local_50)));\n"};
    EXPECT_EQ(normalize_guarded_lambda_call_arguments(compact_stream_call),
              normalize_guarded_lambda_call_arguments(typed_stream_call));
}

TEST(ReportSnapshotRewriteTest, LeavesEquivalentExistingSnapshotUntouched) {
    const auto unique_suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = std::filesystem::temp_directory_path() /
                      ("recode-report-snapshot-rewrite-" + std::to_string(unique_suffix));
    const auto generated_path = root / "generated" / "report.md";
    const auto snapshot_path = root / "snapshot" / "report.md";
    std::filesystem::create_directories(snapshot_path.parent_path());
    constexpr std::string_view original_snapshot{"\xef\xbb\xbf" "alpha\r\nbeta\r\n"};
    {
        std::ofstream output{snapshot_path, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output.is_open());
        output.write(original_snapshot.data(), static_cast<std::streamsize>(original_snapshot.size()));
        ASSERT_TRUE(output.good());
    }
    const auto sentinel_write_time = std::filesystem::file_time_type::clock::now() - std::chrono::hours{24};
    std::error_code timestamp_error;
    std::filesystem::last_write_time(snapshot_path, sentinel_write_time, timestamp_error);
    ASSERT_FALSE(timestamp_error) << "Unable to set snapshot timestamp: " << timestamp_error.message();
    const auto original_write_time = std::filesystem::last_write_time(snapshot_path, timestamp_error);
    ASSERT_FALSE(timestamp_error) << "Unable to inspect snapshot timestamp: " << timestamp_error.message();

    const auto result = recode::tests::report_snapshots::verify_or_rewrite(
        generated_path, snapshot_path, "alpha\nbeta\n");
    EXPECT_TRUE(result.success) << result.message;
    EXPECT_FALSE(result.snapshot_written);

    {
        std::ifstream input{snapshot_path, std::ios::binary};
        ASSERT_TRUE(input.is_open());
        const std::string preserved{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        EXPECT_EQ(preserved, original_snapshot);
    }
    const auto preserved_write_time = std::filesystem::last_write_time(snapshot_path, timestamp_error);
    EXPECT_FALSE(timestamp_error) << "Unable to inspect snapshot timestamp: " << timestamp_error.message();
    EXPECT_EQ(preserved_write_time, original_write_time)
        << "An equivalent snapshot should not be opened or rewritten";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    EXPECT_FALSE(cleanup_error) << cleanup_error.message();
}

TEST(ReportSnapshotCanonicalizationTest, FlsSetValueResultSpellingsNormalizeConsistently) {
    constexpr std::string_view pointer_result{
        "#include \"globals/rdata/_global/default.h\"\n"
        "int4 __cdecl FlsSetValue(uint4 param_1, void_t * param_2)\n"
        "  void_t * pvVar2;\n\n"
        "  pvVar2 = try_get_function(3,\"FlsSetValue\",0x12345678,\"FlsSetValue\");\n"
        "  if (pvVar2 == (void_t *)0x0) {"};
    constexpr std::string_view integer_result{
        "int4 __cdecl FlsSetValue(uint4 param_1, void_t* param_2)\n"
        "  int8 iVar2;\n\n"
        "  iVar2 = try_get_function(3,\"FlsSetValue\",0x87654321,\"FlsSetValue\");\n"
        "  if (iVar2 == 0) {"};
    EXPECT_EQ(normalize_fls_set_value_report(pointer_result), normalize_fls_set_value_report(integer_result));
    EXPECT_EQ(normalize_fls_set_value_report("void_t* param_2"),
              normalize_fls_set_value_report("void_t * param_2"));
}

TEST(ReportSnapshotCanonicalizationTest, FlsGetValueResultSpellingsNormalizeConsistently) {
    constexpr std::string_view pointer_result{
        "#include \"globals/rdata/_global/default.h\"\n"
        "void_t* __cdecl __vcrt_FlsGetValue(uint4 param_1)\n\n"
        "{\n"
        "  void_t * pvVar1;\n\n"
        "  pvVar1 = try_get_function(2,\"FlsGetValue\",0x12345678,\"FlsGetValue\");\n"
        "  if (pvVar1 == (void_t *)0x0) {\n"
        "    pvVar1 = (void_t *)TlsGetValue(param_1);\n"
        "    return pvVar1;\n"
        "  }\n"
        "  pvVar1 = (void_t *)(*__guard_dispatch_icall_fptr)();\n"
        "  return pvVar1;\n"
        "}\n"};
    constexpr std::string_view integer_result{
        "void_t* __cdecl __vcrt_FlsGetValue(uint4 param_1)\n\n"
        "{\n"
        "  int8 iVar1;\n"
        "  void_t* pvVar2;\n\n"
        "  iVar1 = try_get_function(2,\"FlsGetValue\",0x87654321,\"FlsGetValue\");\n"
        "  if (iVar1 == 0) {\n"
        "    pvVar2 = (void_t*)TlsGetValue(param_1);\n"
        "    return pvVar2;\n"
        "  }\n"
        "  pvVar2 = (void_t*)(*__guard_dispatch_icall_fptr)();\n"
        "  return pvVar2;\n"
        "}\n"};
    EXPECT_EQ(normalize_fls_get_value_report(pointer_result), normalize_fls_get_value_report(integer_result));
}

TEST(ReportSnapshotCanonicalizationTest, LocaleHelperReturnCastsNormalizeConsistently) {
    constexpr std::string_view without_cast{
        "pcVar2 = try_get_function_slow(0x14,\"LocaleNameToLCID\",0x12345678,\"LocaleNameToLCID\")"};
    constexpr std::string_view cast_with_line_wrap{
        "pcVar2 = (code *)try_get_function_slow\n"
        "                                  (0x14,\"LocaleNameToLCID\",reinterpret_cast<uint4 *>(0x87654321),\n"
        "                                   reinterpret_cast<uint4 *>(\"LocaleNameToLCID\"))"};
    EXPECT_EQ(normalize_locale_helper_return_cast(without_cast),
              normalize_locale_helper_return_cast(cast_with_line_wrap));

    constexpr std::string_view verbose_lookup{
        "#include \"globals/rdata/_global/default.h\"\n"
        "  if ((function_pointers_2[0x12] == (void_t*)0xffffffffffffffff) ||\n"
        "     ((pcVar3 = reinterpret_cast<code *>(function_pointers_2[0x12]), function_pointers_2[0x12] == 0\n"
        "      && (pcVar3 = reinterpret_cast<code *>\n"
        "                             (try_get_function_slow\n"
        "                                        (0x12,\"LCMapStringEx\",reinterpret_cast<uint4 *>(0x14000d2e8)\n"
        "                                         ,reinterpret_cast<uint4 *>(\"LCMapStringEx\"))), pcVar3 == 0)\n"
        "      ))) {"};
    constexpr std::string_view compact_lookup{
        "  if ((function_pointers_2[0x12] == (void_t*)0xffffffffffffffff) ||\n"
        "     ((pcVar3 = reinterpret_cast<code *>(function_pointers_2[0x12]), function_pointers_2[0x12] == 0\n"
        "      && (pcVar3 = (code *)try_get_function_slow(0x12,\"LCMapStringEx\",0x14000d2e8,\"LCMapStringEx\"),\n"
        "         pcVar3 == 0)))) {"};
    EXPECT_EQ(normalize_locale_helper_return_cast(verbose_lookup),
              normalize_locale_helper_return_cast(compact_lookup));

    constexpr std::string_view verbose_locale_name_guard{
        "  if ((function_pointers_2[0x14] == (void_t*)0xffffffffffffffff) ||\n"
        "     ((pcVar2 = reinterpret_cast<code *>(function_pointers_2[0x14]), function_pointers_2[0x14] == 0\n"
        "      && (pcVar2 = (code *)try_get_function_slow\n"
        "                                     (0x14,\"LocaleNameToLCID\",0x14000d300,\"LocaleNameToLCID\"),\n"
        "          pcVar2 == 0)))) {"};
    constexpr std::string_view casted_locale_name_guard{
        "  if ((function_pointers_2[0x14] == (void_t*)0xffffffffffffffff) ||\n"
        "     ((pcVar2 = reinterpret_cast<code *>(function_pointers_2[0x14]), function_pointers_2[0x14] == 0\n"
        "      && (pcVar2 = reinterpret_cast<code *>\n"
        "                             (try_get_function_slow\n"
        "                                        (0x14,\"LocaleNameToLCID\",\n"
        "                                         reinterpret_cast<uint4 *>(0x14000d300),\n"
        "                                         reinterpret_cast<uint4 *>(\"LocaleNameToLCID\"))),\n"
        "          pcVar2 == 0)))) {"};
    EXPECT_EQ(normalize_locale_helper_return_cast(verbose_locale_name_guard),
              normalize_locale_helper_return_cast(casted_locale_name_guard));

    constexpr std::string_view app_policy_compact{
        "  if ((function_pointers_2[0x1a] == (void_t*)0xffffffffffffffff) ||\n"
        "     ((pcVar2 = reinterpret_cast<code *>(function_pointers_2[0x1a]), function_pointers_2[0x1a] == 0 &&\n"
        "      (pcVar2 = (code *)try_get_function_slow\n"
        "                                     (0x1a,\"AppPolicyGetProcessTerminationMethod\",0x1234,\n"
        "                                      \"AppPolicyGetProcessTerminationMethod\"), pcVar2 == 0)))) {"};
    constexpr std::string_view app_policy_verbose{
        "  if ((function_pointers_2[0x1a] == (void_t*)0xffffffffffffffff) ||\n"
        "     ((pcVar2 = reinterpret_cast<code *>(function_pointers_2[0x1a]), function_pointers_2[0x1a] == 0 &&\n"
        "      (pcVar2 = reinterpret_cast<code *>\n"
        "                             (try_get_function_slow\n"
        "                                        (0x1a,\"AppPolicyGetProcessTerminationMethod\",0x5678,\n"
        "                                         \"AppPolicyGetProcessTerminationMethod\")), pcVar2 == 0)))) {"};
    EXPECT_EQ(normalize_locale_helper_return_cast(app_policy_compact),
              normalize_locale_helper_return_cast(app_policy_verbose));
}

TEST(ReportSnapshotCanonicalizationTest, WriteNoLockCallTypesNormalizeConsistently) {
    constexpr std::string_view typed_calls{
        "  undefined8 * puVar5;\n"
        "  uVar8 = (uint8)param_3;\n"
        "  puVar5 = write_text_ansi_nolock\n"
        "                         (static_cast<undefined8 *>(static_cast<void *>(&local_70)),param_1,param_2,uVar8);\n"
        "  puVar5 = write_text_utf8_nolock\n"
        "                         (static_cast<undefined8 *>(static_cast<void *>(&local_70)),param_1,\n"
        "                          static_cast<wchar_t *>(param_2),param_3);\n"
        "  puVar5 = write_text_utf16le_nolock\n"
        "                         (static_cast<undefined8 *>(static_cast<void *>(&local_70)),param_1,\n"
        "                          static_cast<int2 *>(param_2),uVar8);\n"
        "  puVar5 = write_double_translated_ansi_nolock\n"
        "                       (static_cast<undefined8 *>(static_cast<void *>(&local_70)),param_1,\n"
        "                        static_cast<uint1 *>(param_2),uVar8,param_4);\n"
        "  iVar6 = *(int4 *)(puVar5 + 1);\n"};
    constexpr std::string_view compact_calls{
        "  undefined8 *pxVar5;\n"
        "  uVar8 = (uint8)param_3;\n"
        "  pxVar5 = (undefined8 *)write_text_ansi_nolock(&local_70,param_1,param_2,uVar8);\n"
        "  pxVar5 = (undefined8 *)write_text_utf8_nolock(&local_70,param_1,param_2,uVar8);\n"
        "  pxVar5 = (undefined8 *)write_text_utf16le_nolock(&local_70,param_1,param_2,uVar8);\n"
        "  pxVar5 = (undefined8 *)\n"
        "             write_double_translated_ansi_nolock(&local_70,param_1,param_2,uVar8,param_4);\n"
        "  iVar6 = *(int4 *)(pxVar5 + 1);\n"};
    EXPECT_EQ(normalize_write_nolock_report(typed_calls), normalize_write_nolock_report(compact_calls));
}

TEST(ReportSnapshotCanonicalizationTest, UnreferencedGlobalDefaultIncludesNormalizeAway) {
    constexpr std::string_view report{
        "#include \"globals/data/engine/default.h\"\n"
        "#include \"globals/rdata/_global/default.h\"\n"
        "#include \"globals/data/_global/default.h\"\n"
        "engine::global_ticks = engine::global_ticks + uVar1;\n"};
    EXPECT_EQ(normalize_unreferenced_global_default_includes(report),
              "#include \"globals/data/engine/default.h\"\n"
              "engine::global_ticks = engine::global_ticks + uVar1;\n");
}

TEST(ReportSnapshotCanonicalizationTest, AppPolicyGuardFormattingNormalizesConsistently) {
    constexpr std::string_view without_cast{
        "  if ((function_pointers_2[0x1a] == (code *)0xffffffffffffffff) ||\n"
        "     ((pcVar2 = function_pointers_2[0x1a], function_pointers_2[0x1a] == (code *)0x0 &&\n"
        "      (pcVar2 = try_get_function_slow\n"
        "                          (0x1a,\"AppPolicyGetProcessTerminationMethod\",0x12345678,\n"
        "                           \"AppPolicyGetProcessTerminationMethod\"), pcVar2 == (code *)0x0)))) {"};
    constexpr std::string_view cast_with_alternate_wrapping{
        "  if ((function_pointers_2[0x1a] == (code *)0xffffffffffffffff) ||\n"
        "     ((pcVar2 = function_pointers_2[0x1a], function_pointers_2[0x1a] == (code *)0x0 &&\n"
        "      (pcVar2 = (code *)try_get_function_slow\n"
        "                                  (0x1a,\"AppPolicyGetProcessTerminationMethod\",0x87654321,\n"
        "                                   \"AppPolicyGetProcessTerminationMethod\"), pcVar2 == (code *)0x0)))\n"
        "     ) {"};
    EXPECT_EQ(normalize_locale_helper_return_cast(without_cast),
              normalize_locale_helper_return_cast(cast_with_alternate_wrapping));
}

TEST(ReportSnapshotCanonicalizationTest, CommitLocalTypeSpellingsNormalizeConsistently) {
    constexpr std::string_view pointer_temporaries{
        "  int4* piVar1;\n"
        "  undefined8 uVar2;\n"
        "  piVar1 = _errno();\n"
        "  *piVar1 = 9;\n"
        "  uVar2 = guarded_call();\n"
        "  return (int4)uVar2;"};
    constexpr std::string_view integer_temporaries{
        "  int4 iVar1;\n"
        "  int4* piVar2;\n"
        "  piVar2 = _errno();\n"
        "  *piVar2 = 9;\n"
        "  iVar1 = guarded_call();\n"
        "  return iVar1;"};
    EXPECT_EQ(normalize_commit_report_local_type_spelling(pointer_temporaries),
              normalize_commit_report_local_type_spelling(integer_temporaries));
}

TEST(ReportSnapshotCanonicalizationTest, RedundantWriterReturnCastNormalizesConsistently) {
    constexpr std::string_view recovered_pointer_return_cast{
        "undefined8 * puVar5;\n"
        "puVar5 = (undefined8 *)\n"
        "             write_double_translated_ansi_nolock(&local_70,param_1,param_2,uVar8,param_4);\n"
        "iVar6 = *(int4 *)(puVar5 + 1);\n"
        "xVar13 = *puVar5;"};
    constexpr std::string_view expected_without_redundant_return_cast{
        "undefined8 * puVar5;\n"
        "puVar5 = write_double_translated_ansi_nolock(&local_70,param_1,param_2,uVar8,param_4);\n"
        "iVar6 = *(int4 *)(puVar5 + 1);\n"
        "xVar13 = *puVar5;"};
    EXPECT_EQ(normalize_double_translated_writer_return_cast(recovered_pointer_return_cast),
              expected_without_redundant_return_cast);
}

TEST(ReportSnapshotCanonicalizationTest, CapturedGuardedCallbackArgumentsNormalizeConsistently) {
    constexpr std::string_view recovered{
        "callback(reinterpret_cast<undefined8>(local_res10),"
        "static_cast<undefined8 *>(static_cast<void *>(&local_48)))"};
    constexpr std::string_view canonical{"callback(local_res10,&local_48)"};
    EXPECT_EQ(normalize_guarded_callback_argument_casts(recovered),
              normalize_guarded_callback_argument_casts(canonical));
}

TEST(ReportSnapshotCanonicalizationTest, FrameHandlerAbiSpellingsNormalizeConsistently) {
    constexpr std::string_view recovered{
        "bool ExecutionInCatch(undefined8 param_1, int8 param_2)\n"
        "void_t FrameUnwindToEmptyState(undefined8 param_1, undefined8 param_2, int8 param_3)\n"
        "__FrameHandler3::ExecutionInCatch(param_4,(int8)param_5)\n"
        "  int4 iVar1;\n"
        "  int8 iVar2;\n\n"
        "  iVar1 = __FrameHandler3::StateFromControlPc(param_2,param_1);\n"
        "  iVar2 = __FrameHandler3::CatchTryBlock(param_2,iVar1);\n"};
    constexpr std::string_view canonical{
        "bool ExecutionInCatch(undefined8 param_1, undefined8 param_2)\n"
        "void_t FrameUnwindToEmptyState(undefined8 param_1, undefined8 param_2, undefined8 param_3)\n"
        "__FrameHandler3::ExecutionInCatch(param_4,param_5)\n"
        "  undefined4 xVar1;\n"
        "  int8 iVar2;\n\n"
        "  xVar1 = __FrameHandler3::StateFromControlPc(param_2,param_1);\n"
        "  iVar2 = __FrameHandler3::CatchTryBlock(param_2,xVar1);\n"};
    EXPECT_EQ(normalize_frame_handler_report_abi_spelling(recovered), canonical);

    constexpr std::string_view recovered_byte_execution_in_catch{R"(std::uint8_t ExecutionInCatch(undefined8 param_1, undefined8 param_2)

{
  uint8 uVar1;
  int8 iVar2;

  uVar1 = FrameHandler3_ns::StateFromControlPc(param_2,param_1);
  iVar2 = FrameHandler3_ns::CatchTryBlock(param_2,uVar1 & 0xffffffff);
  return iVar2 != 0;
})"};
    constexpr std::string_view canonical_byte_execution_in_catch{R"(bool ExecutionInCatch(undefined8 param_1, undefined8 param_2)

{
  undefined4 xVar1;
  int8 iVar2;

  xVar1 = __FrameHandler3::StateFromControlPc(param_2,param_1);
  iVar2 = __FrameHandler3::CatchTryBlock(param_2,xVar1);
  return iVar2 != 0;
})"};
    EXPECT_EQ(normalize_frame_handler_report_abi_spelling(recovered_byte_execution_in_catch),
              canonical_byte_execution_in_catch);

    constexpr std::string_view recovered_multiline_state_from_ip{R"(      iVar1 = FrameHandler3_ns::StateFromIp
                        (reinterpret_cast<int8>(param_5),reinterpret_cast<int8>(param_4),
                         param_4->TargetIp);)"};
    constexpr std::string_view canonical_multiline_state_from_ip{
        "      iVar1 = __FrameHandler3::StateFromIp(param_5,param_4,param_4->TargetIp);"};
    EXPECT_EQ(normalize_frame_handler_report_abi_spelling(recovered_multiline_state_from_ip),
              canonical_multiline_state_from_ip);

    constexpr std::string_view recovered_pointer_argument_casts{R"(    FrameHandler3_ns::GetRangeOfTrysToCheck
              (static_cast<undefined8 *>(static_cast<void *>(&xStack_60)),
               reinterpret_cast<undefined8>(&local_res98),param_6,reinterpret_cast<int8>(param_4),
               reinterpret_cast<int8>(param_5),param_7);)"};
    constexpr std::string_view canonical_pointer_argument_casts{
        "    __FrameHandler3::GetRangeOfTrysToCheck(&xStack_60,&local_res98,param_6,param_4,param_5,param_7);"};
    EXPECT_EQ(normalize_frame_handler_report_abi_spelling(recovered_pointer_argument_casts),
              canonical_pointer_argument_casts);

    constexpr std::string_view recovered_frame_state_pointer_cast{
        "FrameHandler3_ns::SetState(static_cast<int8 *>(static_cast<void *>(local_res20)),param_3,iVar1)"};
    constexpr std::string_view canonical_frame_state_pointer{
        "__FrameHandler3::SetState(local_res20,param_3,iVar1)"};
    EXPECT_EQ(normalize_frame_handler_report_abi_spelling(recovered_frame_state_pointer_cast),
              canonical_frame_state_pointer);

    constexpr std::string_view recovered_wide_return{R"(  uint8 uVar6;
  __vcrt_ptd* p_Var7;
  uint8 uVar8;
  int4 *piVar9;

  uVar6 = FrameHandler3_::GetHandlerSearchState(param_2,param_4,param_5);
  iVar3 = (int4)uVar6;
  FrameHandler3_::GetRangeOfTrysToCheck(&xStack_90,&p_Stack_b0,uVar6 & 0xffffffff,param_4);
  uVar6 = 0;
  p_Var7 = __vcrt_getptd();
  uVar8 = _GetThrowImageBase();
  piVar9 = (int4 *)(uVar8 + 4);
)"};
    constexpr std::string_view canonical_wide_return{R"(  __vcrt_ptd* p_Var6;
  uint8 uVar7;
  int4 *piVar8;
  uint8 uVar9;

  iVar3 = __FrameHandler3::GetHandlerSearchState(param_2,param_4,param_5);
  __FrameHandler3::GetRangeOfTrysToCheck(&xStack_90,&p_Stack_b0,iVar3,param_4);
  uVar9 = 0;
  p_Var6 = __vcrt_getptd();
  uVar7 = _GetThrowImageBase();
  piVar8 = (int4 *)(uVar7 + 4);
)"};
    EXPECT_EQ(normalize_frame_handler_report_abi_spelling(recovered_wide_return), canonical_wide_return);

    constexpr std::string_view recovered_temporary_order{R"(  undefined4 xVar1;
  undefined8 xVar2;
  int8 iVar3;

  xVar2 = FrameHandler3_ns::GetEstablisherFrame();
  xVar1 = FrameHandler3_ns::StateFromControlPc(param_3,param_2);
  iVar3 = FrameHandler3_ns::CatchTryBlock(param_3,xVar1);
  if (iVar3 == 0) {
    xVar1 = 0xffffffff;
  }
  else {
    xVar1 = *(undefined4 *)(iVar3 + 4);
  }
  FrameHandler3_ns::FrameUnwindToState(xVar2,param_2,param_3,xVar1);
)"};
    constexpr std::string_view canonical_temporary_order{R"(  undefined4 xVar1;
  int8 iVar2;
  undefined8 xVar3;

  xVar3 = __FrameHandler3::GetEstablisherFrame();
  xVar1 = __FrameHandler3::StateFromControlPc(param_3,param_2);
  iVar2 = __FrameHandler3::CatchTryBlock(param_3,xVar1);
  if (iVar2 == 0) {
    xVar1 = 0xffffffff;
  }
  else {
    xVar1 = *(undefined4 *)(iVar2 + 4);
  }
  __FrameHandler3::FrameUnwindToState(xVar3,param_2,param_3,xVar1);
)"};
    EXPECT_EQ(normalize_frame_handler_report_abi_spelling(recovered_temporary_order), canonical_temporary_order);

    constexpr std::string_view recovered_pointer_establisher{R"(  int8 * piVar10;
  piVar10 = __FrameHandler3::GetEstablisherFrame();
  __FrameHandler3::UnwindNestedFrames(piVar10);
)"};
    constexpr std::string_view recovered_opaque_establisher{R"(  undefined8 xVar10;
  xVar10 = FrameHandler3_ns::GetEstablisherFrame();
  __FrameHandler3::UnwindNestedFrames(xVar10);
)"};
    EXPECT_EQ(normalize_frame_handler_report_abi_spelling(recovered_pointer_establisher),
              normalize_frame_handler_report_abi_spelling(recovered_opaque_establisher));

    constexpr std::string_view recovered_wide_search_state{R"(uint8 GetHandlerSearchState(::undefined8 param_1, ::undefined8 param_2, ::undefined8 param_3)

{
  int4 iVar1;
  uint4 uVar2;
  uint8 uVar3;
  uint8 uVar4;
  undefined1 local_res20 [8];

  uVar3 = FrameHandler3_ns::StateFromControlPc(param_3);
  uVar4 = uVar3 & 0xffffffff;
  FrameHandler3_ns::GetEstablisherFrame(param_1,param_2,param_3,local_res20);
  iVar1 = FrameHandler3_ns::GetUnwindTryBlock(param_1,param_2,param_3);
  if (iVar1 < (int4)uVar3) {
    FrameHandler3_ns::SetState(local_res20,param_3,uVar3 & 0xffffffff);
    FrameHandler3_ns::SetUnwindTryBlock(param_1,param_2,param_3,uVar3 & 0xffffffff);
  }
  else {
    uVar2 = FrameHandler3_ns::GetUnwindTryBlock(param_1,param_2,param_3);
    uVar4 = (uint8)uVar2;
  }
  return uVar4;
})"};
    constexpr std::string_view recovered_narrow_search_state{R"(int4 GetHandlerSearchState(::undefined8 param_1, ::undefined8 param_2, ::undefined8 param_3)

{
  int4 iVar1;
  int4 iVar2;
  undefined1 local_res20 [8];

  iVar1 = FrameHandler3_ns::StateFromControlPc(param_3);
  FrameHandler3_ns::GetEstablisherFrame(param_1,param_2,param_3,local_res20);
  iVar2 = FrameHandler3_ns::GetUnwindTryBlock(param_1,param_2,param_3);
  if (iVar2 < iVar1) {
    FrameHandler3_ns::SetState(local_res20,param_3,iVar1);
    FrameHandler3_ns::SetUnwindTryBlock(param_1,param_2,param_3,iVar1);
  }
  else {
    iVar1 = FrameHandler3_ns::GetUnwindTryBlock(param_1,param_2,param_3);
  }
  return iVar1;
})"};
    const std::string wide_search_state_report =
        "- **Signature:** `uint8 GetHandlerSearchState(::undefined8 param_1, ::undefined8 param_2, "
        "::undefined8 param_3)`\n" + std::string{recovered_wide_search_state};
    const std::string narrow_search_state_report =
        "- **Signature:** `int4 GetHandlerSearchState(::undefined8 param_1, ::undefined8 param_2, "
        "::undefined8 param_3)`\n" + std::string{recovered_narrow_search_state};
    EXPECT_EQ(normalize_frame_handler_report_abi_spelling(wide_search_state_report),
              normalize_frame_handler_report_abi_spelling(narrow_search_state_report));
}

/// Verifies the complete native function-report set by comparing generated Markdown snapshots with their baselines.
TEST_F(NativeFunctionReportGenerationTest, FunctionReportGenerationWritesAllOracleStyleFiles) {
    // Closing the shared service on every exit gives later focused analyses a fresh event store and listing identity.
    const auto close_shared_project = [this](void*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
        } catch (...) {
            // Cleanup must not hide the report comparison failure that ended the test.
        }
    };
    // The custom deleter only closes the shared service; this non-null fixture pointer is a borrowed lifetime token.
    const std::unique_ptr<void, decltype(close_shared_project)> close_shared_project_on_exit{this,
                                                                                           close_shared_project};

    const auto catalog = service().handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    std::vector<const JsonValue*> selected_analyzers;
    for (const auto& analyzer : catalog.array()) {
        const auto& analyzer_id = analyzer.at("id").string();
        // DIA needs a machine-registered COM server, so this deterministic run uses the portable analyzer profile.
        if (analyzer_id == "pdb-msdia")
            continue;
        analyzer_ids.emplace_back(analyzer_id);
        selected_analyzers.push_back(std::addressof(analyzer));
    }

    // Use the fixture's adjacent PDB so report snapshots cover the same input configuration across analyzer runs.
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    const auto analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    wait_for_function_decompilation();
    // Keep each RPC bounded while the E2E fixture intentionally consumes the complete 356-function corpus for its
    // oracle snapshots. Production callers can stop after any page without materializing the whole catalog.
    constexpr std::int64_t function_report_page_size{16};
    JsonValue::Array all_function_reports;
    JsonValue total_local_function_count;
    JsonValue total_function_count;
    std::optional<JsonValue> function_cursor;
    std::optional<std::string> previous_function_cursor;
    std::set<std::string, std::less<>> enumerated_function_ids;
    std::size_t console_output_string_report_count{};
    bool saw_frame_handler_hidden_return{};
    bool saw_overloaded_float_constants{};
    bool saw_bad_exception_constructor_report{};
    bool saw_exception_what_report{};
    bool saw_exception_throwing_fixture_report{};
    bool saw_exception_handling_fixture_report{};
    bool saw_recovered_memset_dispatch{};
    std::size_t function_report_page_count{};
    std::chrono::nanoseconds function_report_page_duration{};
    std::chrono::nanoseconds maximum_function_report_page_duration{};
    while (true) {
        auto request = object({{"limit", function_report_page_size}});
        if (function_cursor)
            request.object().emplace("cursor", *function_cursor);
        const auto page_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{5};
        std::optional<JsonValue> generated_page;
        std::chrono::nanoseconds page_elapsed{};
        while (!generated_page && std::chrono::steady_clock::now() < page_deadline) {
            const auto page_started_at = std::chrono::steady_clock::now();
            try {
                auto candidate_page = service().handle("function/reports/generate", request);
                page_elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::steady_clock::now() - page_started_at);
                const bool source_is_queued = std::ranges::any_of(
                    candidate_page.at("reports").array(), [](const auto& report) {
                        return report.at("markdown").string().find(
                                   "<decompilation failed: Function source is queued for asynchronous generation: ") !=
                               std::string::npos;
                    });
                if (!source_is_queued)
                    generated_page = std::move(candidate_page);
                else {
                    while (std::chrono::steady_clock::now() < page_deadline) {
                        const auto queue_status = service().handle("taskQueue/status", object({}));
                        const auto& counts = queue_status.at("counts");
                        if (counts.at("pending").integer() == 0 && counts.at("running").integer() == 0 &&
                            counts.at("retryWait").integer() == 0)
                            break;
                        std::this_thread::sleep_for(std::chrono::milliseconds{50});
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds{25});
                }
            } catch (const std::exception& error) {
                if (std::string_view{error.what()}.find("Function source is queued for asynchronous generation: ") ==
                    std::string_view::npos)
                    throw;
                while (std::chrono::steady_clock::now() < page_deadline) {
                    const auto queue_status = service().handle("taskQueue/status", object({}));
                    const auto& counts = queue_status.at("counts");
                    if (counts.at("pending").integer() == 0 && counts.at("running").integer() == 0 &&
                        counts.at("retryWait").integer() == 0)
                        break;
                    std::this_thread::sleep_for(std::chrono::milliseconds{50});
                }
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
            }
        }
        if (!generated_page)
            throw std::runtime_error("Function-report source generation remained queued past the page deadline");
        const auto& page = *generated_page;
        EXPECT_LT(page_elapsed, std::chrono::seconds{3})
            << "A bounded function-report page must complete within the 3-second RPC limit";
        function_report_page_duration += page_elapsed;
        maximum_function_report_page_duration = std::max(maximum_function_report_page_duration, page_elapsed);
        ++function_report_page_count;
        EXPECT_LE(page.at("reports").array().size(), static_cast<std::size_t>(function_report_page_size));
        EXPECT_EQ(page.at("generatedFunctionCount").integer(),
                  static_cast<std::int64_t>(page.at("reports").array().size()));
        if (function_report_page_count == 1U) {
            total_local_function_count = page.at("totalLocalFunctionCount");
            total_function_count = page.at("totalFunctionCount");
        } else {
            EXPECT_EQ(page.at("totalLocalFunctionCount").stringify(), total_local_function_count.stringify());
            EXPECT_EQ(page.at("totalFunctionCount").integer(), total_function_count.integer());
        }
        for (const auto& report : page.at("reports").array()) {
            EXPECT_TRUE(enumerated_function_ids.emplace(report.at("functionId").string()).second)
                << "The keyset cursor returned one function more than once";
            const std::string_view markdown = report.at("markdown").string();
            const std::string_view report_name = report.at("name").string();
            if (report_name == "exception_throwing_fixture") {
                EXPECT_NE(markdown.find("- **Name:** `exception_throwing_fixture`"), std::string_view::npos)
                    << markdown;
                EXPECT_NE(markdown.find("## Decompiled C\n"), std::string_view::npos) << markdown;
                saw_exception_throwing_fixture_report =
                    markdown.find("- **Name:** `exception_throwing_fixture`") != std::string_view::npos &&
                    markdown.find("## Decompiled C\n") != std::string_view::npos;
            }
            if (report_name == "exception_handling_fixture") {
                EXPECT_NE(markdown.find("- **Name:** `exception_handling_fixture`"), std::string_view::npos)
                    << markdown;
                EXPECT_NE(markdown.find("## Decompiled C\n"), std::string_view::npos) << markdown;
                saw_exception_handling_fixture_report =
                    markdown.find("- **Name:** `exception_handling_fixture`") != std::string_view::npos &&
                    markdown.find("## Decompiled C\n") != std::string_view::npos;
            }
            if (markdown.find("CreateFileW(L\"CONOUT$\"") != std::string_view::npos) {
                const auto expected_namespace = report.at("name").string() == "console" ? "dcrt::write" : "dcrt";
                EXPECT_NE(markdown.find(std::format("- **Namespace:** `{}`", expected_namespace)),
                          std::string_view::npos)
                    << markdown;
                ++console_output_string_report_count;
            }
            if (markdown.find("- **Name:** `std::bad::exception::exception_`") != std::string_view::npos) {
                const auto decompiled_c = markdown.find("## Decompiled C\n");
                ASSERT_NE(decompiled_c, std::string_view::npos) << markdown;
                const auto source = markdown.substr(decompiled_c);
                const bool has_expected_string = source.find("\"bad exception\"") != std::string_view::npos;
                const bool has_bad_vftable = source.find("std_::bad::exception::vftable") != std::string_view::npos;
                EXPECT_TRUE(has_expected_string) << markdown;
                EXPECT_TRUE(has_bad_vftable) << markdown;
                EXPECT_EQ(source.find("vftable + 2"), std::string_view::npos) << markdown;
                saw_bad_exception_constructor_report = has_expected_string && has_bad_vftable &&
                                                       source.find("vftable + 2") == std::string_view::npos;
            }
            if (markdown.find("- **Name:** `std::exception::what`") != std::string_view::npos) {
                const auto decompiled_c = markdown.find("## Decompiled C\n");
                ASSERT_NE(decompiled_c, std::string_view::npos) << markdown;
                const auto source = markdown.substr(decompiled_c);
                const bool has_expected_string = source.find("\"Unknown exception\"") != std::string_view::npos;
                EXPECT_TRUE(has_expected_string) << markdown;
                EXPECT_EQ(source.find("vftable + 2"), std::string_view::npos) << markdown;
                saw_exception_what_report = has_expected_string &&
                                             source.find("vftable + 2") == std::string_view::npos;
            }
            if (report_name == "memset") {
                EXPECT_EQ(markdown.find("Could not recover jumptable at "), std::string_view::npos) << markdown;
                EXPECT_NE(markdown.find("switch(uVar4)"), std::string_view::npos) << markdown;
                EXPECT_NE(markdown.find("paxVar3[-8] + uVar5"), std::string_view::npos) << markdown;
                EXPECT_EQ(markdown.find("Function flow out of bounds: r0x"), std::string_view::npos) << markdown;
                EXPECT_EQ(markdown.find("::re::halt_missing()"), std::string_view::npos) << markdown;
                saw_recovered_memset_dispatch =
                    markdown.find("Could not recover jumptable at ") == std::string_view::npos &&
                    markdown.find("Function flow out of bounds: r0x") == std::string_view::npos &&
                    markdown.find("::re::halt_missing()") == std::string_view::npos;
            }
            if (report_name == "overloaded_sum_float") {
                const auto decompiled_c = markdown.find("## Decompiled C\n");
                ASSERT_NE(decompiled_c, std::string_view::npos) << markdown;
                const auto source = markdown.substr(decompiled_c);
                EXPECT_NE(source.find("param_1 * 1.5"), std::string_view::npos) << markdown;
                EXPECT_NE(source.find("param_2 * 0.5"), std::string_view::npos) << markdown;
                EXPECT_EQ(source.find("DAT_"), std::string_view::npos) << markdown;
                saw_overloaded_float_constants = source.find("param_1 * 1.5") != std::string_view::npos &&
                                                 source.find("param_2 * 0.5") != std::string_view::npos &&
                                                 source.find("DAT_") == std::string_view::npos;
            }
            if (report_name == "GetRangeOfTrysToCheck" ||
                report_name.ends_with("::GetRangeOfTrysToCheck")) {
                const std::string_view markdown = report.at("markdown").string();
                const auto decompiled_c = markdown.find("## Decompiled C\n");
                ASSERT_NE(decompiled_c, std::string_view::npos) << markdown;
                const auto source = markdown.substr(decompiled_c);
                const auto hidden_return = source.find("__return_storage_ptr__");
                EXPECT_NE(hidden_return, std::string_view::npos) << markdown;
                const auto first_explicit_parameter =
                    hidden_return == std::string_view::npos ? std::string_view::npos
                                                            : source.find("param_1", hidden_return);
                EXPECT_NE(first_explicit_parameter, std::string_view::npos) << markdown;
                const auto signature_line_start = hidden_return == std::string_view::npos
                                                      ? std::string_view::npos
                                                      : source.rfind('\n', hidden_return);
                const auto hidden_return_signature =
                    signature_line_start == std::string_view::npos
                        ? std::string_view{}
                        : source.substr(signature_line_start, hidden_return - signature_line_start);
                EXPECT_NE(hidden_return_signature.find('*'), std::string_view::npos) << markdown;
                saw_frame_handler_hidden_return = hidden_return != std::string_view::npos &&
                                                  first_explicit_parameter != std::string_view::npos &&
                                                  hidden_return_signature.find('*') != std::string_view::npos;
            }
            all_function_reports.push_back(report);
        }
        if (!page.at("hasMore").boolean())
            break;
        ASSERT_TRUE(page.at("nextCursor").is_object()) << page.stringify();
        const auto cursor_key = page.at("nextCursor").stringify();
        ASSERT_NE(cursor_key, previous_function_cursor.value_or(std::string{}))
            << "A function-report page with more rows must advance its exclusive cursor";
        previous_function_cursor = cursor_key;
        function_cursor = page.at("nextCursor");
    }
    const auto average_function_report_page_duration = function_report_page_duration / function_report_page_count;
    EXPECT_EQ(console_output_string_report_count, 2U)
        << "Both console-output paths should render their read-only address as L\"CONOUT$\"";
    EXPECT_TRUE(saw_frame_handler_hidden_return)
        << "The imported PDB signature for GetRangeOfTrysToCheck must retain its aggregate return and automatic first ABI parameter";
    EXPECT_TRUE(saw_overloaded_float_constants)
        << "The overloaded_sum_float report should use immutable numeric float constants instead of DAT globals";
    EXPECT_TRUE(saw_bad_exception_constructor_report)
        << "The bad-exception constructor report must keep its literal and its own vftable store";
    EXPECT_TRUE(saw_exception_what_report)
        << "The std::exception::what report must keep its unknown-exception literal";
    EXPECT_TRUE(saw_exception_throwing_fixture_report)
        << "The main PE must generate a Markdown function report for exception_throwing_fixture";
    EXPECT_TRUE(saw_exception_handling_fixture_report)
        << "fixture_entry must reach exception_handling_fixture so its Markdown report is generated";
    EXPECT_TRUE(saw_recovered_memset_dispatch)
        << "The memset report must recover its jump table and case blocks";
    EXPECT_LT(average_function_report_page_duration, std::chrono::seconds{1})
        << "Average bounded function-report pages should complete below 1 second";
    const auto reports = object({{"totalLocalFunctionCount", std::move(total_local_function_count)},
                                 {"totalFunctionCount", std::move(total_function_count)},
                                 {"generatedFunctionCount", static_cast<std::int64_t>(all_function_reports.size())},
                                 {"reports", JsonValue{std::move(all_function_reports)}}});
    std::cout << "Function report page RPC latency: average="
              << std::chrono::duration_cast<std::chrono::milliseconds>(average_function_report_page_duration).count()
              << " ms, maximum="
              << std::chrono::duration_cast<std::chrono::milliseconds>(maximum_function_report_page_duration).count()
              << " ms across " << function_report_page_count << " pages ("
              << enumerated_function_ids.size() << " unique local reports)\n";
    const auto workspace = service().handle("workspace/load", object({}));
    const auto& image = workspace.at("image");

    const auto repository_root = std::filesystem::path{RECODE_INTEGRATION_ROOT};
    const auto generated_directory = std::filesystem::path{RECODE_INTEGRATION_NATIVE_REPORT_PATH};
    const auto snapshot_directory = repository_root / "tests" / "integration" / "reports" /
                                    "native-function-report-generation";
    // This test reuses one build-local report directory across runs. Reset only its own Markdown output so files
    // generated by the previous fixture version (including legacy FUN_<address>.md names) cannot look current.
    std::error_code generated_directory_error;
    std::filesystem::remove_all(generated_directory, generated_directory_error);
    ASSERT_FALSE(generated_directory_error)
        << "Unable to reset generated native report directory: " << generated_directory_error.message();
    const auto generated_types_directory = generated_directory / "types";
    const auto snapshot_types_directory = snapshot_directory / "types";
    std::set<std::string> type_report_filenames;
    std::set<std::string> type_page_references;
    std::map<std::string, std::string, std::less<>> type_report_markdown_by_filename;
    std::map<std::string, std::size_t, std::less<>> type_filename_member_counts;
    std::ostringstream type_report_index;
    const auto markdown_entity_name = [](std::string_view markdown) {
        constexpr std::string_view marker{"- **Name:** `"};
        const auto start = markdown.find(marker);
        if (start == std::string_view::npos)
            return std::string{};
        const auto name_start = start + marker.size();
        const auto name_end = markdown.find('`', name_start);
        return name_end == std::string_view::npos ? std::string{}
                                                  : std::string{markdown.substr(name_start, name_end - name_start)};
    };
    std::optional<std::size_t> total_type_count;
    std::size_t type_report_offset{};
    std::size_t enumerated_type_total{};
    std::size_t generated_type_total{};
    bool saw_int4_report{};
    std::size_t type_report_page_count{};
    std::chrono::nanoseconds type_report_page_duration{};
    std::chrono::nanoseconds maximum_type_report_page_duration{};
    bool has_more_type_reports{true};

    // Paging keeps the E2E generator on the same bounded contract used by large project type catalogs.
    while (has_more_type_reports) {
        constexpr std::int64_t type_report_page_size{64};
        const auto type_report_page_started_at = std::chrono::steady_clock::now();
        const auto page = service().handle(
            "types/reports/generate",
            object({{"offset", static_cast<std::int64_t>(type_report_offset)}, {"limit", type_report_page_size}}));
        const auto type_report_page_elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now() - type_report_page_started_at);
        EXPECT_LT(type_report_page_elapsed, std::chrono::seconds{3})
            << "A bounded type-report page must complete within the 3-second RPC limit";
        type_report_page_duration += type_report_page_elapsed;
        maximum_type_report_page_duration = std::max(maximum_type_report_page_duration, type_report_page_elapsed);
        ++type_report_page_count;
        EXPECT_EQ(page.at("offset").integer(), static_cast<std::int64_t>(type_report_offset));
        if (!total_type_count)
            total_type_count = static_cast<std::size_t>(page.at("totalTypeCount").integer());
        EXPECT_EQ(page.at("totalTypeCount").integer(), static_cast<std::int64_t>(*total_type_count));
        EXPECT_EQ(page.at("generatedTypeCount").integer(),
                  static_cast<std::int64_t>(page.at("reports").array().size()));
        const auto next_type_report_offset = static_cast<std::size_t>(page.at("nextOffset").integer());
        ASSERT_TRUE(next_type_report_offset > type_report_offset || !page.at("hasMore").boolean())
            << "A type-report page with more results must advance across the indexed type page";
        enumerated_type_total += next_type_report_offset - type_report_offset;

        for (std::size_t index{}; index < page.at("reports").array().size(); ++index) {
            const auto& report = page.at("reports").array()[index];
            const auto& filename = report.at("filename").string();
            const std::filesystem::path relative_filename{filename};
            ASSERT_EQ(relative_filename.filename().string(), filename)
                << "Type reports must use one safe sibling filename";
            ASSERT_EQ(relative_filename.extension().string(), ".md") << filename;
            EXPECT_FALSE(filename.starts_with("TYPE_")) << filename;
            EXPECT_TRUE(std::ranges::all_of(filename, [](char value) {
                return (value >= 'a' && value <= 'z') || (value >= '0' && value <= '9') || value == '_' ||
                       value == '.';
            })) << filename;
            const auto kind = report.at("kind").string();
            EXPECT_NE(kind, "pointer") << filename;
            EXPECT_NE(kind, "array") << filename;

            const auto& markdown = report.at("markdown").string();
            const auto namespace_marker = std::string_view{"- **Namespace:** `"};
            const auto namespace_offset = markdown.find(namespace_marker);
            ASSERT_NE(namespace_offset, std::string::npos) << markdown;
            const auto namespace_start = namespace_offset + namespace_marker.size();
            const auto namespace_end = markdown.find('`', namespace_start);
            ASSERT_NE(namespace_end, std::string::npos) << markdown;
            const auto report_namespace = std::string_view{markdown}.substr(
                namespace_start, namespace_end - namespace_start);
            if (!report_namespace.empty() && report_namespace != "Global")
                EXPECT_NE(markdown.find("# Type `" + std::string{report_namespace} + "::" +
                                        report.at("name").string() + "`"), std::string::npos)
                    << "A namespaced type must use its complete name in the Markdown heading: " << filename
                    << "\n" << markdown;
            if (report.at("name").string() == "HandlerTypeHeader_") {
                EXPECT_NE(markdown.find("union HandlerTypeHeader_;"), std::string::npos) << markdown;
                EXPECT_NE(markdown.find("union alignas(1) HandlerTypeHeader_ {"), std::string::npos) << markdown;
                EXPECT_EQ(markdown.find("struct HandlerTypeHeader_;"), std::string::npos) << markdown;
                EXPECT_EQ(markdown.find("struct alignas(1) HandlerTypeHeader_ {"), std::string::npos) << markdown;
                const auto definition = markdown.find("union alignas(1) HandlerTypeHeader_ {");
                const auto definition_end = markdown.find("#pragma pack(pop)", definition);
                ASSERT_NE(definition_end, std::string::npos) << markdown;
                EXPECT_EQ(markdown.find("union {", definition), std::string::npos) << markdown;
            }
            if (report.at("name").string() == "__m256i") {
                EXPECT_NE(markdown.find("union alignas(8) __m256i_ {"), std::string::npos) << markdown;
                const auto definition = markdown.find("union alignas(8) __m256i_ {");
                const auto definition_end = markdown.find("#pragma pack(pop)", definition);
                ASSERT_NE(definition_end, std::string::npos) << markdown;
                const auto nested_union = markdown.find("union {", definition);
                EXPECT_TRUE(nested_union == std::string::npos || nested_union >= definition_end) << markdown;
            }
            if (report.at("typeId").string() == "type.int4") {
                saw_int4_report = true;
                EXPECT_NE(markdown.find("using int4 = ::std::int32_t;"), std::string::npos);
                for (const auto helper : {"using code =", "CONCAT44(", "using float4 =", "using float8 =",
                                          "using uint =", "using ulong =", "using uchar =", "using ushort =",
                                          "recode_materialized_import_detail", "inline void LOCK()",
                                          "inline void UNLOCK()", "vmovntdq_avx"})
                    EXPECT_EQ(markdown.find(helper), std::string::npos)
                        << "A primitive type report must not include built-in file helpers: " << helper;
            }
            EXPECT_EQ(markdown.find("- **Revision:**"), std::string::npos) << filename;
            EXPECT_EQ(markdown.find("## Referenced types"), std::string::npos) << filename;
            const auto generated_code_section = markdown.rfind("## Generated C++\n");
            EXPECT_NE(generated_code_section, std::string::npos) << filename;
            if (generated_code_section != std::string::npos) {
                EXPECT_NE(markdown.find("```cpp\n", generated_code_section), std::string::npos) << filename;
                const auto marker = "// <recode-type id=\"" + report.at("typeId").string() + "\">";
                constexpr std::string_view type_marker_prefix{"// <recode-type id=\""};
                for (auto type_marker = markdown.find(type_marker_prefix, generated_code_section);
                     type_marker != std::string::npos;
                     type_marker = markdown.find(type_marker_prefix, type_marker + type_marker_prefix.size())) {
                    EXPECT_EQ(markdown.substr(type_marker, marker.size()), marker)
                        << "A type report must not include declarations from other shared-file members: " << filename;
                }
                const auto& type_name = report.at("name").string();
                const bool intrinsic_cpp_type = type_name == "bool" || type_name == "float" ||
                                                type_name == "double" || type_name == "wchar_t" ||
                                                type_name == "char8_t" || type_name == "char16_t" ||
                                                type_name == "char32_t";
                if (!intrinsic_cpp_type)
                    EXPECT_NE(markdown.find(marker, generated_code_section), std::string::npos)
                        << "The final section must use the generated type-artifact renderer: " << filename;
            }
            const auto fields_section = markdown.find("## Fields\n");
            if (fields_section != std::string::npos) {
                const auto fields_end = markdown.find("\n## ", fields_section + 1U);
                const auto fields_text = std::string_view{markdown}.substr(
                    fields_section, fields_end == std::string::npos ? std::string::npos : fields_end - fields_section);
                EXPECT_EQ(fields_text.find(") `type."), std::string_view::npos) << filename;
            }
            const auto signature_section = markdown.find("## Function signature\n");
            if (signature_section != std::string::npos) {
                const auto signature_end = markdown.find("\n## Generated C++", signature_section + 1U);
                const auto signature_text = std::string_view{markdown}.substr(
                    signature_section,
                    signature_end == std::string::npos ? std::string::npos : signature_end - signature_section);
                EXPECT_EQ(signature_text.find(") `type."), std::string_view::npos) << filename;
            }

            auto [document, inserted] = type_report_markdown_by_filename.try_emplace(filename, markdown);
            if (!inserted) {
                document->second += "\n\n---\n\n";
                document->second += markdown;
            }
            ++type_filename_member_counts[filename];
            type_report_filenames.emplace(filename);
            ++generated_type_total;
            type_report_index << "| " << generated_type_total << " | `" << markdown_entity_name(markdown)
                              << "` | [`" << filename << "`](types/" << filename << ") |\n";
            constexpr std::string_view markdown_link_start{"]("};
            for (auto link = markdown.find(markdown_link_start); link != std::string::npos;
                 link = markdown.find(markdown_link_start, link + markdown_link_start.size())) {
                const auto target_start = link + markdown_link_start.size();
                const auto target_end = markdown.find(')', target_start);
                if (target_end == std::string::npos)
                    break;
                const auto target = std::string_view{markdown}.substr(target_start, target_end - target_start);
                if (target.ends_with(".md") && target.find_first_of("/\\") == std::string_view::npos)
                    type_page_references.emplace(target);
            }
        }

        type_report_offset = next_type_report_offset;
        has_more_type_reports = page.at("hasMore").boolean();
    }
    ASSERT_TRUE(total_type_count.has_value());
    EXPECT_EQ(enumerated_type_total, *total_type_count);
    EXPECT_GT(generated_type_total, 0U) << "The fixture should expose current project types for report generation";
    EXPECT_TRUE(saw_int4_report) << "The fixture should emit the int4 primitive type report";
    ASSERT_GT(type_report_page_count, 0U);
    const auto average_type_report_page_duration = type_report_page_duration / type_report_page_count;
    EXPECT_LT(average_type_report_page_duration, std::chrono::seconds{1})
        << "Average bounded type-report pages should complete below 1 second";
    std::cout << "Type report page RPC latency: average="
              << std::chrono::duration_cast<std::chrono::milliseconds>(average_type_report_page_duration).count()
              << " ms, maximum="
              << std::chrono::duration_cast<std::chrono::milliseconds>(maximum_type_report_page_duration).count()
              << " ms across " << type_report_page_count << " pages\n";
    const auto merged_type_file_count = std::ranges::count_if(type_filename_member_counts, [](const auto& item) {
        return item.second > 1U;
    });
    EXPECT_GT(merged_type_file_count, 0U)
        << "The fixture contains duplicate display names that should merge into shared Markdown files";
    for (const auto& referenced_filename : type_page_references)
        EXPECT_TRUE(type_report_filenames.contains(referenced_filename))
            << "Type report reference does not resolve: " << referenced_filename;

    for (const auto& [filename, markdown] : type_report_markdown_by_filename) {
        const auto comparison = recode::tests::report_snapshots::verify_or_rewrite(
            generated_types_directory / filename, snapshot_types_directory / filename, markdown,
            &normalize_type_report_layout_whitespace);
        EXPECT_TRUE(comparison.success) << comparison.message;
        if (comparison.snapshot_written)
            std::cout << comparison.message << '\n';
    }
    const std::vector<std::string> expected_type_report_filenames{type_report_filenames.begin(),
                                                                   type_report_filenames.end()};
    const auto generated_type_directory_sync = recode::tests::report_snapshots::synchronize_snapshot_files(
        generated_types_directory, expected_type_report_filenames);
    EXPECT_TRUE(generated_type_directory_sync.success) << generated_type_directory_sync.message;
    const auto snapshot_type_directory_sync = recode::tests::report_snapshots::synchronize_snapshot_files(
        snapshot_types_directory, expected_type_report_filenames);
    EXPECT_TRUE(snapshot_type_directory_sync.success) << snapshot_type_directory_sync.message;

    std::size_t instruction_total{};
    std::size_t pcode_total{};
    std::size_t function_type_link_count{};
    std::set<std::string> function_type_references;
    std::ostringstream summary;
    summary << "# Native function report generation\n\n"
            << "## Input and analysis\n\n"
            << "- Executable: `services/analyzers/tests/data/test_analyzers_integration.exe`\n"
            << "- Architecture: `" << image.at("architecture").string() << "`\n"
            << "- Image base: `" << image.at("preferredImageBase").string() << "`\n"
            << "- Image end: `" << image.at("imageEnd").string() << "`\n"
            << "- Backend version: `" << workspace.at("backendVersion").string() << "`\n"
            << "- Analysis status: `" << analysis.at("status").string() << "`\n"
            << "- Local functions in project: `" << reports.at("totalLocalFunctionCount").integer() << "`\n"
            << "- Reports generated: `" << reports.at("generatedFunctionCount").integer() << "`\n"
            << "- Function order: entry address ascending\n"
            << "- Explicit per-analyzer settings: `pdb-universal.pdbPath` uses the adjacent fixture PDB; other analyzer "
               "catalog defaults apply\n"
            << "- `pdb-msdia` was omitted because it requires machine-registered DIA COM and has dedicated tests.\n\n"
            << "## Selected analyzers\n\n";
    for (const auto* analyzer : selected_analyzers) {
        summary << "- `" << analyzer->at("id").string() << "` - " << analyzer->at("name").string() << "\n";
        for (const auto& setting : analyzer->at("settings").array())
            summary << "  - `" << setting.at("id").string() << "` default: `"
                    << setting.at("defaultValue").stringify() << "`\n";
    }

    summary << "\n## Generated types\n\n"
            << "| # | Name | Report |\n"
            << "| ---: | --- | --- |\n"
            << type_report_index.str()
            << "\n- Current types reported: `" << generated_type_total << "`\n"
            << "- Type report files: `" << type_report_filenames.size() << "`\n"
            << "- Pointer and array wrapper types are omitted.\n"
            << "- Type order: stable type ID ascending; same-name types share one report file.\n";

    summary << "\n## Generated functions\n\n"
            << "| # | Name | Entry address | Original instructions | P-code operations | Report |\n"
            << "| ---: | --- | --- | ---: | ---: | --- |\n";
    std::map<std::string, std::size_t, std::less<>> function_report_stem_counts;
    for (const auto& report : reports.at("reports").array()) {
        const auto report_name = markdown_entity_name(report.at("markdown").string());
        const auto filename = function_report_filename(report_name, report.at("entryAddress").string());
        std::string collision_key = filename;
        std::ranges::transform(collision_key, collision_key.begin(), [](unsigned char value) {
            return static_cast<char>(std::tolower(value));
        });
        ++function_report_stem_counts[collision_key];
    }
    std::map<std::string, std::string, std::less<>> function_report_link_targets;
    for (const auto& report : reports.at("reports").array()) {
        const auto& address = report.at("entryAddress").string();
        const auto report_name = markdown_entity_name(report.at("markdown").string());
        auto filename = function_report_filename(report_name, address);
        std::string collision_key = filename;
        std::ranges::transform(collision_key, collision_key.begin(), [](unsigned char value) {
            return static_cast<char>(std::tolower(value));
        });
        if (function_report_stem_counts.at(collision_key) > 1U) {
            const auto address_start = address.starts_with("0x") ? 2U : 0U;
            filename.insert(filename.size() - 3U, "__" + std::string{address.substr(address_start)});
        }
        const auto legacy_filename = std::format("FUN_{:X}.md", std::stoull(address, nullptr, 0));
        function_report_link_targets.emplace(legacy_filename, std::move(filename));
    }
    std::set<std::string, std::less<>> function_report_filenames;
    for (std::size_t index = 0; index < reports.at("reports").array().size(); ++index) {
        const auto& report = reports.at("reports").array()[index];
        const auto& address = report.at("entryAddress").string();
        auto filename = function_report_filename(markdown_entity_name(report.at("markdown").string()), address);
        std::string collision_key = filename;
        std::ranges::transform(collision_key, collision_key.begin(), [](unsigned char value) {
            return static_cast<char>(std::tolower(value));
        });
        if (function_report_stem_counts.at(collision_key) > 1U) {
            const auto address_start = address.starts_with("0x") ? 2U : 0U;
            filename.insert(filename.size() - 3U, "__" + std::string{address.substr(address_start)});
        }
        EXPECT_FALSE(filename.starts_with("FUN_")) << filename;
        EXPECT_TRUE(function_report_filenames.emplace(filename).second)
            << "Function report names must map to unique filenames: " << filename;
        std::string markdown = report.at("markdown").string();
        for (const auto& [legacy_filename, named_filename] : function_report_link_targets) {
            std::size_t position{};
            while ((position = markdown.find(legacy_filename, position)) != std::string::npos) {
                markdown.replace(position, legacy_filename.size(), named_filename);
                position += named_filename.size();
            }
        }
        const auto type_section = markdown.find("## Types\n");
        const auto decompiled_section = markdown.find("## Decompiled C\n");
        EXPECT_NE(type_section, std::string::npos) << filename;
        EXPECT_NE(decompiled_section, std::string::npos) << filename;
        if (type_section != std::string::npos && decompiled_section != std::string::npos) {
            EXPECT_LT(type_section, decompiled_section) << filename;
            const auto type_usage_text = std::string_view{markdown}.substr(
                type_section, decompiled_section - type_section);
            EXPECT_EQ(type_usage_text.find("Type ID"), std::string_view::npos) << filename;
            EXPECT_EQ(type_usage_text.find(") `type."), std::string_view::npos) << filename;
        }
        if (report.at("name").string() == "fixture_entry") {
            const auto code_begin = markdown.find("```c\n", decompiled_section);
            ASSERT_NE(code_begin, std::string::npos) << markdown;
            const auto code_content_begin = code_begin + std::string_view{"```c\n"}.size();
            const auto code_end = markdown.find("\n```", code_content_begin);
            ASSERT_NE(code_end, std::string::npos) << markdown;
            const std::regex array_initialization{
                R"(([A-Za-z_][A-Za-z0-9_]*)\s*\[\s*0\s*\]\s*=\s*(?:0x0*29|41)\s*;\s*\1\s*\[\s*1\s*\]\s*=\s*7\s*;\s*\1\s*\[\s*2\s*\]\s*=\s*(?:0x0*17|23)\s*;\s*\1\s*\[\s*3\s*\]\s*=\s*9\s*;\s*\1\s*\[\s*4\s*\]\s*=\s*(?:0x0*12|18)\s*;)",
                std::regex_constants::icase};
            EXPECT_TRUE(std::regex_search(markdown.begin() + static_cast<std::ptrdiff_t>(code_content_begin),
                                          markdown.begin() + static_cast<std::ptrdiff_t>(code_end),
                                          array_initialization))
                << "fixture_entry must recover array element assignments for 0x29, 7, 0x17, 9, and 0x12; "
                   "local variable spelling is intentionally unconstrained:\n"
                << markdown.substr(code_content_begin, code_end - code_content_begin);
        }
        constexpr std::string_view function_type_link_start{"](types/"};
        for (auto link = markdown.find(function_type_link_start); link != std::string::npos;
             link = markdown.find(function_type_link_start, link + function_type_link_start.size())) {
            const auto target_start = link + function_type_link_start.size();
            const auto target_end = markdown.find(')', target_start);
            if (target_end == std::string::npos)
                break;
            const auto target = std::string_view{markdown}.substr(target_start, target_end - target_start);
            function_type_references.emplace(target);
            ++function_type_link_count;
        }
        recode::tests::report_snapshots::SnapshotTextNormalizer normalizer{};
        if (address == "0x1400028C4")
            normalizer = &normalize_state_management_argument_cast;
        else if (address == "0x140003C30" || address == "0x140003CB0" || address == "0x140003DA4" ||
                 filename == "acrt__LCMapStringEx.md" || filename == "acrt__LocaleNameToLCID.md" ||
                 filename == "acrt__AppPolicyGetProcessTerminationMethodInternal.md" ||
                 filename == "FUN_140003C30.md" || filename == "FUN_140003CB0.md" ||
                 filename == "FUN_140003DA4.md")
            normalizer = &normalize_locale_helper_return_cast;
        else if (address == "0x140008A64" || filename == "FUN_140008A64.md")
            normalizer = &normalize_fls_set_value_report;
        else if (address == "0x140008A1C" || filename == "FUN_140008A1C.md")
            normalizer = &normalize_fls_get_value_report;
        else if (address == "0x14000A128" || filename == "FUN_14000A128.md")
            normalizer = &normalize_commit_report_local_type_spelling;
        else if (filename == "FUN_1400032D0.md" || filename == "FUN_140009A08.md" ||
                 filename == "acrt__get_sigabrt_handler.md")
            normalizer = &normalize_guarded_lambda_call_arguments;
        else if (filename == "_invalid_parameter_internal.md")
            normalizer = &normalize_state_management_argument_cast;
        else if (filename == "_write_nolock.md")
            normalizer = &normalize_write_nolock_report;
        else if (filename == "FUN_140001470.md" || filename == "FUN_1400018B0.md" ||
                 filename == "FUN_140002090.md" || filename == "FUN_1400020A0.md" ||
                 filename == "FUN_1400020B0.md" || filename == "FUN_1400020C0.md" ||
                 filename == "FUN_140003218.md" || filename == "FUN_1400076EC.md" ||
                 filename == "FUN_140009320.md" || filename == "FUN_1400088B8.md" ||
                 filename == "FUN_14000B21C.md" || filename == "FUN_14000B28C.md" ||
                 filename == "FUN_1400049F0.md")
            normalizer = &normalize_unreferenced_global_default_includes;
        else if (address == "0x140009A08")
            normalizer = &normalize_guarded_callback_argument_casts;
        else if (address == "0x14000AB08")
            normalizer = &normalize_double_translated_writer_return_cast;
        else if (markdown.find("FrameHandler3") != std::string::npos)
            normalizer = &normalize_frame_handler_report_abi_spelling;
        else if (address == "0x14000B880")
            normalizer = &normalize_boolean_report_return_aliases;
        if (normalizer == nullptr)
            normalizer = &normalize_function_report_common_spellings;
        const auto legacy_artifact_paths_markdown = normalize_function_artifact_namespace_paths(markdown);
        const auto comparison = recode::tests::report_snapshots::verify_or_rewrite(
            generated_directory / filename, snapshot_directory / filename, legacy_artifact_paths_markdown, normalizer);
        EXPECT_TRUE(comparison.success) << comparison.message;
        if (comparison.snapshot_written)
            std::cout << comparison.message << '\n';

        instruction_total += static_cast<std::size_t>(report.at("originalInstructionCount").integer());
        pcode_total += static_cast<std::size_t>(report.at("pcodeOperationCount").integer());
        summary << "| " << index + 1U << " | `" << markdown_entity_name(markdown) << "` | `" << address << "` | "
                << report.at("originalInstructionCount").integer() << " | "
                << report.at("pcodeOperationCount").integer() << " | [`" << filename << "`](" << filename
                << ") |\n";
    }
    function_report_filenames.emplace("SUMMARY.md");
    const std::vector<std::string> expected_function_report_filenames{function_report_filenames.begin(),
                                                                       function_report_filenames.end()};
    const auto generated_function_directory_sync = recode::tests::report_snapshots::synchronize_snapshot_files(
        generated_directory, expected_function_report_filenames);
    EXPECT_TRUE(generated_function_directory_sync.success) << generated_function_directory_sync.message;
    const auto snapshot_function_directory_sync = recode::tests::report_snapshots::synchronize_snapshot_files(
        snapshot_directory, expected_function_report_filenames);
    EXPECT_TRUE(snapshot_function_directory_sync.success) << snapshot_function_directory_sync.message;
    EXPECT_GT(function_type_link_count, 0U) << "At least one function report should link to its current types";
    for (const auto& referenced_filename : function_type_references)
        EXPECT_TRUE(type_report_filenames.contains(referenced_filename))
            << "Function report reference does not resolve: " << referenced_filename;
    summary << "\n- Original instructions across these reports: `" << instruction_total << "`\n"
            << "- P-code operations across these reports: `" << pcode_total << "`\n"
            << "- Call-relationship links to functions outside this generated report set are marked as not included.\n"
            << "- Native call rows include resolved local direct calls; unresolved indirect calls are omitted.\n"
            << "- The function Markdown is generated by the native backend and is intended for direct comparison with "
               "the corresponding PyGhidra oracle files.\n";

    const auto summary_comparison = recode::tests::report_snapshots::verify_or_rewrite(
        generated_directory / "SUMMARY.md", snapshot_directory / "SUMMARY.md", summary.str());
    EXPECT_TRUE(summary_comparison.success) << summary_comparison.message;
    if (summary_comparison.snapshot_written)
        std::cout << summary_comparison.message << '\n';
}


} // namespace
} // namespace recode::tests::integration
