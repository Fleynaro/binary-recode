// Module purpose: This module verifies immutable domain-value invariants and address-aware analysis behavior. The
// checks protect the shared core contracts that runtime persistence and analysis depend on.
module;

#include <gtest/gtest.h>

export module recode.core.tests.domain;

import recode.core;
import std;

namespace recode::core::tests {
namespace {

/// Verifies that renaming a namespace changes its presentation while its stable identity remains the same.
TEST(CoreDomainTest, NamespaceIdentityIsIndependentOfCurrentName) {
    const NamespaceSnapshot before{NamespaceId{"namespace-old"}, {}, "engine", 3U};
    const NamespaceSnapshot after{NamespaceId{"namespace-old"}, {}, "eng", 4U};

    EXPECT_EQ(before.id, after.id);
    EXPECT_NE(before.name, after.name);
    EXPECT_NE(before, after);
    static_assert(!std::is_convertible_v<NamespaceId, EntityId>);
}

/// Verifies six logical entities sharing a prefix are organized, while five remain unchanged.
TEST(CoreDomainTest, EntityNamespaceInferenceUsesSixEntityThreshold) {
    const std::array supported_observations{
        EntityNamespaceInferenceObservation{"physics_actor", {}, false},
        EntityNamespaceInferenceObservation{"physics_scene", {}, false},
        EntityNamespaceInferenceObservation{"physics_body", {}, false},
        EntityNamespaceInferenceObservation{"physics_shape", {}, false},
        EntityNamespaceInferenceObservation{"physics_world", {}, false},
        EntityNamespaceInferenceObservation{"physics_material", {}, false},
    };
    const auto supported = EntityNamespaceInferencePlan::build(supported_observations);
    EXPECT_EQ(supported.apply("physics_actor", {}).namespace_name, "physics");
    EXPECT_EQ(supported.apply("physics_actor", {}).name, "actor");

    const auto below_threshold = EntityNamespaceInferencePlan::build(
        std::span<const EntityNamespaceInferenceObservation>{supported_observations}.first(5U));
    EXPECT_EQ(below_threshold.apply("physics_actor", {}), (InferredEntityNamespace{"physics_actor", {}}));
}

/// Verifies recurring prefixes are inferred at case boundaries for types and namespace entities.
TEST(CoreDomainTest, EntityNamespaceInferenceSplitsUnseparatedCasePrefixes) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"tagBSTRBLOB", {}, false},
        EntityNamespaceInferenceObservation{"tagRECT", {}, false},
        EntityNamespaceInferenceObservation{"tagPOINT", {}, false},
        EntityNamespaceInferenceObservation{"tagWNDCLASS", {}, false},
        EntityNamespaceInferenceObservation{"tagEvent", {}, true},
        EntityNamespaceInferenceObservation{"tagMessage", {}, true},
        EntityNamespaceInferenceObservation{"Member", "tagBSTRBLOB", false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    EXPECT_TRUE(plan.supports("tag"));
    EXPECT_EQ(plan.apply("tagBSTRBLOB", {}), (InferredEntityNamespace{"BSTRBLOB", "tag"}));
    EXPECT_EQ(plan.apply("tagEvent", {}, true), (InferredEntityNamespace{"Event", "tag"}));
    EXPECT_EQ(plan.apply("Member", "tagBSTRBLOB").namespace_name, "tag::BSTRBLOB");

    const auto acronym_observations = std::array{
        EntityNamespaceInferenceObservation{"URLDownload", {}, false},
        EntityNamespaceInferenceObservation{"URLProtocol", {}, false},
        EntityNamespaceInferenceObservation{"URLMoniker", {}, false},
        EntityNamespaceInferenceObservation{"URLRequest", {}, false},
        EntityNamespaceInferenceObservation{"URLStream", {}, false},
        EntityNamespaceInferenceObservation{"URLSession", {}, false},
        EntityNamespaceInferenceObservation{"D3DDevice", {}, false},
        EntityNamespaceInferenceObservation{"D3DResource", {}, false},
        EntityNamespaceInferenceObservation{"D3DSurface", {}, false},
        EntityNamespaceInferenceObservation{"D3DTexture", {}, false},
        EntityNamespaceInferenceObservation{"D3DBuffer", {}, false},
        EntityNamespaceInferenceObservation{"D3DContext", {}, false},
    };
    const auto acronym_plan = EntityNamespaceInferencePlan::build(acronym_observations);
    EXPECT_EQ(acronym_plan.apply("URLDownload", {}), (InferredEntityNamespace{"Download", "URL"}));
    EXPECT_EQ(acronym_plan.apply("D3DDevice", {}), (InferredEntityNamespace{"Device", "D3D"}));
}

/// Verifies one-character name prefixes never become inferred namespace components.
TEST(CoreDomainTest, EntityNamespaceInferenceRequiresTwoCharacterComponents) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"xThing", {}, false},
        EntityNamespaceInferenceObservation{"xWidget", {}, false},
        EntityNamespaceInferenceObservation{"xObject", {}, false},
        EntityNamespaceInferenceObservation{"xTarget", {}, false},
        EntityNamespaceInferenceObservation{"xResult", {}, false},
        EntityNamespaceInferenceObservation{"xEntry", {}, false},
        EntityNamespaceInferenceObservation{"x_type_one", {}, false},
        EntityNamespaceInferenceObservation{"x_type_two", {}, false},
        EntityNamespaceInferenceObservation{"x_type_three", {}, false},
        EntityNamespaceInferenceObservation{"x_type_four", {}, false},
        EntityNamespaceInferenceObservation{"x_type_five", {}, false},
        EntityNamespaceInferenceObservation{"x_type_six", {}, false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    EXPECT_FALSE(plan.supports("x"));
    EXPECT_FALSE(plan.supports("x_type"));
    EXPECT_EQ(plan.apply("xThing", {}), (InferredEntityNamespace{"xThing", {}}));
    EXPECT_EQ(plan.apply("x_type_one", {}), (InferredEntityNamespace{"x_type_one", {}}));
}

/// Verifies member-only evidence cannot make one aggregate look like a frequent entity prefix.
TEST(CoreDomainTest, EntityNamespaceInferenceIgnoresIneligibleMemberObservations) {
    std::array<EntityNamespaceInferenceObservation, 9U> observations{
        EntityNamespaceInferenceObservation{"TYPEDESC_", "tag", false, true},
        EntityNamespaceInferenceObservation{"TYPEDESC_lptdesc", "tag", false, false},
        EntityNamespaceInferenceObservation{"TYPEDESC_lpadesc", "tag", false, false},
        EntityNamespaceInferenceObservation{"TYPEDESC_hreftype", "tag", false, false},
        EntityNamespaceInferenceObservation{"TYPEDESC_field_0", "tag", false, false},
        EntityNamespaceInferenceObservation{"TYPEDESC_vt", "tag", false, false},
        EntityNamespaceInferenceObservation{"TYPEDESC_tdescAlias", "tag", false, false},
        EntityNamespaceInferenceObservation{"TYPEDESC_tdescElem", "tag", false, false},
        EntityNamespaceInferenceObservation{"TYPEDESC_tdesc", "tag", false, false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    EXPECT_FALSE(plan.supports("TYPEDESC"));
    EXPECT_EQ(plan.apply("TYPEDESC_u_0", "tag"), (InferredEntityNamespace{"TYPEDESC_u_0", "tag"}));
    EXPECT_TRUE(EntityNamespaceInferencePlan::candidate_prefixes(observations[1]).count == 0U);
}

/// Verifies ordinary PascalCase word boundaries do not turn repeated type-name words into namespace prefixes.
TEST(CoreDomainTest, EntityNamespaceInferencePreservesPascalCaseEntityNames) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"ChildType0", {}, false},
        EntityNamespaceInferenceObservation{"ChildType1", {}, false},
        EntityNamespaceInferenceObservation{"ChildType2", {}, false},
        EntityNamespaceInferenceObservation{"ChildType3", {}, false},
        EntityNamespaceInferenceObservation{"ChildType4", {}, false},
        EntityNamespaceInferenceObservation{"ChildType5", {}, false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    EXPECT_FALSE(plan.supports("Child"));
    EXPECT_EQ(plan.apply("ChildType0", {}), (InferredEntityNamespace{"ChildType0", {}}));
}

/// Verifies shared leading prefixes, nested CRT namespaces, and the two-component depth limit.
TEST(CoreDomainTest, EntityNamespaceInferencePoolsPrefixSupportAndCapsNestedDepth) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"__crt_simd_element_traits_0", {}, false},
        EntityNamespaceInferenceObservation{"__crt_simd_element_traits_1", {}, false},
        EntityNamespaceInferenceObservation{"__crt_simd_pack_traits_0", {}, false},
        EntityNamespaceInferenceObservation{"__crt_simd_pack_traits_1", {}, false},
        EntityNamespaceInferenceObservation{"__crt_simd_element_traits_2", {}, false},
        EntityNamespaceInferenceObservation{"__crt_simd_pack_traits_2", {}, false},
        EntityNamespaceInferenceObservation{"__crt_seh_guarded_call_void", {}, false},
        EntityNamespaceInferenceObservation{"__crt_seh_guarded_call_short", {}, false},
        EntityNamespaceInferenceObservation{"__crt_seh_guarded_call_ushort", {}, false},
        EntityNamespaceInferenceObservation{"__crt_seh_guarded_call_int", {}, false},
        EntityNamespaceInferenceObservation{"__crt_seh_guarded_call_uint", {}, false},
        EntityNamespaceInferenceObservation{"__crt_seh_guarded_call_long", {}, false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);
    const auto simd = plan.apply("__crt_simd_element_traits_0", {});
    EXPECT_EQ(simd.namespace_name, "crt::simd");
    EXPECT_EQ(simd.name, "element_traits_0");
    const auto seh = plan.apply("__crt_seh_guarded_call_void", {});
    EXPECT_EQ(seh.namespace_name, "crt::seh");
    EXPECT_EQ(seh.name, "guarded_call_void");
}

/// Verifies arbitrary frequent prefixes are normalized after any leading underscore run, including namespace nodes.
TEST(CoreDomainTest, EntityNamespaceInferenceNormalizesArbitraryFrequentPrefixesAndNamespaceNodes) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"_vendor_codec_entity_one", {}, false},
        EntityNamespaceInferenceObservation{"_vendor_codec_entity_two", {}, false},
        EntityNamespaceInferenceObservation{"_vendor_codec_entity_three", {}, false},
        EntityNamespaceInferenceObservation{"_vendor_codec_entity_four", {}, false},
        EntityNamespaceInferenceObservation{"_vendor_codec_entity_five", {}, false},
        EntityNamespaceInferenceObservation{"_vendor_codec_entity_six", {}, false},
        EntityNamespaceInferenceObservation{"__acrt_get_policy_node_one", {}, true},
        EntityNamespaceInferenceObservation{"__acrt_get_policy_node_two", {}, true},
        EntityNamespaceInferenceObservation{"__acrt_get_policy_node_three", {}, true},
        EntityNamespaceInferenceObservation{"__acrt_get_policy_type_one", {}, false},
        EntityNamespaceInferenceObservation{"__acrt_get_policy_type_two", {}, false},
        EntityNamespaceInferenceObservation{"__acrt_get_policy_type_three", {}, false},
        EntityNamespaceInferenceObservation{"___project_plugin_api_entity_one", {}, false},
        EntityNamespaceInferenceObservation{"___project_plugin_api_entity_two", {}, false},
        EntityNamespaceInferenceObservation{"___project_plugin_api_entity_three", {}, false},
        EntityNamespaceInferenceObservation{"___project_plugin_api_entity_four", {}, false},
        EntityNamespaceInferenceObservation{"___project_plugin_api_entity_five", {}, false},
        EntityNamespaceInferenceObservation{"___project_plugin_api_entity_six", {}, false},
        EntityNamespaceInferenceObservation{"__imp_alloc", {}, false},
        EntityNamespaceInferenceObservation{"__imp_free", {}, false},
        EntityNamespaceInferenceObservation{"__imp_realloc", {}, false},
        EntityNamespaceInferenceObservation{"__imp_memcpy", {}, false},
        EntityNamespaceInferenceObservation{"__imp_memset", {}, false},
        EntityNamespaceInferenceObservation{"__imp_strlen", {}, false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    EXPECT_TRUE(plan.supports("vendor"));
    EXPECT_TRUE(plan.supports("vendor_codec"));
    EXPECT_TRUE(plan.supports("acrt"));
    EXPECT_FALSE(plan.supports("get"));
    EXPECT_FALSE(plan.supports("acrt_get"));
    EXPECT_TRUE(plan.supports("project"));
    EXPECT_TRUE(plan.supports("project_plugin"));
    EXPECT_TRUE(plan.supports("imp"));

    EXPECT_EQ(plan.apply("_vendor_codec_entity_one", {}),
              (InferredEntityNamespace{"entity_one", "vendor::codec"}));
    EXPECT_EQ(plan.apply("__acrt_get_policy_type_one", {}),
              (InferredEntityNamespace{"get_policy_type_one", "acrt"}));
    EXPECT_EQ(plan.apply("___project_plugin_api_entity_one", {}),
              (InferredEntityNamespace{"api_entity_one", "project::plugin"}));
    EXPECT_EQ(plan.apply("__imp_alloc", {}), (InferredEntityNamespace{"alloc", "imp"}));

    const auto namespace_node = plan.apply("__acrt_get_policy_node_one", {}, true);
    EXPECT_EQ(namespace_node.name, "get_policy_node_one");
    EXPECT_EQ(namespace_node.namespace_name, "acrt");
    EXPECT_EQ(plan.apply("Member", "__acrt_get_process_end_policy").namespace_name,
              "acrt::get_process_end_policy");

    std::array repeated_namespace_observations{
        EntityNamespaceInferenceObservation{"__acrt_get_process_end_policy", "parent_one", true},
        EntityNamespaceInferenceObservation{"__acrt_get_process_end_policy", "parent_two", true},
        EntityNamespaceInferenceObservation{"__acrt_get_process_end_policy", "parent_three", true},
        EntityNamespaceInferenceObservation{"__acrt_get_process_end_policy", "parent_four", true},
        EntityNamespaceInferenceObservation{"__acrt_get_process_end_policy", "parent_five", true},
        EntityNamespaceInferenceObservation{"__acrt_get_process_end_policy", "parent_six", true},
    };
    const auto repeated_namespace_plan = EntityNamespaceInferencePlan::build(repeated_namespace_observations);
    EXPECT_EQ(repeated_namespace_plan.apply("Member", "__acrt_get_process_end_policy").namespace_name,
              "acrt::get_process_end_policy");
}

/// Verifies common operation verbs are never inferred as namespaces from camel-case or underscore name prefixes.
TEST(CoreDomainTest, EntityNamespaceInferencePreservesOperationWordPrefixesAsEntityNames) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"getTime", {}, false},
        EntityNamespaceInferenceObservation{"getDate", {}, false},
        EntityNamespaceInferenceObservation{"getValue", {}, false},
        EntityNamespaceInferenceObservation{"getName", {}, false},
        EntityNamespaceInferenceObservation{"getState", {}, false},
        EntityNamespaceInferenceObservation{"getCount", {}, false},
        EntityNamespaceInferenceObservation{"setTime", {}, false},
        EntityNamespaceInferenceObservation{"setDate", {}, false},
        EntityNamespaceInferenceObservation{"setValue", {}, false},
        EntityNamespaceInferenceObservation{"setName", {}, false},
        EntityNamespaceInferenceObservation{"setState", {}, false},
        EntityNamespaceInferenceObservation{"setCount", {}, false},
        EntityNamespaceInferenceObservation{"findTime", {}, false},
        EntityNamespaceInferenceObservation{"findDate", {}, false},
        EntityNamespaceInferenceObservation{"findValue", {}, false},
        EntityNamespaceInferenceObservation{"findName", {}, false},
        EntityNamespaceInferenceObservation{"findState", {}, false},
        EntityNamespaceInferenceObservation{"findCount", {}, false},
        EntityNamespaceInferenceObservation{"is_ready", {}, false},
        EntityNamespaceInferenceObservation{"is_valid", {}, false},
        EntityNamespaceInferenceObservation{"is_active", {}, false},
        EntityNamespaceInferenceObservation{"is_open", {}, false},
        EntityNamespaceInferenceObservation{"is_empty", {}, false},
        EntityNamespaceInferenceObservation{"is_enabled", {}, false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    EXPECT_FALSE(plan.supports("get"));
    EXPECT_FALSE(plan.supports("set"));
    EXPECT_FALSE(plan.supports("find"));
    EXPECT_FALSE(plan.supports("is"));
    EXPECT_EQ(plan.apply("getTime", {}), (InferredEntityNamespace{"getTime", {}}));
    EXPECT_EQ(plan.apply("setValue", {}), (InferredEntityNamespace{"setValue", {}}));
    EXPECT_EQ(plan.apply("findUser", {}), (InferredEntityNamespace{"findUser", {}}));
    EXPECT_EQ(plan.apply("isReady", {}), (InferredEntityNamespace{"isReady", {}}));

    const std::array externally_supported_prefixes{
        std::string{"get"}, std::string{"set"}, std::string{"find"}, std::string{"acrt_get"}};
    const auto external_plan = EntityNamespaceInferencePlan::from_supported_prefixes(externally_supported_prefixes);
    EXPECT_FALSE(external_plan.supports("get"));
    EXPECT_FALSE(external_plan.supports("acrt_get"));
    EXPECT_EQ(external_plan.apply("getTime", {}), (InferredEntityNamespace{"getTime", {}}));
}

/// Verifies inferred namespace prefixes do not reintroduce components already present on the same qualified path.
TEST(CoreDomainTest, EntityNamespaceInferenceDoesNotRepeatInferredPathComponents) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"__crt_stdio_output_entity_one", {}, false},
        EntityNamespaceInferenceObservation{"__crt_stdio_output_entity_two", {}, false},
        EntityNamespaceInferenceObservation{"__crt_stdio_output_entity_three", {}, false},
        EntityNamespaceInferenceObservation{"__crt_stdio_output_entity_four", {}, false},
        EntityNamespaceInferenceObservation{"__crt_stdio_output_entity_five", {}, false},
        EntityNamespaceInferenceObservation{"__crt_stdio_output_entity_six", {}, false},
        EntityNamespaceInferenceObservation{"stream_output_adapter_one", {}, false},
        EntityNamespaceInferenceObservation{"stream_output_adapter_two", {}, false},
        EntityNamespaceInferenceObservation{"stream_output_adapter_three", {}, false},
        EntityNamespaceInferenceObservation{"stream_output_adapter_four", {}, false},
        EntityNamespaceInferenceObservation{"stream_output_adapter_five", {}, false},
        EntityNamespaceInferenceObservation{"stream_output_adapter_six", {}, false},
        EntityNamespaceInferenceObservation{"output_member_one", {}, false},
        EntityNamespaceInferenceObservation{"output_member_two", {}, false},
        EntityNamespaceInferenceObservation{"output_member_three", {}, false},
        EntityNamespaceInferenceObservation{"output_member_four", {}, false},
        EntityNamespaceInferenceObservation{"output_member_five", {}, false},
        EntityNamespaceInferenceObservation{"output_member_six", {}, false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    EXPECT_EQ(plan.apply_namespace_path(
                  "__crt_stdio_output::output::processor_char___crt_stdio_output::stream_output::"
                  "adapter_char___crt_stdio_output::positional::parameter::base_char___crt_stdio_output::"
                  "stream_output::adapter_char____::func"),
              "crt::stdio::output::processor_char___crt_stdio_output::stream::"
              "adapter_char___crt_stdio_output::positional::parameter::base_char___crt_stdio_output::"
              "adapter_char____::func");
    EXPECT_EQ(plan.apply_namespace_path("explicit::explicit"), "explicit::explicit");
    EXPECT_EQ(plan.apply("output_processor", "crt::stdio::output"),
              (InferredEntityNamespace{"processor", "crt::stdio::output"}));
}

/// Verifies namespace nodes and independently prefixed types contribute one vote each to shared support.
TEST(CoreDomainTest, EntityNamespaceInferenceSplitsSupportedExistingNamespaceSegments) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"rage_graphics_Actor", {}, false},
        EntityNamespaceInferenceObservation{"rage_graphics_Scene", {}, false},
        EntityNamespaceInferenceObservation{"rage_graphics_RenderTarget", {}, false},
        EntityNamespaceInferenceObservation{"rage_graphics_Shader", {}, false},
        EntityNamespaceInferenceObservation{"rage_graphics_Texture", {}, false},
        EntityNamespaceInferenceObservation{"rage_graphics", {}, true},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);
    EXPECT_EQ(plan.apply("Actor", "rage_graphics").namespace_name, "rage::graphics");
    const auto namespace_record = plan.apply("rage_graphics", {}, true);
    EXPECT_EQ(namespace_record.name, "graphics");
    EXPECT_EQ(namespace_record.namespace_name, "rage");
    const auto flattened_name = plan.apply("rage_graphics_draw", {});
    EXPECT_EQ(flattened_name.name, "draw");
    EXPECT_EQ(flattened_name.namespace_name, "rage::graphics");
}

/// Verifies a trailing-underscore owner contributes prefix evidence without losing its own name, allowing its
/// generated siblings and nested helper types to share one namespace and avoid repeating the namespace prefix.
TEST(CoreDomainTest, EntityNamespaceInferenceCountsTrailingOwnerPrefixAndStripsRepeatedTypePrefix) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"DEC_", "tag", false},
        EntityNamespaceInferenceObservation{"DEC_u_2", "tag", false},
        EntityNamespaceInferenceObservation{"DEC_u_8", "tag", false},
        EntityNamespaceInferenceObservation{"DEC_u_2_s_0", "tag::DEC", false},
        EntityNamespaceInferenceObservation{"DEC_u_8_s_0", "tag::DEC", false},
        EntityNamespaceInferenceObservation{"DEC", "tag", true},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    ASSERT_TRUE(plan.supports("DEC"));
    EXPECT_EQ(plan.apply("DEC_", "tag"), (InferredEntityNamespace{"DEC_", "tag"}));
    EXPECT_EQ(plan.apply("DEC_u_2", "tag"), (InferredEntityNamespace{"u_2", "tag::DEC"}));
    EXPECT_EQ(plan.apply("DEC_u_8", "tag"), (InferredEntityNamespace{"u_8", "tag::DEC"}));
    EXPECT_EQ(plan.apply("DEC_u_2_s_0", "tag::DEC"),
              (InferredEntityNamespace{"u_2_s_0", "tag::DEC"}));
    EXPECT_EQ(plan.apply("DEC_u_8_s_0", "tag::DEC"),
              (InferredEntityNamespace{"u_8_s_0", "tag::DEC"}));
}

/// Verifies flattened mixed-case prefixes are inferred as nested namespaces across GZF-style type names.
TEST(CoreDomainTest, EntityNamespaceInferenceSplitsRepeatedCaseAndUnderscorePrefixes) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"tagDEC_u_2", "tag", false},
        EntityNamespaceInferenceObservation{"tagDEC_u_8", "tag", false},
        EntityNamespaceInferenceObservation{"tagDEC_u_2_s_0", "tag", false},
        EntityNamespaceInferenceObservation{"tagDEC_u_8_s_0", "tag", false},
        EntityNamespaceInferenceObservation{"tagDEC", "tag", true},
        EntityNamespaceInferenceObservation{"tagDEC_owner", "tag", false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    EXPECT_TRUE(plan.supports("DEC"));
    EXPECT_EQ(plan.apply("tagDEC_u_2", "tag"), (InferredEntityNamespace{"u_2", "tag::DEC"}));
    EXPECT_EQ(plan.apply("tagDEC_u_2_s_0", "tag"),
              (InferredEntityNamespace{"u_2_s_0", "tag::DEC"}));
}

/// Verifies a single namespace and its member types do not multiply namespace-prefix support.
TEST(CoreDomainTest, EntityNamespaceInferenceDoesNotCountOneNamespaceOncePerMember) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"TYPEDESC", "tag", true},
        EntityNamespaceInferenceObservation{"lptdesc", "tag::TYPEDESC", false},
        EntityNamespaceInferenceObservation{"lpadesc", "tag::TYPEDESC", false},
        EntityNamespaceInferenceObservation{"hreftype", "tag::TYPEDESC", false},
        EntityNamespaceInferenceObservation{"field_0", "tag::TYPEDESC", false},
        EntityNamespaceInferenceObservation{"vt", "tag::TYPEDESC", false},
        EntityNamespaceInferenceObservation{"tdescAlias", "tag::TYPEDESC", false},
        EntityNamespaceInferenceObservation{"tdescElem", "tag::TYPEDESC", false},
        EntityNamespaceInferenceObservation{"tdesc", "tag::TYPEDESC", false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    EXPECT_FALSE(plan.supports("TYPEDESC"));
    EXPECT_EQ(plan.apply("TYPEDESC_u_0", "tag::TYPEDESC").namespace_name, "tag::TYPEDESC");
}

/// Verifies an existing source namespace component is removed from a repeated entity prefix, even when it is a
/// singleton scope and does not qualify as a frequency-inferred prefix.
TEST(CoreDomainTest, EntityNamespaceInferenceRemovesRepeatedExistingParentComponent) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"u_0_s_0_u_8", "tag::PROPVARIANT::u_0", false},
        EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_1_u_8", "tag::VARIANT::u_0", false},
        EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_2_u_8", "tag::VARIANT::u_0", false},
        EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_3_u_8", "tag::VARIANT::u_0", false},
        EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_4_u_8", "tag::VARIANT::u_0", false},
        EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_5_u_8", "tag::VARIANT::u_0", false},
        EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_6_u_8", "tag::VARIANT::u_0", false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);

    EXPECT_FALSE(plan.supports("u_0"));
    EXPECT_EQ(plan.apply("u_0_s_0_u_8", "tag::PROPVARIANT::u_0"),
              (InferredEntityNamespace{"s_0_u_8", "tag::PROPVARIANT"}));
    EXPECT_EQ(plan.apply("u_0_function", "tag::PROPVARIANT::u_0"),
              (InferredEntityNamespace{"function", "tag::PROPVARIANT"}));
    const auto flattened_ordinal_type = plan.apply("tagVARIANT_u_0_s_0_u_8", "tag::VARIANT::u_0");
    EXPECT_EQ(flattened_ordinal_type.name, "s_0_u_8");
    EXPECT_EQ(flattened_ordinal_type.namespace_name, "tag::VARIANT");
    EXPECT_EQ(plan.apply("PROPVARIANT_", "tag::PROPVARIANT"),
              (InferredEntityNamespace{"PROPVARIANT_", "tag::PROPVARIANT"}));
}

/// Verifies namespace entities with long flattened names use their supported leading prefixes even when the complete
/// component contains repeated underscores that make it invalid as one C++ namespace candidate.
TEST(CoreDomainTest, EntityNamespaceInferenceSplitsLongCrtNamespaceEntitiesAndPaths) {
    const std::array namespace_components{
        std::string_view{"__crt_unique_heap_ptr_char___crt_internal_free_policy"},
        std::string_view{"__crt_unique_heap_ptr_lconv___crt_internal_free_policy"},
        std::string_view{"__crt_unique_heap_ptr_long___crt_internal_free_policy"},
        std::string_view{"__crt_unique_heap_ptr_unsigned_char___crt_internal_free_policy"},
        std::string_view{"__crt_unique_heap_ptr_unsigned_short___crt_internal_free_policy"},
        std::string_view{"__crt_unique_heap_ptr_void___crt_internal_free_policy"},
        std::string_view{"__crt_simd_element_traits_0_unsigned_char___a46655c7"},
        std::string_view{"__crt_simd_element_traits_0_unsigned_short___465205af"},
        std::string_view{"__crt_simd_element_traits_1_unsigned_char___81a3c6a2"},
        std::string_view{"__crt_simd_element_traits_1_unsigned_short___e10e7d78"},
        std::string_view{"__crt_simd_traits_0_unsigned_char___b1d25fe4"},
        std::string_view{"__crt_simd_traits_0_unsigned_short___562f24f2"},
    };
    std::vector<EntityNamespaceInferenceObservation> observations;
    observations.reserve(namespace_components.size());
    for (const auto component : namespace_components)
        observations.push_back({component, {}, true});

    const auto plan = EntityNamespaceInferencePlan::build(observations);
    ASSERT_TRUE(plan.supports("crt_unique"));
    ASSERT_TRUE(plan.supports("crt_simd"));

    const auto unique_path = plan.apply("FunctionPointer", namespace_components.front());
    EXPECT_EQ(unique_path.namespace_name, "crt::unique::heap_ptr_char___crt_internal_free_policy");
    const auto unique_namespace = plan.apply(namespace_components.front(), {}, true);
    EXPECT_EQ(unique_namespace.name, "heap_ptr_char___crt_internal_free_policy");
    EXPECT_EQ(unique_namespace.namespace_name, "crt::unique");

    const auto simd_path = plan.apply("ElementTraits", namespace_components[6U]);
    EXPECT_EQ(simd_path.namespace_name, "crt::simd::element_traits_0_unsigned_char___a46655c7");
    const auto simd_namespace = plan.apply(namespace_components[6U], {}, true);
    EXPECT_EQ(simd_namespace.name, "element_traits_0_unsigned_char___a46655c7");
    EXPECT_EQ(simd_namespace.namespace_name, "crt::simd");
}

/// Verifies unsupported and invalid components preserve their original names and namespace paths.
TEST(CoreDomainTest, EntityNamespaceInferencePreservesUnmatchedAndInvalidPrefixes) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"bad-prefix_one", {}, false},
        EntityNamespaceInferenceObservation{"bad-prefix_two", {}, false},
        EntityNamespaceInferenceObservation{"bad-prefix_three", {}, false},
        EntityNamespaceInferenceObservation{"bad-prefix_four", {}, false},
        EntityNamespaceInferenceObservation{"bad-prefix_five", {}, false},
        EntityNamespaceInferenceObservation{"bad-prefix_six", {}, false},
        EntityNamespaceInferenceObservation{"class_type", {}, false},
        EntityNamespaceInferenceObservation{"class_object", {}, false},
        EntityNamespaceInferenceObservation{"class_layout", {}, false},
        EntityNamespaceInferenceObservation{"class_record", {}, false},
        EntityNamespaceInferenceObservation{"class_symbol", {}, false},
        EntityNamespaceInferenceObservation{"class_value", {}, false},
        EntityNamespaceInferenceObservation{"concept_type", {}, false},
        EntityNamespaceInferenceObservation{"concept_object", {}, false},
        EntityNamespaceInferenceObservation{"concept_layout", {}, false},
        EntityNamespaceInferenceObservation{"concept_record", {}, false},
        EntityNamespaceInferenceObservation{"concept_symbol", {}, false},
        EntityNamespaceInferenceObservation{"concept_value", {}, false},
        EntityNamespaceInferenceObservation{"std_type", {}, false},
        EntityNamespaceInferenceObservation{"std_object", {}, false},
        EntityNamespaceInferenceObservation{"std_layout", {}, false},
        EntityNamespaceInferenceObservation{"std_record", {}, false},
        EntityNamespaceInferenceObservation{"std_symbol", {}, false},
        EntityNamespaceInferenceObservation{"std_value", {}, false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);
    EXPECT_EQ(plan.apply("bad-prefix_one", "unchanged_scope"),
              (InferredEntityNamespace{"bad-prefix_one", "unchanged_scope"}));
    EXPECT_FALSE(plan.supports("class"));
    EXPECT_EQ(plan.apply("class_type", {}).name, "class_type");
    EXPECT_FALSE(plan.supports("concept"));
    EXPECT_EQ(plan.apply("concept_type", {}).name, "concept_type");
    EXPECT_FALSE(plan.supports("std"));
    EXPECT_EQ(plan.apply("std_type", {}).name, "std_type");
    EXPECT_EQ(plan.apply("Physics_actor", {}).name, "Physics_actor");
}

/// Keeps Ghidra PE export ordinal labels intact because their spelling carries export-category metadata.
TEST(CoreDomainTest, EntityNamespaceInferencePreservesGhidraOrdinalExportMarkers) {
    const std::array observations{
        EntityNamespaceInferenceObservation{"Ordinal_1", {}, false},
        EntityNamespaceInferenceObservation{"Ordinal_2", {}, false},
        EntityNamespaceInferenceObservation{"Ordinal_3", {}, false},
        EntityNamespaceInferenceObservation{"Ordinal_4", {}, false},
        EntityNamespaceInferenceObservation{"Ordinal_5", {}, false},
        EntityNamespaceInferenceObservation{"Ordinal_6", {}, false},
    };
    const auto plan = EntityNamespaceInferencePlan::build(observations);
    EXPECT_FALSE(plan.supports("Ordinal"));
    EXPECT_EQ(plan.apply("Ordinal_1", {}), (InferredEntityNamespace{"Ordinal_1", {}}));
}

/// Verifies reused old spellings resolve by ID and exact current paths stay attached to the new namespace.
TEST(CoreDomainTest, ReusedNamespacePathDoesNotAliasStableNamespaceIds) {
    const std::array mappings{
        NamespacePathMapping{"engine", "eng", NamespaceId{"namespace-renamed-engine"}},
        NamespacePathMapping{"engine", "engine", NamespaceId{"namespace-new-engine"}},
    };
    const auto index = index_namespace_path_mappings(mappings);

    EXPECT_EQ(current_namespace_path(index, NamespaceId{"namespace-renamed-engine"}, "engine"), "eng");
    EXPECT_EQ(current_namespace_path(index, NamespaceId{"namespace-new-engine"}, "engine"), "engine");
    EXPECT_EQ(current_namespace_path(index, "engine::Entity"), "engine::Entity");
}

/// Verifies that address arithmetic preserves space identity and rejects overflow.
TEST(CoreDomainTest, AddressArithmeticIsCheckedAndSpaceAware) {
    const Address address{AddressSpaceId{"ram"}, 0x1000};
    const auto next = address.add(0x20);
    ASSERT_TRUE(next.has_value());
    EXPECT_EQ(next->space.name(), "ram");
    EXPECT_EQ(next->offset, 0x1020U);
    const Address maximum{AddressSpaceId{"ram"}, std::numeric_limits<std::uint64_t>::max()};
    const Address register_address{AddressSpaceId{"register"}, 0x1000};
    EXPECT_FALSE(maximum.add(1));
    EXPECT_NE(address, register_address);
}

/// Verifies that compact address-space identities preserve canonical names, lexical ordering, and hash behavior.
TEST(CoreDomainTest, AddressSpaceIdsInternNamesWithoutChangingValueSemantics) {
    static_assert(sizeof(AddressSpaceId) == sizeof(const std::string*));

    const AddressSpaceId common_first{"ram"};
    const AddressSpaceId common_second{std::string{"ram"}};
    const std::string dynamic_name{"provider:overlay"};
    const AddressSpaceId dynamic_first{dynamic_name};
    const AddressSpaceId dynamic_second{dynamic_name};
    const AddressSpaceId empty_space;

    EXPECT_EQ(&common_first.name(), &common_second.name());
    EXPECT_EQ(&dynamic_first.name(), &dynamic_second.name());
    EXPECT_EQ(dynamic_first, dynamic_second);
    EXPECT_EQ(std::hash<AddressSpaceId>{}(dynamic_first), std::hash<AddressSpaceId>{}(dynamic_second));
    EXPECT_TRUE(empty_space.empty());
    EXPECT_TRUE(empty_space.name().empty());

    const Address alpha{AddressSpaceId{"alpha-space"}, 7U};
    const Address zeta{AddressSpaceId{"zeta-space"}, 7U};
    EXPECT_LT(alpha, zeta);
}

/// Verifies that overlapping and adjacent ranges are normalized while other spaces remain distinct.
TEST(CoreDomainTest, AddressRangeSetNormalizesInclusiveRanges) {
    AddressRangeSet ranges;
    ranges.add(AddressRange{Address{AddressSpaceId{"ram"}, 10}, Address{AddressSpaceId{"ram"}, 20}});
    ranges.add(AddressRange{Address{AddressSpaceId{"ram"}, 21}, Address{AddressSpaceId{"ram"}, 30}});
    ranges.add(AddressRange{Address{AddressSpaceId{"register"}, 0}, Address{AddressSpaceId{"register"}, 4}});
    ASSERT_EQ(ranges.ranges().size(), 2U);
    EXPECT_TRUE(ranges.contains(Address{AddressSpaceId{"ram"}, 25}));
    EXPECT_FALSE(ranges.contains(Address{AddressSpaceId{"ram"}, 31}));
    EXPECT_TRUE(ranges.contains(Address{AddressSpaceId{"register"}, 4}));
}

/// Verifies conditional leaders, target/fallthrough edges, and legacy body-range recovery without stored starts.
TEST(CoreDomainTest, BasicBlockBuilderSplitsConditionalBranchAndPreservesReachability) {
    const AddressSpaceId ram{"ram"};
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-conditional"}, Address{ram, 0x1000}};
    function.instruction_starts = {0x1000, 0x1002, 0x1004, 0x1006};
    function.body.add(AddressRange{Address{ram, 0x1000}, Address{ram, 0x1006}});

    // Creates compact deterministic decoded rows while keeping the conditional target explicit.
    const auto make_instruction = [&](std::uint64_t address, FlowKind kind, std::optional<std::uint64_t> target,
                                      std::size_t length) {
        Instruction instruction;
        instruction.key.address = Address{ram, address};
        instruction.length = length;
        instruction.flow.kind = kind;
        instruction.flow.target = target ? std::optional<Address>{Address{ram, *target}} : std::nullopt;
        instruction.flow.has_fallthrough = kind != FlowKind::return_op;
        instruction.flow.terminal = kind == FlowKind::return_op;
        return instruction;
    };
    const std::vector<Instruction> instructions{
        make_instruction(0x1000, FlowKind::none, std::nullopt, 2),
        make_instruction(0x1002, FlowKind::conditional_branch, 0x1006, 2),
        make_instruction(0x1004, FlowKind::none, std::nullopt, 2),
        make_instruction(0x1006, FlowKind::return_op, std::nullopt, 1),
    };

    const auto blocks = build_basic_blocks(function, instructions);
    ASSERT_EQ(blocks.size(), 3U);
    EXPECT_EQ(blocks[0].instruction_starts, (std::vector<std::uint64_t>{0x1000, 0x1002}));
    EXPECT_EQ(blocks[1].instruction_starts, (std::vector<std::uint64_t>{0x1004}));
    EXPECT_EQ(blocks[2].instruction_starts, (std::vector<std::uint64_t>{0x1006}));
    EXPECT_EQ(blocks[0].successors, (std::vector<EntityId>{blocks[2].id, blocks[1].id}));
    EXPECT_EQ(blocks[1].successors, (std::vector<EntityId>{blocks[2].id}));
    EXPECT_EQ(blocks[2].predecessors, (std::vector<EntityId>{blocks[0].id, blocks[1].id}));

    // Old function events have body ranges but no instruction-start list, so replay recovery must find the same
    // leaders.
    auto legacy_snapshot = function;
    legacy_snapshot.instruction_starts.clear();
    const auto recovered_blocks = build_basic_blocks(legacy_snapshot, instructions);
    ASSERT_EQ(recovered_blocks.size(), 3U);
    EXPECT_EQ(recovered_blocks[0].instruction_starts, blocks[0].instruction_starts);
    EXPECT_EQ(recovered_blocks[1].instruction_starts, blocks[1].instruction_starts);
    EXPECT_EQ(recovered_blocks[2].instruction_starts, blocks[2].instruction_starts);
    EXPECT_EQ(recovered_blocks[0].successors, blocks[0].successors);
}

/// Verifies the bounded instruction-index CFG path preserves the complete graph without walking unrelated rows.
TEST(CoreDomainTest, BasicBlockBuilderMatchesBoundedInstructionIndices) {
    const AddressSpaceId ram{"ram"};
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-indexed-cfg"}, Address{ram, 0x1000}};
    function.instruction_starts = {0x1000, 0x1002, 0x1004, 0x1006};
    function.body.add(AddressRange{Address{ram, 0x1000}, Address{ram, 0x1006}});

    // The branch target and terminal row exercise successor and predecessor reconstruction through the subset path.
    const auto make_instruction = [&](std::uint64_t address, FlowKind kind, std::optional<std::uint64_t> target,
                                      std::size_t length) {
        Instruction instruction;
        instruction.key.address = Address{ram, address};
        instruction.length = length;
        instruction.flow.kind = kind;
        instruction.flow.target = target ? std::optional<Address>{Address{ram, *target}} : std::nullopt;
        instruction.flow.has_fallthrough = kind != FlowKind::return_op;
        instruction.flow.terminal = kind == FlowKind::return_op;
        return instruction;
    };
    const std::vector<Instruction> instructions{
        make_instruction(0x1000, FlowKind::none, std::nullopt, 2),
        make_instruction(0x1002, FlowKind::conditional_branch, 0x1006, 2),
        make_instruction(0x1004, FlowKind::none, std::nullopt, 2),
        make_instruction(0x1006, FlowKind::return_op, std::nullopt, 1),
        make_instruction(0x2000, FlowKind::return_op, std::nullopt, 1),
    };
    const std::array<std::size_t, 4U> function_instruction_indices{0U, 1U, 2U, 3U};

    const auto expected = build_basic_blocks(function, instructions);
    const auto actual =
        build_basic_blocks_from_instruction_indices(function, instructions, function_instruction_indices);
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index) {
        EXPECT_EQ(actual[index].id, expected[index].id);
        EXPECT_EQ(actual[index].kind, expected[index].kind);
        EXPECT_EQ(actual[index].instruction_starts, expected[index].instruction_starts);
        EXPECT_EQ(actual[index].successors, expected[index].successors);
        EXPECT_EQ(actual[index].predecessors, expected[index].predecessors);
        ASSERT_EQ(actual[index].ranges.ranges().size(), expected[index].ranges.ranges().size());
        for (std::size_t range_index = 0; range_index < expected[index].ranges.ranges().size(); ++range_index) {
            EXPECT_EQ(actual[index].ranges.ranges()[range_index].start,
                      expected[index].ranges.ranges()[range_index].start);
            EXPECT_EQ(actual[index].ranges.ranges()[range_index].end,
                      expected[index].ranges.ranges()[range_index].end);
        }
    }
    const std::array<std::size_t, 1U> invalid_instruction_indices{instructions.size()};
    EXPECT_THROW(static_cast<void>(build_basic_blocks_from_instruction_indices(
                     function, instructions, invalid_instruction_indices)),
                 std::out_of_range);
}

/// Verifies that one function's address ranges can be resolved without a project-wide instruction membership index.
TEST(CoreDomainTest, FunctionInstructionIndicesSeekOnlyNormalizedBodyRanges) {
    const AddressSpaceId ram{"ram"};
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-range-seek"}, Address{ram, 0x1000}};
    function.body.add(AddressRange{Address{ram, 0x1000}, Address{ram, 0x1004}});
    function.body.add(AddressRange{Address{ram, 0x2000}, Address{ram, 0x2004}});
    std::vector<Instruction> instructions;
    for (const auto address : {0x0ff0U, 0x1000U, 0x1002U, 0x1004U, 0x1800U, 0x2000U, 0x2004U, 0x3000U}) {
        Instruction instruction;
        instruction.key.address = Address{ram, address};
        instruction.length = 1U;
        instructions.push_back(std::move(instruction));
    }

    EXPECT_EQ(instruction_indices_in_function(function, instructions), (std::vector<std::size_t>{1U, 2U, 3U, 5U, 6U}));
}

/// Verifies that formatted addresses accepted by diagnostics also parse back into the same domain value.
TEST(CoreDomainTest, AddressFactoryParsesFormattedHexOffsets) {
    AddressFactory factory{
        {AddressSpaceDescriptor{AddressSpaceId{"ram"}, AddressSpaceKind::ram, 64, 1, 8, false, false, true}}};
    const Address original{AddressSpaceId{"ram"}, 0x140001000};
    const auto parsed = factory.parse(format_address(original));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(*parsed, original);
}

/// Verifies canonical function identities preserve the entry address as uppercase hexadecimal.
TEST(CoreDomainTest, FunctionIdentityUsesUppercaseHexEntry) {
    EXPECT_EQ(make_function_identifier(0x140002140U), "FUN_140002140");
    EXPECT_EQ(make_function_identifier(0), "FUN_0");
}

/// Verifies the configured digest provider against standard vectors that exercise empty and non-empty messages.
TEST(CoreDomainTest, Sha256DigestMatchesKnownVectors) {
    EXPECT_EQ(sha256_digest_hex(""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    EXPECT_EQ(sha256_digest_hex("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    // Binary PE bytes use the span overload directly so large images do not need an intermediate string copy.
    const std::array<std::uint8_t, 3U> binary_abc{'a', 'b', 'c'};
    EXPECT_EQ(sha256_digest_hex(binary_abc),
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

/// Verifies that the shared decoder snapshot preserves native p-code metadata while using canonical storage values.
TEST(CoreDomainTest, DecodedInstructionRetainsSharedPcodeFacts) {
    const StorageLocation register_value{"register", 8, 8};
    const StorageLocation immediate{"const", 5, 8};
    DecodedInstruction instruction;
    instruction.address = 0x401000;
    instruction.length = 3;
    instruction.bytes = {0x48, 0x89, 0xc8};
    instruction.operands.push_back(DecodedOperand{"rax", OperandKind::register_value, 8, {0xff}, {}});
    instruction.pcode.push_back(PcodeOp{PcodeOpcode::copy, register_value, {immediate}, AddressSpaceId{"ram"}, 4, 0});

    ASSERT_EQ(instruction.pcode.size(), 1U);
    EXPECT_EQ(instruction.pcode.front().output, register_value);
    EXPECT_EQ(instruction.pcode.front().inputs.front(), immediate);
    EXPECT_EQ(instruction.pcode.front().memory_space->name(), "ram");
    EXPECT_EQ(instruction.pcode.front().sequence_index, 4U);
    EXPECT_EQ(instruction.pcode.front().source_operand, 0U);
}

/// Verifies that event payload fields escape separators and round-trip deterministically.
TEST(CoreDomainTest, EventFieldsRoundTripEscapedValues) {
    const auto encoded = events::encode_fields({{"name", "a;b=c"}, {"space", "ram"}});
    const auto decoded = events::decode_fields(encoded);
    ASSERT_EQ(decoded.size(), 2U);
    EXPECT_EQ(decoded.at("name"), "a;b=c");
    EXPECT_EQ(decoded.at("space"), "ram");
    EXPECT_EQ(events::checksum("abc"), events::checksum("abc"));
    EXPECT_NE(events::checksum("abc"), events::checksum("abd"));
}

} // namespace
} // namespace recode::core::tests
