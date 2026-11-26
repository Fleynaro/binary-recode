module recode.runtime.rpc.service.backend_source_rpc;

import std;

namespace recode::runtime::rpc::service {

[[nodiscard]] core::Result<void>
BackendSourceRpcService::publish_queued_function_source(const core::FunctionSnapshot& function, const decompilation_index::FunctionArtifactEnvelope& artifact, const core::Decompilation* native_decompilation) {
    telemetry::Span span{"source.function.task_publish", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.task.id", static_cast<std::int64_t>(artifact.task_id));
    span.attribute("recode.function.id", function.key.entity.value());
    span.attribute("recode.artifact.input_revision", static_cast<std::int64_t>(artifact.project_revision));
    constexpr auto maximum_state_lock_wait = std::chrono::seconds{30};
    constexpr auto slow_mutex_wait_warning = std::chrono::seconds{1};
    const auto initial_lock_started_at = std::chrono::steady_clock::now();
    std::unique_lock state_lock{context_.state_mutex, std::defer_lock};
    bool initial_state_wait_warned{};
    while (!state_lock.try_lock()) {
        // A lock-held RPC may begin waiting after this publisher starts. Recheck the handoff signal so the task
        // does not occupy a worker while waiting for a mutex held by the RPC awaiting this same queue lane.
        if (context_.queued_task_waiters.load(std::memory_order_acquire) != 0U)
            break;
        const auto wait = std::chrono::steady_clock::now() - initial_lock_started_at;
        if (!initial_state_wait_warned && wait >= slow_mutex_wait_warning) {
            initial_state_wait_warned = true;
            telemetry::log(
                telemetry::Severity::warning, "source",
                "Queued function publication is waiting for the project state lock",
                std::array{telemetry::Field{"recode.function.id", function.key.entity.value()},
                           telemetry::Field{"recode.source.task.wait_stage", std::string{"initial_state_mutex"}},
                           telemetry::Field{"recode.source.task.wait_ms",
                                            std::chrono::duration_cast<std::chrono::milliseconds>(wait).count()}});
        }
        if (wait >= maximum_state_lock_wait) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Timed out waiting for the project state lock before generated-source publication",
                "The durable function artifact is retained; retry source publication after the active project "
                "request completes.");
            span.attribute("recode.source.task.initial_state_lock_wait_ms",
                           std::chrono::duration_cast<std::chrono::milliseconds>(wait).count());
            span.fail(error, "initial_state_lock_timeout");
            return std::unexpected(error);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    if (!context_.project_state.facade || artifact.function_identity != function.key.entity.value()) {
        const auto error = core::Error::make(core::DiagnosticCode::conflict,
                                             "Generated-source task no longer matches the active project function");
        span.fail(error, "stale_project_snapshot");
        return std::unexpected(error);
    }
    const auto project_id = context_.project_state.descriptor.id;
    const auto project_root = context_.project_state.descriptor.rootPath;
    auto project_query = context_.project_state.facade->query();
    if (!project_query) {
        const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                             "The active project query is unavailable during source publication");
        span.fail(error, "query_unavailable");
        return std::unexpected(error);
    }
    const auto project_revision_at_start = project_query->current_revision().value;
    const auto source_overlay_revision_at_start = context_.source_state.source_revision;
    const auto automatic_layout_revision_at_start =
        context_.source_state.generated_function_layout_revision.load(std::memory_order_acquire);
    const bool has_process_local_overlays = has_process_local_source_overlays(function.key.entity.value());
    span.attribute("recode.source.task.initial_state_lock_wait_ms",
                   std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                         initial_lock_started_at)
                       .count());
    if (state_lock.owns_lock())
        state_lock.unlock();
    project_query = project_query->pinned_snapshot();
    if (!project_query) {
        const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                             "The active project query could not be pinned for source publication");
        span.fail(error, "query_snapshot_unavailable");
        return std::unexpected(error);
    }

    bool has_saved_source{};
    bool has_builder_input{};
    std::optional<JsonValue> task_envelope;
    const auto artifact_parse_started_at = std::chrono::steady_clock::now();
    try {
        task_envelope = JsonValue::parse(artifact.artifact_json);
        if (const auto* presentation = task_envelope->find("rpcArtifact");
            presentation && presentation->is_object()) {
            const auto* source_text = presentation->find("source");
            has_saved_source = source_text != nullptr && source_text->is_string() && !source_text->string().empty();
        }
        has_builder_input = task_envelope->find("rpcBuildInput") != nullptr;
    } catch (const std::exception&) {
        // A fresh native snapshot repairs malformed legacy envelopes in this same leased source task.
    }
    const auto artifact_parse_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                               std::chrono::steady_clock::now() - artifact_parse_started_at)
                                               .count();
    if (!has_saved_source && !has_builder_input) {
        const auto error = core::Error::make(
            core::DiagnosticCode::unsupported, "Durable function artifact lacks generated-source builder inputs",
            "Refresh the function through the source task so the current native artifact is stored first.");
        span.fail(error, "legacy_artifact_upgrade");
        return std::unexpected(error);
    }
    try {
        telemetry::Span preparation_span{"source.function.artifact.prepare", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "source"};
        preparation_span.attribute("recode.source.artifact.json_parse_elapsed_us", artifact_parse_elapsed_us);
        std::string generated_source;
        std::optional<core::FunctionSignature> generated_signature = function.signature;
        const JsonValue* presentation = task_envelope->find("rpcArtifact");
        const JsonValue* presented_source =
            presentation != nullptr && presentation->is_object() ? presentation->find("source") : nullptr;
        const bool has_current_presentation = presentation != nullptr &&
                                              GeneratedFunctionArtifact::has_current_presentation_schema(*presentation);
        const bool has_current_saved_source = presented_source != nullptr && presented_source->is_string() &&
                                              !presented_source->string().empty() && has_current_presentation;
        preparation_span.attribute("recode.source.artifact.has_saved_source", has_saved_source);
        preparation_span.attribute("recode.source.artifact.has_builder_input", has_builder_input);
        preparation_span.attribute("recode.source.artifact.has_current_presentation", has_current_presentation);
        preparation_span.attribute("recode.source.artifact.has_process_local_overlays", has_process_local_overlays);

        if (has_current_saved_source && !has_process_local_overlays) {
            // Native decompilation already persisted the current source presentation beside its builder input.
            // Reuse only its source and ABI here; restoring the complete High-Pcode/map DTO duplicates work that
            // the RPC reader will perform lazily and serializes every file publisher behind unnecessary parsing.
            generated_source = presented_source->string();
            if (!generated_signature)
                generated_signature = signature_from_durable_artifact(artifact, *task_envelope);
            preparation_span.attribute("recode.source.artifact.preparation_path", "durable_presentation");
            preparation_span.result("source_reused");
        } else if (has_builder_input) {
            // Session-only names/types must be layered over this lease's immutable native result. Passing the live
            // query avoids enqueueing a successor task while this worker still owns the current lease.
            const auto rebuild_started_at = std::chrono::steady_clock::now();
            auto source_function = function;
            if (!source_function.signature)
                source_function.signature = signature_from_durable_artifact(artifact, *task_envelope);
            std::optional<core::Decompilation> restored_native;
            const core::Decompilation* builder_input = native_decompilation;
            if (builder_input == nullptr) {
                restored_native.emplace(source::GeneratedFunctionArtifactBuilder::restore_from_durable(
                    source_function, *task_envelope, source::GeneratedFunctionArtifactBuildMode::source_text));
                builder_input = std::addressof(*restored_native);
            }
            const auto generated =
                generated_function_artifact(source_function, builder_input, nullptr, project_query, &*task_envelope,
                                            false, false, source::GeneratedFunctionArtifactBuildMode::source_text);
            if (!generated)
                throw std::runtime_error("Generated function artifact could not be restored for disk publication");
            generated_source = generated->source;
            generated_signature = generated->signature;
            preparation_span.attribute("recode.source.artifact.preparation_path",
                                       native_decompilation != nullptr ? "rebuilt_from_live_decompilation"
                                       : has_process_local_overlays    ? "rebuilt_for_overlays"
                                                                       : "rebuilt_stale_source");
            preparation_span.result("source_rebuilt");
            preparation_span.attribute(
                "recode.source.artifact.source_text_rebuild_elapsed_us",
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                      rebuild_started_at)
                    .count());
        } else {
            if (presentation == nullptr || !presentation->is_object() || presented_source == nullptr ||
                !presented_source->is_string())
                throw std::runtime_error("Legacy task artifact has no generated-source presentation");
            generated_source = presented_source->string();
            if (!generated_signature)
                generated_signature = signature_from_durable_artifact(artifact, *task_envelope);
            preparation_span.attribute("recode.source.artifact.preparation_path", "legacy_presentation");
            preparation_span.result("source_reused");
        }
        if (generated_source.empty())
            throw std::runtime_error("The generated function source is empty");

        const auto output_layout_started_at = std::chrono::steady_clock::now();
        auto source_relative = source::GeneratedSourceRepository::function_source_relative_path(
            function, ".cpp", context_.query_state.project_function_count);
        auto header_relative = source::GeneratedSourceRepository::function_source_relative_path(
            function, ".h", context_.query_state.project_function_count);
        auto file_layouts = existing_function_file_layouts(function, source_relative, header_relative, project_query);
        const bool shared_layout_fast_path = file_layouts.has_value();
        const auto output_layout_resolution_elapsed_us =
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                  output_layout_started_at)
                .count();
        preparation_span.attribute(
            "recode.source.artifact.output_layout_resolution_elapsed_us", output_layout_resolution_elapsed_us);
        span.attribute("recode.source.task.file_layout_lookup_elapsed_us", output_layout_resolution_elapsed_us);
        const auto default_header = source::GeneratedSourceRepository::function_artifact_default_include_path(
                                        function, context_.query_state.project_function_count)
                                        .generic_string();
        const auto assigned_header = header_relative.generic_string();
        if (default_header != assigned_header) {
            const auto default_include = "#include \"" + default_header + "\"";
            const auto assigned_include = "#include \"" + assigned_header + "\"";
            if (const auto include = generated_source.find(default_include); include != std::string::npos) {
                if (assigned_header.empty()) {
                    const auto line_end = generated_source.find('\n', include);
                    generated_source.erase(include, line_end == std::string::npos
                                                        ? generated_source.size() - include
                                                        : line_end + 1U - include);
                } else {
                    generated_source.replace(include, default_include.size(), assigned_include);
                }
            }
        }
        const auto header_render_started_at = std::chrono::steady_clock::now();
        const auto generated_header =
            assigned_header.empty()
                ? std::string{}
                : generated_function_header(function, generated_source, generated_signature, project_query);
        preparation_span.attribute(
            "recode.source.artifact.header_render_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                  header_render_started_at)
                .count());
        const auto final_lock_started_at = std::chrono::steady_clock::now();
        std::unique_lock final_state_lock{context_.state_mutex, std::defer_lock};
        bool final_state_wait_warned{};
        while (!final_state_lock.try_lock()) {
            // An RPC waiting on this queued task owns the state lock and cannot mutate the captured project until
            // this publisher returns. In that handoff case, serialize only the short pair of file writes.
            if (context_.queued_task_waiters.load(std::memory_order_acquire) != 0U)
                break;
            const auto wait = std::chrono::steady_clock::now() - final_lock_started_at;
            if (!final_state_wait_warned && wait >= slow_mutex_wait_warning) {
                final_state_wait_warned = true;
                telemetry::log(
                    telemetry::Severity::warning, "source",
                    "Queued function publication is waiting for the project state lock",
                    std::array{
                        telemetry::Field{"recode.function.id", function.key.entity.value()},
                        telemetry::Field{"recode.source.task.wait_stage", std::string{"final_state_mutex"}},
                        telemetry::Field{"recode.source.task.wait_ms",
                                         std::chrono::duration_cast<std::chrono::milliseconds>(wait).count()}});
            }
            if (wait >= maximum_state_lock_wait) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Timed out waiting for the project state lock during generated-source publication",
                    "The durable function artifact is retained; retry source publication after the active project "
                    "request completes.");
                span.attribute("recode.source.task.final_state_lock_wait_ms",
                               std::chrono::duration_cast<std::chrono::milliseconds>(wait).count());
                span.fail(error, "final_state_lock_timeout");
                return std::unexpected(error);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        span.attribute("recode.source.task.final_state_lock_wait_ms",
                       std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                             final_lock_started_at)
                           .count());
        const auto final_state_lock_acquired_at = std::chrono::steady_clock::now();
        const auto current_project_query =
            context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
        const auto current_project_revision =
            current_project_query ? current_project_query->current_revision().value : std::uint64_t{};
        const auto automatic_layout_revision_now =
            context_.source_state.generated_function_layout_revision.load(std::memory_order_acquire);
        const bool revision_regressed = current_project_revision < project_revision_at_start ||
                                        automatic_layout_revision_now < automatic_layout_revision_at_start;
        const auto project_revision_delta =
            revision_regressed ? std::uint64_t{} : current_project_revision - project_revision_at_start;
        const auto automatic_layout_revision_delta =
            revision_regressed ? std::uint64_t{}
                               : automatic_layout_revision_now - automatic_layout_revision_at_start;
        if (final_state_lock.owns_lock() &&
            (!context_.project_state.facade || context_.project_state.descriptor.id != project_id ||
             context_.project_state.descriptor.rootPath != project_root || revision_regressed ||
             project_revision_delta != automatic_layout_revision_delta ||
             context_.source_state.source_revision != source_overlay_revision_at_start)) {
            const auto error = core::Error::make(
                core::DiagnosticCode::conflict,
                "Relevant project inputs changed while generated function files were being prepared");
            span.fail(error, "project_changed_during_source_preparation");
            return std::unexpected(error);
        }
        const auto final_state_lock_hold_us =
            final_state_lock.owns_lock()
                ? std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                        final_state_lock_acquired_at)
                      .count()
                : 0;
        span.attribute("recode.source.task.final_state_lock_hold_us", final_state_lock_hold_us);
        if (final_state_lock.owns_lock())
            final_state_lock.unlock();
        // Release the backend state lock immediately after its identity/revision fence. The shared source lock
        // excludes whole-tree mutations but allows independent prepared function files to publish concurrently.
        const auto publication_lock_started_at = std::chrono::steady_clock::now();
        std::shared_lock publication_read_lock{context_.source_publication_mutex, std::defer_lock};
        bool publication_lock_wait_warned{};
        std::optional<core::Error> publication_lock_error;
        const auto wait_for_publication_lock = [&](auto& lock) {
            while (!lock.try_lock()) {
                const auto wait = std::chrono::steady_clock::now() - publication_lock_started_at;
                if (!publication_lock_wait_warned && wait >= slow_mutex_wait_warning) {
                    publication_lock_wait_warned = true;
                    telemetry::log(
                        telemetry::Severity::warning, "source",
                        "Queued function publication is waiting for the source publication lock",
                        std::array{
                            telemetry::Field{"recode.function.id", function.key.entity.value()},
                            telemetry::Field{"recode.source.task.wait_stage",
                                             std::string{"source_publication_mutex"}},
                            telemetry::Field{"recode.source.task.wait_ms",
                                             std::chrono::duration_cast<std::chrono::milliseconds>(wait).count()}});
                }
                if (wait >= maximum_state_lock_wait) {
                    publication_lock_error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Timed out waiting for the source publication lock",
                        "The durable function artifact is retained; retry generated-source publication after the "
                        "active publisher completes.");
                    span.attribute("recode.source.task.publication_lock_wait_ms",
                                   std::chrono::duration_cast<std::chrono::milliseconds>(wait).count());
                    span.fail(*publication_lock_error, "source_publication_lock_timeout");
                    return false;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds{1});
            }
            return true;
        };
        if (!wait_for_publication_lock(publication_read_lock))
            return std::unexpected(std::move(*publication_lock_error));
        span.attribute("recode.source.task.publication_lock_wait_ms",
                       std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                             publication_lock_started_at)
                           .count());
        const auto publication_lock_acquired_at = std::chrono::steady_clock::now();
        if (shared_layout_fast_path &&
            context_.source_state.generated_function_layout_revision.load(std::memory_order_acquire) !=
                automatic_layout_revision_now) {
            const auto error = core::Error::make(
                core::DiagnosticCode::conflict,
                "Generated function file ownership changed before source publication");
            span.fail(error, "source_layout_changed_before_publication");
            return std::unexpected(error);
        }
        std::unique_lock<std::shared_mutex> publication_write_lock;
        if (!shared_layout_fast_path) {
            publication_read_lock.unlock();
            publication_write_lock = std::unique_lock<std::shared_mutex>{context_.source_publication_mutex,
                                                                         std::defer_lock};
            if (!wait_for_publication_lock(publication_write_lock))
                return std::unexpected(std::move(*publication_lock_error));
            span.attribute("recode.source.task.publication_lock_wait_ms",
                           std::chrono::duration_cast<std::chrono::milliseconds>(
                               std::chrono::steady_clock::now() - publication_lock_started_at)
                               .count());
            file_layouts = ensure_function_file_layouts(function, source_relative, header_relative);
        }
        span.attribute("recode.source.task.layout_fast_path", shared_layout_fast_path);
        std::error_code error;
        telemetry::Span files_span{"source.function.files_write", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "source"};
        files_span.attribute("recode.source.materialization.file_count",
                             static_cast<std::int64_t>(file_layouts->size()));
        files_span.attribute("recode.source.materialization.source_bytes",
                             static_cast<std::int64_t>(generated_source.size()));
        std::vector<std::size_t> stripe_indices;
        std::vector<std::unique_lock<std::recursive_mutex>> stripe_locks;
        const auto stripe_lock_started_at = std::chrono::steady_clock::now();
        if (shared_layout_fast_path) {
            auto& stripes = source_file_publication_stripes();
            stripe_indices.reserve(file_layouts->size());
            for (const auto& file : *file_layouts)
                stripe_indices.push_back(std::hash<std::string_view>{}(file.relative_path) % stripes.size());
            std::ranges::sort(stripe_indices);
            stripe_indices.erase(std::unique(stripe_indices.begin(), stripe_indices.end()), stripe_indices.end());
            stripe_locks.reserve(stripe_indices.size());
            for (const auto stripe : stripe_indices)
                stripe_locks.emplace_back(stripes[stripe]);
        }
        files_span.attribute(
            "recode.source.function.files_write.publication_lock_wait_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                   stripe_lock_started_at)
                .count());
        files_span.attribute("recode.source.function.files_write.publication_lock_count",
                             static_cast<std::int64_t>(stripe_indices.size()));
        const auto file_write_started_at = std::chrono::steady_clock::now();
        for (const auto& file : *file_layouts) {
            const auto member = core::GeneratedSourceFileMember{
                core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                file.kind == core::GeneratedSourceFileKind::header ? core::GeneratedSourceEntityRole::declaration
                                                                   : core::GeneratedSourceEntityRole::definition};
            const auto& text =
                file.kind == core::GeneratedSourceFileKind::header ? generated_header : generated_source;
            publish_function_file_layout(file, member, text);
        }
        span.attribute("recode.source.task.file_write_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                             file_write_started_at)
                           .count());
        files_span.result("written");
        context_.source_state.materialized_function_ids.insert(function.key.entity.value());
        span.attribute("recode.source.materialization.file_count", static_cast<std::int64_t>(file_layouts->size()));
        span.attribute("recode.source.task.publication_lock_hold_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                             publication_lock_acquired_at)
                           .count());
        span.result("published_to_disk");
        telemetry::log(telemetry::Severity::info, "source",
                       "Generated function files were published before task completion",
                       std::array{telemetry::Field{"recode.function.id", function.key.entity.value()},
                                  telemetry::Field{"recode.task.id", static_cast<std::int64_t>(artifact.task_id)},
                                  telemetry::Field{"recode.source.materialization.file_count", std::int64_t{2}}});
        return {};
    } catch (const std::exception& error) {
        const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                  "Unable to publish generated function files", error.what());
        span.fail(diagnostic, "disk_publication");
        return std::unexpected(diagnostic);
    }
}

[[nodiscard]] core::Result<core::Revision>
BackendSourceRpcService::prepare_queued_function_layouts(std::span<const core::FunctionSnapshot> functions, core::Revision expected_revision) {
    telemetry::Span span{"source.function.layout_batch_prepare", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.layout.function_count", static_cast<std::int64_t>(functions.size()));
    if (functions.empty()) {
        span.result("empty");
        return expected_revision;
    }
    constexpr auto maximum_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
    if (functions.size() > maximum_batch_size)
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::invalid_argument,
                              "Generated function layout preparation exceeds its 64-function working-set bound"));

    std::unique_lock state_lock{context_.state_mutex, std::defer_lock};
    auto lock_wait_started_at = std::chrono::steady_clock::now();
    state_lock.lock();
    span.attribute("recode.source.layout.state_mutex_wait_us",
                   static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
                                                 std::chrono::steady_clock::now() - lock_wait_started_at)
                                                 .count()));
    const auto facade = context_.project_state.facade;
    if (!facade)
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::resource_unavailable,
                              "A project must be open before preparing function source layouts"));
    std::unique_lock publication_lock{context_.source_publication_mutex, std::defer_lock};
    lock_wait_started_at = std::chrono::steady_clock::now();
    publication_lock.lock();
    span.attribute("recode.source.layout.publication_mutex_wait_us",
                   static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
                                                 std::chrono::steady_clock::now() - lock_wait_started_at)
                                                 .count()));
    const auto live_query = facade->query();
    if (!live_query)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Unable to query function source ownership"));
    if (live_query->current_revision().value != expected_revision.value)
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::conflict,
                              "The project changed before its bounded function source layouts could be prepared"));
    const auto query = live_query->pinned_snapshot();
    if (!query || query->current_revision().value != expected_revision.value)
        return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                 "The project changed while function source layouts were pinned"));

    std::vector<core::GeneratedSourceFileMember> members;
    members.reserve(functions.size() * 2U);
    for (const auto& function : functions) {
        if (!function.external)
            members.push_back({core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                               core::GeneratedSourceEntityRole::definition});
        members.push_back({core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                           core::GeneratedSourceEntityRole::declaration});
    }
    const auto owners = query->generated_source_member_owners(members);
    if (!owners)
        return std::unexpected(owners.error());
    std::set<core::GeneratedSourceFileMember> owned_members;
    for (const auto& owner : *owners)
        owned_members.emplace(owner.member);

    struct PendingFile final {
        core::GeneratedSourceFileMember member;
        std::string path;
        core::GeneratedSourceFileKind kind{core::GeneratedSourceFileKind::implementation};
        bool grouped{};
    };
    std::vector<PendingFile> pending_files;
    pending_files.reserve(functions.size() * 2U);
    for (const auto& function : functions) {
        const core::GeneratedSourceFileMember definition{core::GeneratedSourceEntityKind::function,
                                                         function.key.entity.value(),
                                                         core::GeneratedSourceEntityRole::definition};
        const core::GeneratedSourceFileMember declaration{core::GeneratedSourceEntityKind::function,
                                                          function.key.entity.value(),
                                                          core::GeneratedSourceEntityRole::declaration};
        const bool has_definition_owner = owned_members.contains(definition);
        if (!function.external && !has_definition_owner) {
            pending_files.push_back({definition,
                                     source::GeneratedSourceRepository::function_source_relative_path(
                                         function, ".cpp", context_.query_state.project_function_count)
                                         .generic_string(),
                                     core::GeneratedSourceFileKind::implementation,
                                     false});
        }
        if (!owned_members.contains(declaration) && (function.external || !has_definition_owner)) {
            const auto declaration_path = function.external
                                              ? source::GeneratedSourceRepository::imported_library_header_relative_path(
                                                    function)
                                              : source::GeneratedSourceRepository::function_source_relative_path(
                                                    function, ".h", context_.query_state.project_function_count);
            if (declaration_path.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "An external function has no valid Ghidra library namespace for its generated header"));
            pending_files.push_back({declaration, declaration_path.generic_string(),
                                     core::GeneratedSourceFileKind::header, function.external});
        }
    }

    if (pending_files.empty()) {
        span.attribute("recode.source.layout.changed_file_count", std::int64_t{});
        span.result("already_registered");
        return expected_revision;
    }
    std::vector<std::string> paths;
    paths.reserve(pending_files.size());
    for (const auto& pending : pending_files)
        paths.push_back(pending.path);
    std::ranges::sort(paths);
    paths.erase(std::unique(paths.begin(), paths.end()), paths.end());
    const auto summaries = query->generated_source_file_summaries_by_path(paths);
    if (!summaries)
        return std::unexpected(summaries.error());
    std::map<std::string, core::contracts::GeneratedSourceFileSummary, std::less<>> summaries_by_path;
    std::vector<std::string> file_ids;
    file_ids.reserve(summaries->size());
    for (const auto& summary : *summaries) {
        summaries_by_path.emplace(summary.relative_path, summary);
        file_ids.push_back(summary.id);
    }
    std::map<std::string, core::GeneratedSourceFile, std::less<>> files_by_id;
    if (!file_ids.empty()) {
        const auto existing_files = query->generated_source_files_by_identity(file_ids);
        if (!existing_files)
            return std::unexpected(existing_files.error());
        for (const auto& file : *existing_files)
            files_by_id.emplace(file.id, file);
        if (files_by_id.size() != file_ids.size())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::projection_failure,
                                  "Generated-source path index points to a missing file snapshot"));
    }

    std::map<std::string, core::GeneratedSourceFile, std::less<>> files_to_upsert;
    for (const auto& pending : pending_files) {
        core::GeneratedSourceFile target;
        const auto summary = summaries_by_path.find(pending.path);
        if (summary != summaries_by_path.end()) {
            const auto pending_update = files_to_upsert.find(summary->second.id);
            if (pending_update != files_to_upsert.end())
                target = pending_update->second;
            else {
                const auto existing = files_by_id.find(summary->second.id);
                if (existing == files_by_id.end())
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::projection_failure,
                                          "Generated-source path index points to a missing file snapshot"));
                target = existing->second;
            }
            if (target.kind != pending.kind)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A default generated function path is already owned by an incompatible file role"));
        } else {
            const auto pending_id = "generated-source:" + pending.path;
            const auto pending_update = files_to_upsert.find(pending_id);
            if (pending_update != files_to_upsert.end()) {
                target = pending_update->second;
            } else {
                const auto unmanaged_target = std::filesystem::path{context_.project_state.descriptor.rootPath} /
                                              "recode" / std::filesystem::path{pending.path};
                std::error_code status_error;
                if (std::filesystem::exists(unmanaged_target, status_error))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "A default generated function path already contains an unmanaged file: " + pending.path));
                if (status_error)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::io_failure,
                        "Unable to inspect a default generated function path: " + status_error.message()));
                target.id = pending_id;
                target.relative_path = pending.path;
                target.kind = pending.kind;
            }
        }
        if (!std::ranges::contains(target.members, pending.member))
            target.members.push_back(pending.member);
        target.group_by_namespace = target.group_by_namespace || pending.grouped;
        if (const auto invalid = core::validate_generated_source_file(target))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, *invalid));
        files_to_upsert.insert_or_assign(target.id, std::move(target));
    }

    if (files_to_upsert.empty()) {
        span.attribute("recode.source.layout.changed_file_count", std::int64_t{});
        span.result("already_registered");
        return expected_revision;
    }
    if (files_to_upsert.size() > 256U)
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::invalid_argument,
                              "Generated function layout preparation exceeds its 256-file mutation bound"));
    std::vector<core::GeneratedSourceFile> upserts;
    upserts.reserve(files_to_upsert.size());
    for (auto& [id, file] : files_to_upsert) {
        static_cast<void>(id);
        upserts.push_back(std::move(file));
    }
    const auto updated = facade->mutate_generated_source_files(std::move(upserts), {}, expected_revision, false);
    if (!updated)
        return std::unexpected(updated.error());
    if (updated->value > expected_revision.value)
        context_.source_state.generated_function_layout_revision.fetch_add(updated->value - expected_revision.value,
                                                                           std::memory_order_release);
    span.attribute("recode.source.layout.changed_file_count", static_cast<std::int64_t>(files_to_upsert.size()));
    span.attribute("recode.source.layout.revision_delta",
                   static_cast<std::int64_t>(updated->value - expected_revision.value));
    span.result("registered");
    return *updated;
}

void BackendSourceRpcService::invalidate_queued_function_sources(std::span<const std::string> function_ids) {
    telemetry::Span span{"source.function.task_invalidate", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    std::unique_lock state_lock{context_.state_mutex, std::defer_lock};
    while (!state_lock.try_lock()) {
        // A request that awaits queue work cannot make progress until the queued publisher releases this lane.
        if (context_.queued_task_waiters.load(std::memory_order_acquire) != 0U)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    std::scoped_lock publication_lock{context_.source_publication_mutex};
    std::int64_t invalidated_count{};
    for (const auto& function_id : function_ids) {
        if (function_id.empty())
            continue;
        context_.invalidate_function_source_artifacts(function_id);
        ++invalidated_count;
    }
    span.attribute("recode.source.task_invalidated_function_count", invalidated_count);
    span.result("bounded_page_invalidated");
}

[[nodiscard]] core::Result<void> BackendSourceRpcService::regenerate_source_file(
    const core::SourceFileIdentity& identity, std::uint64_t requested_revision, std::string_view input_fingerprint,
    std::uint64_t source_cache_generation_id, bool defer_masm_companion, std::stop_token stop) {
    telemetry::Span span{"source.file.task_regenerate", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.file.identity_bytes", static_cast<std::int64_t>(identity.id.size()));
    span.attribute("recode.source.file.input_fingerprint_bytes", static_cast<std::int64_t>(input_fingerprint.size()));
    span.attribute("recode.source.file.cache_generation_id",
                   static_cast<std::int64_t>(source_cache_generation_id));
    if (stop.stop_requested())
        return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                 "Source-file regeneration was cancelled before input capture"));
    const auto facade = context_.project_state.facade;
    if (!facade || identity.id.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Source-file regeneration has no active project owner"));
    const auto dependency_index = facade->dependency_index();
    if (!dependency_index)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Source-file regeneration has no dependency index"));
    std::shared_lock publication_lock{context_.source_publication_mutex};
    const auto live_query = facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Source-file regeneration cannot pin the current project view"));
    if (query->current_revision().value < requested_revision)
        return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                 "Source-file task revision is not visible yet"));
    try {
        const auto selected = query->generated_source_file(identity.id);
        if (!selected)
            return std::unexpected(selected.error());
        if (!selected->has_value())
            return remove_obsolete_source_file(identity, span);
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Source-file regeneration was cancelled before rendering"));
        std::shared_ptr<const SourceProjectMetadata> type_metadata;
        if (selected->value().kind == core::GeneratedSourceFileKind::header) {
            // Header regeneration runs as a durable background task. Prepare the bounded shared metadata snapshot
            // once per project revision so each independently rendered file receives the same project-wide cycle
            // plan; a file-local dependency closure cannot see every edge in a multi-header include cycle.
            telemetry::Span metadata_span{"source.file.task_type_catalog", telemetry::current_operation_id(),
                                          telemetry::SpanKind::internal, "source"};
            type_metadata = source_project_metadata(query, false, false, {}, {}, false, true);
            if (!type_metadata || !type_metadata->all_data_types_loaded)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Source-file regeneration could not prepare the project-wide type dependency plan"));
            metadata_span.attribute("recode.source.metadata.type_count",
                                    static_cast<std::int64_t>(type_metadata->data_types.size()));
            metadata_span.attribute("recode.source.metadata.generated_file_count",
                                    static_cast<std::int64_t>(type_metadata->generated_source_files.size()));
            metadata_span.result("project_type_dependency_plan_ready");
        }
        std::unique_lock path_publication_lock{
            source_file_publication_lock_for(selected->value().relative_path)};
        if (source_cache_generation_id == 0U &&
            source_file_index_covers(identity, selected->value(), requested_revision)) {
            mark_function_file_members_materialized(selected->value());
            span.result("already_current");
            return {};
        }
        const ScopedSourceArtifactCacheGeneration cache_generation_scope{source_cache_generation_id};
        const ScopedMasmCompanionDeferral masm_deferral_scope{defer_masm_companion};
        publish_current_generated_source_file(selected->value(), true, type_metadata.get());
        // Publishing the file snapshot can refresh the project model and clear the bounded source-tree marker.
        // Re-mark function members after the file and its dependency snapshot are both current; this also covers
        // shared headers, whose renderer does not set the standalone function-file marker itself. Resolve the
        // selected owner again after publication so a newer layout that won the path lock is the one marked.
        const auto published_query_owner = facade->query();
        const auto published_query = published_query_owner ? published_query_owner->pinned_snapshot() : nullptr;
        if (published_query) {
            const auto current_layout = published_query->generated_source_file(identity.id);
            const auto current_record = dependency_index->source_file_record(identity);
            if (!current_layout || !current_record)
                return std::unexpected(!current_layout ? current_layout.error() : current_record.error());
            if (current_layout->has_value() && current_record->has_value() &&
                !current_record->value().pending &&
                current_record->value().relative_path == current_layout->value().relative_path &&
                current_record->value().project_revision == published_query->current_revision().value)
                mark_function_file_members_materialized(current_layout->value());
        }
        span.result("generated_layout_published");
        return {};
    } catch (const MissingGeneratedFunctionArtifact& error) {
        const auto diagnostic = core::Error::make(
            core::DiagnosticCode::unsupported,
            "Generated source file references a function without a durable decompilation artifact", error.what());
        span.attribute("recode.source.file.missing_function_id", error.function_id());
        span.attribute("recode.source.file.missing_artifact_output_kind", error.output_kind());
        span.fail(diagnostic, "missing_function_artifact");
        telemetry::log(
            telemetry::Severity::warning, "source",
            "Source-file regeneration cannot render a function without a durable decompilation artifact",
            std::array{telemetry::Field{"recode.source.file.identity", identity.id},
                       telemetry::Field{"recode.source.file.missing_function_id", error.function_id()},
                       telemetry::Field{"recode.source.file.missing_artifact_output_kind", error.output_kind()}});
        return std::unexpected(diagnostic);
    } catch (const RpcError& error) {
        const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                  "Unable to regenerate the selected generated source file",
                                                  error.what());
        span.fail(diagnostic, "source_file_regeneration");
        return std::unexpected(diagnostic);
    } catch (const std::exception& error) {
        const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                  "Unable to regenerate the selected generated source file",
                                                  error.what());
        span.fail(diagnostic, "source_file_regeneration");
        return std::unexpected(diagnostic);
    }
}

[[nodiscard]] core::Result<void> BackendSourceRpcService::regenerate_masm_companion(
    const core::SourceFileIdentity& identity, std::uint64_t requested_revision,
    std::string_view input_fingerprint, std::stop_token stop) {
    telemetry::Span span{"source.file.task_regenerate_masm", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.file.identity_bytes", static_cast<std::int64_t>(identity.id.size()));
    span.attribute("recode.source.file.input_fingerprint_bytes", static_cast<std::int64_t>(input_fingerprint.size()));
    constexpr std::uintmax_t maximum_source_file_bytes{128U * 1024U * 1024U};
    if (stop.stop_requested())
        return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                 "MASM companion regeneration was cancelled before input capture"));
    const auto facade = context_.project_state.facade;
    if (!facade || identity.id.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "MASM companion regeneration has no active project owner"));

    std::shared_lock publication_lock{context_.source_publication_mutex};
    const auto live_query = facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "MASM companion regeneration cannot pin the current project view"));
    if (query->current_revision().value < requested_revision)
        return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                 "MASM companion task revision is not visible yet"));
    const auto initial = query->generated_source_file(identity.id);
    if (!initial)
        return std::unexpected(initial.error());
    if (!initial->has_value()) {
        span.result("obsolete_layout");
        return {};
    }
    const auto& initial_layout = initial->value();
    const std::filesystem::path initial_relative{initial_layout.relative_path};
    if (initial_layout.kind != core::GeneratedSourceFileKind::implementation ||
        initial_relative.extension() != ".cpp") {
        span.result("not_an_implementation");
        return {};
    }
    if (initial_relative.empty() || initial_relative.is_absolute() || initial_relative.has_root_name() ||
        initial_relative.has_root_directory() ||
        std::ranges::any_of(initial_relative, [](const auto& component) {
            return component.empty() || component == "." || component == "..";
        }) || initial_layout.relative_path.find('\\') != std::string::npos)
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "MASM companion task resolved an unsafe generated source path"));

    std::unique_lock path_publication_lock{source_file_publication_lock_for(initial_layout.relative_path)};
    const auto latest_live_query = facade->query();
    const auto latest_query = latest_live_query ? latest_live_query->pinned_snapshot() : nullptr;
    if (!latest_query)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "MASM companion regeneration lost its current project view"));
    if (latest_query->current_revision().value < requested_revision)
        return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                 "MASM companion task revision is no longer visible"));
    const auto selected = latest_query->generated_source_file(identity.id);
    if (!selected)
        return std::unexpected(selected.error());
    if (!selected->has_value()) {
        span.result("obsolete_layout");
        return {};
    }
    if (selected->value().relative_path != initial_layout.relative_path ||
        selected->value().kind != core::GeneratedSourceFileKind::implementation) {
        return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                 "MASM companion file ownership changed before publication"));
    }
    if (stop.stop_requested())
        return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                 "MASM companion regeneration was cancelled before source read"));

    core::SourceMaterializedFile source_file;
    source_file.file_id = selected->value().id;
    source_file.source_identity = identity;
    source_file.relative_path = selected->value().relative_path;
    source_file.file_kind = selected->value().kind;
    source_file.project_revision = latest_query->current_revision().value;
    if (core::generated_source_file_generates_masm(selected->value())) {
        const auto source_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                 initial_relative;
        std::error_code file_size_error;
        const auto file_size = std::filesystem::file_size(source_path, file_size_error);
        if (file_size_error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to inspect the current generated `.cpp` for MASM",
                                                     file_size_error.message()));
        if (file_size > maximum_source_file_bytes ||
            file_size > static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Generated `.cpp` exceeds the 128 MiB MASM input bound"));
        std::ifstream source{source_path, std::ios::binary};
        if (!source)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to open the current generated `.cpp` for MASM"));
        source_file.content.resize(static_cast<std::size_t>(file_size));
        if (!source_file.content.empty()) {
            source.read(source_file.content.data(), static_cast<std::streamsize>(source_file.content.size()));
            if (source.gcount() != static_cast<std::streamsize>(source_file.content.size()) || !source)
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to read the current generated `.cpp` for MASM"));
        }
    }
    if (stop.stop_requested())
        return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                 "MASM companion regeneration was cancelled before materialization"));
    try {
        publish_masm_companion(source_file);
        span.attribute("recode.source.file.content_bytes", static_cast<std::int64_t>(source_file.content.size()));
        span.result("companion_published");
        return {};
    } catch (const RpcError& error) {
        const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                   "Unable to regenerate the current MASM companion", error.what());
        span.fail(diagnostic, "masm_companion_regeneration");
        return std::unexpected(diagnostic);
    } catch (const std::exception& error) {
        const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                   "Unable to regenerate the current MASM companion", error.what());
        span.fail(diagnostic, "masm_companion_regeneration");
        return std::unexpected(diagnostic);
    }
}

[[nodiscard]] std::mutex& BackendSourceRpcService::source_artifact_cache_generation_mutex(std::string_view function_id) {
    static std::array<std::mutex, 256U> stripes;
    return stripes[std::hash<std::string_view>{}(function_id) % stripes.size()];
}

[[nodiscard]] std::array<std::recursive_mutex, 128>& BackendSourceRpcService::source_file_publication_stripes() {
    static std::array<std::recursive_mutex, 128> stripes;
    return stripes;
}

[[nodiscard]] std::recursive_mutex&
BackendSourceRpcService::source_file_publication_lock_for(std::string_view relative_path) {
    auto& stripes = source_file_publication_stripes();
    return stripes[std::hash<std::string_view>{}(relative_path) % stripes.size()];
}

[[nodiscard]] bool BackendSourceRpcService::source_file_index_covers(
    const core::SourceFileIdentity& identity, const core::GeneratedSourceFile& file,
    std::uint64_t requested_revision) const {
    const auto facade = context_.project_state.facade;
    const auto dependency_index = facade ? facade->dependency_index() : nullptr;
    if (!dependency_index)
        throw RpcError{-32001, "The source dependency index is unavailable while checking a queued file."};
    const auto record = dependency_index->source_file_record(identity);
    if (!record)
        throw RpcError{-32001, "Unable to inspect the current source-file publication: " + record.error().message};
    if (!record->has_value() || record->value().pending || record->value().relative_path != file.relative_path ||
        record->value().project_revision < requested_revision)
        return false;

    // An index row can survive a missing generated file (for example, after a user deletes one output). Do not
    // treat indexed coverage as durable publication until the selected bytes are still present on disk.
    const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                        std::filesystem::path{file.relative_path};
    std::error_code status_error;
    const bool target_is_regular_file = std::filesystem::is_regular_file(target, status_error);
    if (status_error == std::errc::no_such_file_or_directory)
        return false;
    if (status_error)
        throw RpcError{-32001, "Unable to inspect the selected generated source file: " + status_error.message()};
    if (!target_is_regular_file)
        return false;
    if (file.kind == core::GeneratedSourceFileKind::implementation &&
        core::generated_source_file_generates_masm(file)) {
        auto companion_relative_path = std::filesystem::path{file.relative_path};
        companion_relative_path.replace_extension(".asm");
        const auto companion = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                               companion_relative_path;
        status_error.clear();
        const bool companion_is_regular_file = std::filesystem::is_regular_file(companion, status_error);
        if (status_error == std::errc::no_such_file_or_directory)
            return false;
        if (status_error)
            throw RpcError{-32001, "Unable to inspect the selected generated MASM companion: " +
                                       status_error.message()};
        return companion_is_regular_file;
    }
    return true;
}

[[nodiscard]] std::vector<core::DataTypeDescriptor>
BackendSourceRpcService::load_data_types_for_source_file(std::span<const std::string> type_ids, const std::shared_ptr<const core::contracts::IProjectQuery>& query) {
    if (!query)
        throw RpcError{-32001, "Source-file type regeneration requires a pinned project query."};
    std::vector<std::string> unique_ids;
    unique_ids.reserve(type_ids.size());
    std::unordered_set<std::string> seen;
    seen.reserve(type_ids.size());
    for (const auto& id : type_ids)
        if (!id.empty() && seen.emplace(id).second)
            unique_ids.push_back(id);
    std::unordered_map<std::string, core::DataTypeDescriptor> descriptors_by_id;
    descriptors_by_id.reserve(unique_ids.size());
    constexpr std::size_t batch_size{core::contracts::maximum_project_model_type_descriptor_lookup_count};
    for (std::size_t offset{}; offset < unique_ids.size(); offset += batch_size) {
        const auto count = std::min(batch_size, unique_ids.size() - offset);
        const auto result = query->data_types_by_identity_checked(
            std::span<const std::string>{unique_ids}.subspan(offset, count));
        if (!result)
            throw RpcError{-32001, "Unable to load the selected source file's type members: " +
                                       result.error().message};
        for (const auto& descriptor : *result)
            descriptors_by_id.insert_or_assign(descriptor.id, descriptor);
    }
    std::vector<core::DataTypeDescriptor> descriptors;
    descriptors.reserve(descriptors_by_id.size());
    for (const auto& id : unique_ids)
        if (const auto found = descriptors_by_id.find(id); found != descriptors_by_id.end())
            descriptors.push_back(found->second);
    return descriptors;
}

void BackendSourceRpcService::populate_function_dependency_snapshots(core::SourceMaterializationInput& input, const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
    // A generated header contains declarations only. Body references and local-variable types belong to its
    // implementation file and querying them here only adds index contention without affecting the header.
    if (input.file.kind != core::GeneratedSourceFileKind::implementation || input.functions.empty()) {
        input.function_dependencies.clear();
        return;
    }
    if (!query)
        throw RpcError{-32001, "Function source dependencies require a pinned project query."};
    const auto facade = context_.project_state.facade;
    const auto dependency_index = facade ? facade->dependency_index() : nullptr;
    if (!dependency_index)
        throw RpcError{-32001, "Function source dependencies are unavailable for this generated file."};
    std::vector<std::string> function_ids;
    function_ids.reserve(input.functions.size());
    for (const auto& function : input.functions)
        function_ids.push_back(function.key.entity.value());
    constexpr std::size_t batch_size{500U};
    input.function_dependencies.clear();
    input.function_dependencies.reserve(function_ids.size());
    for (std::size_t offset{}; offset < function_ids.size(); offset += batch_size) {
        const auto count = std::min(batch_size, function_ids.size() - offset);
        const auto snapshots = dependency_index->query_source_function_dependencies(
            std::span<const std::string>{function_ids}.subspan(offset, count));
        if (!snapshots)
            throw RpcError{-32001, "Unable to read native dependencies for generated-file functions: " +
                                       snapshots.error().message};
        input.function_dependencies.insert(input.function_dependencies.end(), snapshots->begin(),
                                           snapshots->end());
    }

    // Some decompiler outputs retain a data address as a memory-region dependency rather than a typed global-symbol
    // dependency (for example, the migration-profile Ped vptr store). Resolve those exact, bounded addresses through
    // the indexed symbol table so the materializer can emit the current global name and record the source edge. This
    // works for string globals as well and does not scan the global catalog.
    struct FunctionAddressUse final {
        std::size_t function_index{};
        core::Address address;
    };
    constexpr std::size_t maximum_address_resolutions{16384U};
    std::vector<FunctionAddressUse> uses;
    std::map<std::pair<std::string, std::uint64_t>, core::Address> unique_addresses;
    bool address_budget_exceeded{};
    for (std::size_t function_index{}; function_index < input.function_dependencies.size(); ++function_index) {
        auto& snapshot = input.function_dependencies[function_index];
        for (const auto& dependency : snapshot.dependencies) {
            if (dependency.entity_kind != core::SourceDependencyEntityKind::memory_region)
                continue;
            const auto separator = dependency.entity_id.find(':');
            if (separator == std::string::npos || separator == 0U || separator + 1U >= dependency.entity_id.size())
                continue;
            const auto space = std::string_view{dependency.entity_id}.substr(0U, separator);
            auto number = std::string_view{dependency.entity_id}.substr(separator + 1U);
            if (number.starts_with("0x") || number.starts_with("0X"))
                number.remove_prefix(2U);
            if (number.empty())
                continue;
            std::uint64_t offset{};
            const auto [parsed_end, parse_error] = std::from_chars(number.data(), number.data() + number.size(), offset, 16);
            if (parse_error != std::errc{} || parsed_end != number.data() + number.size())
                continue;
            const auto key = std::pair{std::string{space}, offset};
            auto found = unique_addresses.find(key);
            if (found == unique_addresses.end()) {
                if (unique_addresses.size() >= maximum_address_resolutions) {
                    address_budget_exceeded = true;
                    snapshot.coverage = core::SourceDependencyCoverage::partial;
                    break;
                }
                found = unique_addresses.emplace(
                    key, core::Address{core::AddressSpaceId{std::string{space}}, offset}).first;
            }
            uses.push_back({function_index, found->second});
        }
        if (address_budget_exceeded)
            break;
    }
    if (uses.empty())
        return;

    std::vector<core::AddressRange> ranges;
    ranges.reserve(unique_addresses.size());
    for (const auto& [key, address] : unique_addresses) {
        static_cast<void>(key);
        ranges.emplace_back(address, address);
    }
    std::map<std::pair<std::string, std::uint64_t>, std::set<std::string, std::less<>>> symbol_ids_by_address;
    for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
        const auto symbols = query->symbols_of_kind_in_address_ranges(kind, ranges);
        if (!symbols)
            throw RpcError{-32001, "Unable to resolve address-backed function globals: " + symbols.error().message};
        for (const auto& symbol : *symbols)
            if (symbol.address && !symbol.id.value().empty())
                symbol_ids_by_address[{symbol.address->space.name(), symbol.address->offset}].emplace(
                    symbol.id.value());
    }
    for (const auto& use : uses) {
        const auto found = symbol_ids_by_address.find({use.address.space.name(), use.address.offset});
        if (found == symbol_ids_by_address.end())
            continue;
        auto& dependencies = input.function_dependencies[use.function_index].dependencies;
        // An address can carry multiple imported aliases. Preserve every stable identity as an include/dependency
        // candidate; the native source's actual identifier selects the right one during token-aware rewriting, so
        // no alias is chosen just because it sorts first.
        for (const auto& symbol_id : found->second)
            if (std::ranges::none_of(dependencies, [&](const core::SourceEntityDependency& dependency) {
                    return dependency.entity_kind == core::SourceDependencyEntityKind::global_symbol &&
                           dependency.entity_id == symbol_id;
                }))
                dependencies.push_back({.entity_kind = core::SourceDependencyEntityKind::global_symbol,
                                        .entity_id = symbol_id});
    }
}

void BackendSourceRpcService::publish_materialized_source_file(const core::SourceMaterializedFile& file) const {
    telemetry::Span publication_span{"source.file.publish", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
    publication_span.attribute("recode.source.file.content_bytes",
                               static_cast<std::int64_t>(file.content.size()));
    publication_span.attribute("recode.source.file.dependency_count",
                               static_cast<std::int64_t>(file.dependencies.size()));
    publication_span.attribute("recode.source.file.include_count",
                               static_cast<std::int64_t>(file.included_source_files.size()));
    const auto facade = context_.project_state.facade;
    const auto dependency_index = facade ? facade->dependency_index() : nullptr;
    if (!dependency_index)
        throw RpcError{-32001, "The source dependency index is unavailable for file publication."};
    if (file.source_identity.id.empty() || file.relative_path.empty() || file.content_digest.empty())
        throw RpcError{-32001, "Materialized source-file output is missing its index identity or digest."};
    const std::filesystem::path relative_path{file.relative_path};
    if (relative_path.is_absolute() || relative_path.has_root_name() || relative_path.has_root_directory() ||
        std::ranges::any_of(relative_path, [](const auto& component) {
            return component == "." || component == "..";
        }) || (relative_path.extension() != ".h" && relative_path.extension() != ".cpp"))
        throw RpcError{-32001, "Materialized source-file output has an unsafe or unsupported relative path."};
    const auto path_lock_started_at = std::chrono::steady_clock::now();
    std::unique_lock<std::recursive_mutex> path_publication_lock{
        source_file_publication_lock_for(file.relative_path), std::defer_lock};
    path_publication_lock.lock();
    publication_span.attribute(
        "recode.source.file.path_lock_wait_us",
        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                               path_lock_started_at)
            .count());

    const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / relative_path;
    const auto superseded_by_published_file = [&] {
        const auto latest = dependency_index->source_file_record(file.source_identity);
        if (!latest)
            throw RpcError{-32001, "Unable to inspect generated source-file publication state: " +
                                       latest.error().message};
        if (!latest->has_value() || latest->value().pending ||
            latest->value().relative_path != file.relative_path ||
            latest->value().project_revision < file.project_revision ||
            latest->value().generation < file.generation ||
            (latest->value().project_revision == file.project_revision &&
             latest->value().generation == file.generation))
            return false;
        std::error_code status_error;
        const bool target_is_regular_file = std::filesystem::is_regular_file(target, status_error);
        if (status_error == std::errc::no_such_file_or_directory)
            status_error.clear();
        if (status_error)
            throw RpcError{-32001, "Unable to inspect the selected generated source file: " +
                                       status_error.message()};
        return target_is_regular_file;
    };
    if (superseded_by_published_file()) {
        publication_span.result("superseded_by_published_generation");
        return;
    }

    telemetry::Span prepare_span{"source.file.index_prepare", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "source"};
    const auto preparation = dependency_index->prepare_source_file_publication(
        file.source_identity, file.relative_path, file.generation, file.project_revision);
    if (!preparation && preparation.error().code == core::DiagnosticCode::conflict &&
        superseded_by_published_file()) {
        prepare_span.result("superseded_by_published_generation");
        prepare_span.end();
        publication_span.result("superseded_by_published_generation");
        return;
    }
    if (!preparation)
        throw RpcError{-32001, "Unable to prepare generated source-file publication: " +
                                   preparation.error().message};
    const auto previous_relative_path = preparation->previous_relative_path;
    const auto generation = preparation->generation;
    prepare_span.result("publication_pending");
    prepare_span.end();

    std::error_code error;
    telemetry::Span write_span{"source.file.disk_write", telemetry::current_operation_id(),
                               telemetry::SpanKind::internal, "source"};
    source::GeneratedSourceRepository::write_generated(target, file.content, error, &write_span);
    if (error)
        throw RpcError{-32001, "Unable to publish generated source bytes: " + error.message()};
    write_span.result("written");
    write_span.end();

    auto committed_file = file;
    committed_file.generation = generation;
    telemetry::Span commit_span{"source.file.dependency_commit", telemetry::current_operation_id(),
                                telemetry::SpanKind::internal, "source"};
    const auto committed = dependency_index->publish_source_file_snapshot(committed_file);
    if (!committed)
        throw RpcError{-32001, "Unable to commit generated source dependencies: " + committed.error().message};
    commit_span.result("committed");
    commit_span.end();

    if (file.file_kind == core::GeneratedSourceFileKind::implementation && relative_path.extension() == ".cpp" &&
        !defer_masm_companion_for_source_publication_) {
        try {
            publish_masm_companion(file);
        } catch (const std::exception& error) {
            // MASM is an optional fallback beside the primary C++ artifact. An unsupported ABI or unknown global
            // extent must leave the .cpp publication usable instead of putting the durable source task into retry.
            constexpr std::uint64_t maximum_masm_warnings_per_project{32U};
            const auto warning_index = context_.source_state.masm_generation_warning_count.fetch_add(
                1U, std::memory_order_relaxed);
            if (warning_index < maximum_masm_warnings_per_project) {
                const std::array<telemetry::Field, 2U> fields{
                    telemetry::Field{"recode.source.file.relative_path", relative_path.generic_string()},
                    telemetry::Field{"recode.source.masm.error", std::string{error.what()}}};
                telemetry::log(telemetry::Severity::warning, "source", "MASM companion generation failed", fields);
            } else if (warning_index == maximum_masm_warnings_per_project) {
                const std::array<telemetry::Field, 1U> fields{telemetry::Field{
                    "recode.source.masm.warning_limit", static_cast<std::int64_t>(maximum_masm_warnings_per_project)}};
                telemetry::log(telemetry::Severity::warning, "source",
                               "Further MASM companion failures are suppressed for this project",
                               fields);
            }
        }
    }

    telemetry::Span follow_up_span{"source.file.publish_follow_up", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "source"};
    if (previous_relative_path && *previous_relative_path != file.relative_path) {
        const std::filesystem::path old_relative_path{*previous_relative_path};
        if (old_relative_path.is_absolute() || old_relative_path.has_root_name() ||
            old_relative_path.has_root_directory() ||
            std::ranges::any_of(old_relative_path, [](const auto& component) {
                return component == "." || component == "..";
            }))
            throw RpcError{-32001, "The previous generated source-file path is unsafe to remove."};
        const auto current_query = facade->query();
        if (!current_query)
            throw RpcError{-32001, "Unable to check current owners of a moved generated source file."};
        const auto current_layout = current_query->generated_source_file_by_path(*previous_relative_path);
        if (!current_layout)
            throw RpcError{-32001, "Unable to check the previous generated source-file layout: " +
                                       current_layout.error().message};
        if (!current_layout->has_value()) {
            const auto old_target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                    old_relative_path;
            std::error_code remove_error;
            static_cast<void>(std::filesystem::remove(old_target, remove_error));
            if (remove_error)
                throw RpcError{-32001, "Unable to remove the previous generated source file: " +
                                           remove_error.message()};
            if (old_relative_path.extension() == ".cpp") {
                auto old_masm_relative_path = old_relative_path;
                old_masm_relative_path.replace_extension(".asm");
                static_cast<void>(source::GeneratedSourceRepository::remove_generated_file(
                    std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                    old_masm_relative_path));
            }
        }
        const std::vector<core::SourceFileIdentity> moved_file_seed{file.source_identity};
        const auto queued = facade->enqueue_decompilation_refresh({}, {}, false, 20, {}, false, 0U,
                                                                    moved_file_seed);
        if (!queued)
            throw RpcError{-32001, "Unable to refresh files including the moved source: " + queued.error().message};
    }

    follow_up_span.result("complete");
    publication_span.result("published");
}

[[nodiscard]] core::Result<void> BackendSourceRpcService::remove_obsolete_source_file(const core::SourceFileIdentity& identity, telemetry::Span& span) const {
    const auto facade = context_.project_state.facade;
    const auto dependency_index = facade ? facade->dependency_index() : nullptr;
    if (!dependency_index)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The source dependency index is unavailable"));
    const auto previous = dependency_index->source_file_record(identity);
    if (!previous)
        return std::unexpected(previous.error());
    if (previous->has_value()) {
        const std::filesystem::path relative_path{previous->value().relative_path};
        if (relative_path.is_absolute() || relative_path.has_root_name() || relative_path.has_root_directory() ||
            std::ranges::any_of(relative_path, [](const auto& component) {
                return component == "." || component == "..";
            }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Stale source-file index contains an unsafe output path"));
        const auto query = facade->query();
        const auto layout = query ? query->generated_source_file_by_path(previous->value().relative_path)
                                  : core::Result<std::optional<core::GeneratedSourceFile>>{
                                        std::unexpected(core::Error::make(
                                            core::DiagnosticCode::resource_unavailable,
                                            "The current generated-source layout is unavailable"))};
        if (!layout)
            return std::unexpected(layout.error());
        if (!layout->has_value()) {
            std::error_code error;
            const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                relative_path;
            static_cast<void>(std::filesystem::remove(target, error));
            if (error)
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to remove an obsolete generated source file",
                                                         error.message()));
        }
    }
    if (const auto removed = dependency_index->remove_source_file(identity); !removed)
        return std::unexpected(removed.error());
    span.result("obsolete_file_removed");
    return {};
}

[[nodiscard]] core::SourceMaterializedFile
BackendSourceRpcService::raw_source_file_snapshot(const core::GeneratedSourceFile& layout, std::string_view content, const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::span<const core::DataTypeDescriptor> types, std::span<const GeneratedGlobalSymbol> globals, std::optional<core::SourceFileIdentity> identity, std::shared_ptr<const SourceProjectMetadata> metadata) const {
    core::SourceMaterializedFile file;
    file.file_id = layout.id;
    file.source_identity = identity.value_or(
        core::SourceFileIdentity{layout.id});
    file.relative_path = layout.relative_path;
    file.file_kind = layout.kind;
    file.generation = std::max<std::uint64_t>(1U, source_version());
    file.project_revision = query->current_revision().value;
    file.content = std::string{content};
    file.content_digest = "sha256:" + core::sha256_digest_hex(content);
    file.dependency_coverage = core::SourceDependencyCoverage::complete;
    std::vector<std::string> function_ids;
    std::set<core::SourceEntityDependency> semantic_dependencies;
    const auto add_namespace_dependency = [&](const core::NamespaceId& namespace_id) {
        if (!namespace_id.empty())
            semantic_dependencies.emplace(core::SourceDependencyEntityKind::namespace_id,
                                          namespace_id.value(), "");
    };
    for (const auto& member : layout.members) {
        switch (member.entity_kind) {
        case core::GeneratedSourceEntityKind::function:
            semantic_dependencies.emplace(core::SourceDependencyEntityKind::function, member.entity_id,
                                          member.role == core::GeneratedSourceEntityRole::definition ? "definition"
                                                                                                     : "declaration");
            function_ids.push_back(member.entity_id);
            break;
        case core::GeneratedSourceEntityKind::global:
            semantic_dependencies.emplace(core::SourceDependencyEntityKind::global_symbol, member.entity_id,
                                          "declaration");
            break;
        case core::GeneratedSourceEntityKind::data_type:
            semantic_dependencies.emplace(core::SourceDependencyEntityKind::data_type, member.entity_id,
                                          "declaration");
            break;
        }
    }
    std::vector<core::DataTypeDescriptor> type_closure;
    bool type_closure_complete{true};
    if (!types.empty()) {
        constexpr std::size_t maximum_type_closure{50'000U};
        std::unordered_map<std::string, const core::DataTypeDescriptor*> root_types_by_id;
        root_types_by_id.reserve(types.size());
        std::vector<std::string> pending_type_ids;
        pending_type_ids.reserve(types.size() * 2U);
        for (const auto& type : types) {
            root_types_by_id.emplace(type.id, std::addressof(type));
            if (!type.id.empty())
                pending_type_ids.push_back(type.id);
        }
        std::unordered_set<std::string> visited_type_ids;
        visited_type_ids.reserve(std::min(maximum_type_closure, types.size() * 2U));
        while (!pending_type_ids.empty()) {
            auto type_id = std::move(pending_type_ids.back());
            pending_type_ids.pop_back();
            if (type_id.empty() || !visited_type_ids.emplace(type_id).second)
                continue;
            if (type_closure.size() >= maximum_type_closure) {
                type_closure_complete = false;
                break;
            }
            const core::DataTypeDescriptor* descriptor{};
            if (const auto root = root_types_by_id.find(type_id); root != root_types_by_id.end())
                descriptor = root->second;
            else if (metadata) {
                if (const auto found = metadata->type_indices.find(type_id); found != metadata->type_indices.end())
                    descriptor = std::addressof(metadata->data_types[found->second]);
            }
            if (descriptor == nullptr) {
                type_closure_complete = false;
                continue;
            }
            type_closure.push_back(*descriptor);
            const auto enqueue_type = [&](std::string_view referenced_type_id) {
                if (!referenced_type_id.empty())
                    pending_type_ids.emplace_back(referenced_type_id);
            };
            enqueue_type(descriptor->element_type);
            for (const auto& field : descriptor->fields)
                enqueue_type(field.type_id);
            if (descriptor->function_signature) {
                enqueue_type(descriptor->function_signature->return_type);
                for (const auto& parameter : descriptor->function_signature->parameters)
                    enqueue_type(parameter.type_id);
            }
        }
    }
    const auto& dependency_types = type_closure.empty() ? types : std::span<const core::DataTypeDescriptor>{type_closure};
    if (!type_closure_complete && file.dependency_coverage == core::SourceDependencyCoverage::complete)
        file.dependency_coverage = core::SourceDependencyCoverage::partial;
    const auto add_semantic_dependency = [&](core::SourceDependencyEntityKind kind, std::string_view entity_id) {
        if (!entity_id.empty())
            semantic_dependencies.emplace(kind, std::string{entity_id}, "");
    };
    for (const auto& type : dependency_types) {
        add_namespace_dependency(type.namespace_id);
        add_semantic_dependency(core::SourceDependencyEntityKind::data_type, type.id);
        add_semantic_dependency(core::SourceDependencyEntityKind::data_type, type.element_type);
        for (const auto& field : type.fields) {
            add_semantic_dependency(core::SourceDependencyEntityKind::structure_field, field.id);
            add_semantic_dependency(core::SourceDependencyEntityKind::data_type, field.type_id);
        }
        for (const auto& value : type.enum_values)
            add_semantic_dependency(core::SourceDependencyEntityKind::enum_value, value.id);
        if (type.function_signature) {
            add_semantic_dependency(core::SourceDependencyEntityKind::data_type,
                                    type.function_signature->return_type);
            for (const auto& parameter : type.function_signature->parameters) {
                add_semantic_dependency(core::SourceDependencyEntityKind::function_parameter, parameter.id);
                add_semantic_dependency(core::SourceDependencyEntityKind::data_type, parameter.type_id);
            }
        }
    }
    for (const auto& global : globals) {
        add_namespace_dependency(global.namespace_id);
        add_semantic_dependency(core::SourceDependencyEntityKind::global_symbol, global.id);
        add_semantic_dependency(core::SourceDependencyEntityKind::data_type, global.type_id);
    }
    std::ranges::sort(function_ids);
    function_ids.erase(std::unique(function_ids.begin(), function_ids.end()), function_ids.end());
    if (!function_ids.empty()) {
        const auto facade = context_.project_state.facade;
        const auto dependency_index = facade ? facade->dependency_index() : nullptr;
        if (!dependency_index)
            file.dependency_coverage = core::SourceDependencyCoverage::unknown;
        else {
            constexpr std::size_t batch_size{500U};
            std::size_t loaded_count{};
            for (std::size_t offset{}; offset < function_ids.size(); offset += batch_size) {
                const auto count = std::min(batch_size, function_ids.size() - offset);
                const auto snapshots = dependency_index->query_source_function_dependencies(
                    std::span<const std::string>{function_ids}.subspan(offset, count));
                if (!snapshots)
                    throw RpcError{-32001, "Unable to read dependencies for a rendered function file: " +
                                               snapshots.error().message};
                loaded_count += snapshots->size();
                for (const auto& snapshot : *snapshots) {
                    if (snapshot.coverage == core::SourceDependencyCoverage::unknown)
                        file.dependency_coverage = core::SourceDependencyCoverage::unknown;
                    else if (snapshot.coverage == core::SourceDependencyCoverage::partial &&
                             file.dependency_coverage == core::SourceDependencyCoverage::complete)
                        file.dependency_coverage = core::SourceDependencyCoverage::partial;
                    for (const auto& dependency : snapshot.dependencies)
                        semantic_dependencies.emplace(
                            static_cast<core::SourceDependencyEntityKind>(dependency.entity_kind),
                            dependency.entity_id, dependency.facet);
                }
            }
            if (loaded_count != function_ids.size() &&
                file.dependency_coverage == core::SourceDependencyCoverage::complete)
                file.dependency_coverage = core::SourceDependencyCoverage::partial;
        }
    }
    file.dependencies.assign(semantic_dependencies.begin(), semantic_dependencies.end());

    std::set<std::string, std::less<>> include_paths;
    std::istringstream lines{file.content};
    std::string line;
    while (std::getline(lines, line)) {
        const auto first = line.find_first_not_of(" \t");
        if (first == std::string::npos || !std::string_view{line}.substr(first).starts_with("#include"))
            continue;
        const auto include = std::string_view{line}.substr(first);
        const auto quote_start = include.find('"');
        const auto quote_end = quote_start == std::string_view::npos ? std::string_view::npos
                                                                      : include.find('"', quote_start + 1U);
        if (quote_start == std::string_view::npos || quote_end == std::string_view::npos)
            continue;
        const std::filesystem::path path{
            include.substr(quote_start + 1U, quote_end - quote_start - 1U)};
        if (path.is_absolute() || path.has_root_name() || path.has_root_directory() ||
            std::ranges::any_of(path, [](const auto& component) { return component == "." || component == ".."; }))
            continue;
        include_paths.emplace(path.lexically_normal().generic_string());
    }
    std::unordered_map<std::string, core::SourceFileIdentity> owners_by_path;
    if (!include_paths.empty() && query) {
        std::vector<std::string> paths(include_paths.begin(), include_paths.end());
        constexpr std::size_t path_batch_size{core::contracts::maximum_generated_source_file_path_lookup_count};
        for (std::size_t offset{}; offset < paths.size(); offset += path_batch_size) {
            const auto count = std::min(path_batch_size, paths.size() - offset);
            const auto summaries = query->generated_source_file_summaries_by_path(
                std::span<const std::string>{paths}.subspan(offset, count));
            if (!summaries)
                throw RpcError{-32001, "Unable to resolve generated include owners: " + summaries.error().message};
            for (const auto& summary : *summaries)
                owners_by_path.insert_or_assign(
                    std::filesystem::path{summary.relative_path}.generic_string(),
                    core::SourceFileIdentity{summary.id});
        }
    }
    std::vector<std::string> referenced_type_ids;
    for (const auto& dependency : file.dependencies)
        if (dependency.entity_kind == core::SourceDependencyEntityKind::data_type &&
            !dependency.entity_id.empty())
            referenced_type_ids.push_back(dependency.entity_id);
    std::ranges::sort(referenced_type_ids);
    referenced_type_ids.erase(std::unique(referenced_type_ids.begin(), referenced_type_ids.end()),
                              referenced_type_ids.end());
    constexpr std::size_t type_batch_size{core::contracts::maximum_project_model_type_descriptor_lookup_count};
    for (std::size_t offset{}; query && offset < referenced_type_ids.size(); offset += type_batch_size) {
        const auto count = std::min(type_batch_size, referenced_type_ids.size() - offset);
        std::vector<core::GeneratedSourceFileMember> members;
        members.reserve(count);
        for (const auto& type_id : std::span<const std::string>{referenced_type_ids}.subspan(offset, count))
            members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                               core::GeneratedSourceEntityRole::declaration});
        const auto memberships = query->generated_source_member_owners(members);
        if (!memberships)
            throw RpcError{-32001, "Unable to resolve included type source owners: " + memberships.error().message};
        for (const auto& membership : *memberships)
            owners_by_path.try_emplace(
                std::filesystem::path{membership.relative_path}.generic_string(),
                core::SourceFileIdentity{membership.file_id});
    }
    for (const auto& path : include_paths) {
        if (const auto owner = owners_by_path.find(path); owner != owners_by_path.end()) {
            file.included_source_files.push_back(owner->second);
        } else if (path.starts_with("functions/") || path.starts_with("globals/") || path.starts_with("types/")) {
            if (file.dependency_coverage == core::SourceDependencyCoverage::complete)
                file.dependency_coverage = core::SourceDependencyCoverage::partial;
        }
    }
    std::ranges::sort(file.included_source_files);
    file.included_source_files.erase(std::unique(file.included_source_files.begin(),
                                                 file.included_source_files.end()),
                                     file.included_source_files.end());
    return file;
}

void BackendSourceRpcService::publish_raw_source_file(const core::GeneratedSourceFile& layout, std::string_view content) const {
    const auto facade = context_.project_state.facade;
    const auto live_query = facade ? facade->query() : nullptr;
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin the rendered source file's dependency inputs."};
    publish_materialized_source_file(raw_source_file_snapshot(layout, content, query));
}

void BackendSourceRpcService::publish_current_generated_source_file(
    const core::GeneratedSourceFile& file, bool queue_missing_function_artifacts,
    const SourceProjectMetadata* metadata) const {
    telemetry::Span span{"source.file.regenerate", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.file.kind", static_cast<std::int64_t>(file.kind));
    span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
    span.attribute("recode.source.file.extension",
                   std::filesystem::path{file.relative_path}.extension().string());
    std::scoped_lock path_publication_lock{source_file_publication_lock_for(file.relative_path)};
    if (file.kind == core::GeneratedSourceFileKind::implementation) {
        publish_function_file_layout(file, std::nullopt, {}, nullptr, queue_missing_function_artifacts);
        span.result("implementation_published");
        return;
    }
    static_cast<void>(publish_generated_source_header_file_layout(file, std::nullopt, {},
                                                                  queue_missing_function_artifacts, metadata));
    span.result("header_published");
}

[[nodiscard]] std::optional<std::vector<core::GeneratedSourceFile>>
BackendSourceRpcService::existing_function_file_layouts(const core::FunctionSnapshot& function, std::filesystem::path& source_relative, std::filesystem::path& header_relative, const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
    const auto default_source = source::GeneratedSourceRepository::function_source_relative_path(
        function, ".cpp", context_.query_state.project_function_count);
    const auto default_header = source::GeneratedSourceRepository::function_source_relative_path(
        function, ".h", context_.query_state.project_function_count);
    source_relative = default_source;
    header_relative = default_header;
    if (!query)
        return std::nullopt;
    const std::array members{
        core::GeneratedSourceFileMember{core::GeneratedSourceEntityKind::function,
                                        function.key.entity.value(),
                                        core::GeneratedSourceEntityRole::definition},
        core::GeneratedSourceFileMember{core::GeneratedSourceEntityKind::function,
                                        function.key.entity.value(),
                                        core::GeneratedSourceEntityRole::declaration}};
    const auto owners = query->generated_source_member_owners(members);
    if (!owners)
        throw RpcError{-32001, "Unable to resolve prepared function file ownership: " + owners.error().message};

    const auto owner_for = [&](const core::GeneratedSourceFileMember& member)
        -> const core::contracts::GeneratedSourceMemberOwner* {
        const auto found = std::ranges::find(*owners, member, &core::contracts::GeneratedSourceMemberOwner::member);
        return found == owners->end() ? nullptr : std::addressof(*found);
    };
    const auto* source_owner = owner_for(members[0]);
    const auto* header_owner = owner_for(members[1]);
    std::vector<std::string> file_ids;
    file_ids.reserve(2U);
    for (const auto* owner : {source_owner, header_owner}) {
        if (owner == nullptr)
            continue;
        if (owner->file_id.empty() || owner->relative_path.empty())
            throw RpcError{-32001, "Prepared function file ownership is missing its stable identity or path."};
        if (std::ranges::find(file_ids, owner->file_id) == file_ids.end())
            file_ids.push_back(owner->file_id);
    }
    const auto selected_files = query->generated_source_files_by_identity(file_ids);
    if (!selected_files)
        throw RpcError{-32001, "Unable to load prepared function file layouts: " + selected_files.error().message};
    if (selected_files->size() != file_ids.size())
        throw RpcError{-32001, "Prepared function file ownership points to a missing generated file."};

    const auto selected_file_for = [&](const core::contracts::GeneratedSourceMemberOwner* owner,
                                       const core::GeneratedSourceFileMember& member,
                                       core::GeneratedSourceFileKind expected_kind)
        -> const core::GeneratedSourceFile* {
        if (owner == nullptr)
            return nullptr;
        const auto found = std::ranges::find(*selected_files, owner->file_id, &core::GeneratedSourceFile::id);
        if (found == selected_files->end() || found->relative_path != owner->relative_path ||
            found->kind != expected_kind || std::ranges::find(found->members, member) == found->members.end())
            throw RpcError{-32602, "Prepared function file ownership is incompatible with its generated role."};
        return std::addressof(*found);
    };
    const auto* source_file = selected_file_for(source_owner, members[0],
                                                core::GeneratedSourceFileKind::implementation);
    const auto* header_file = selected_file_for(header_owner, members[1], core::GeneratedSourceFileKind::header);
    if (source_owner != nullptr)
        source_relative = std::filesystem::path{source_owner->relative_path};
    if (header_owner != nullptr)
        header_relative = std::filesystem::path{header_owner->relative_path};
    else if (source_owner != nullptr)
        header_relative.clear();

    // A missing definition file needs the bounded layout-registration path.
    if (source_file == nullptr)
        return std::nullopt;
    std::vector<core::GeneratedSourceFile> files;
    files.reserve(2U);
    files.push_back(*source_file);
    if (!header_relative.empty()) {
        if (header_file == nullptr)
            return std::nullopt;
        files.push_back(*header_file);
    }
    return files;
}

void BackendSourceRpcService::invoke_refresh_function_snapshot(std::string_view function_id) {
    context_.refresh_function_snapshot(function_id);
}

[[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> BackendSourceRpcService::type_lookup_query() const {
    const auto& pinned_query = context_.query_state.project_query;
    if (pinned_query) {
        if (!context_.project_state.facade)
            return pinned_query;
        const auto live_query = context_.project_state.facade->query();
        if (!live_query || live_query->current_revision() != pinned_query->current_revision())
            return live_query;
        return pinned_query;
    }
    return context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
}

[[nodiscard]] core::Result<std::shared_ptr<const core::NamespacePathMappingIndex>>
BackendSourceRpcService::namespace_path_mapping_index(std::shared_ptr<const core::contracts::IProjectQuery> query) const {
    static_cast<void>(query);
    static const auto empty = std::make_shared<const core::NamespacePathMappingIndex>();
    return empty;
}

void BackendSourceRpcService::apply_current_namespace_paths(core::SourceMaterializationInput& input, const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
    if (!query)
        return;
    std::vector<std::string> unresolved_namespace_paths;
    unresolved_namespace_paths.reserve(input.types.size() + input.functions.size() + input.globals.size());
    const auto collect_namespace_paths = [&unresolved_namespace_paths](const auto& rows) {
        for (const auto& row : rows)
            if (row.namespace_id.empty() && !row.namespace_name.empty())
                unresolved_namespace_paths.push_back(row.namespace_name);
    };
    collect_namespace_paths(input.types);
    collect_namespace_paths(input.functions);
    collect_namespace_paths(input.globals);
    std::ranges::sort(unresolved_namespace_paths);
    unresolved_namespace_paths.erase(std::unique(unresolved_namespace_paths.begin(), unresolved_namespace_paths.end()),
                                     unresolved_namespace_paths.end());
    std::unordered_map<std::string, core::NamespaceId> namespace_ids_by_path;
    namespace_ids_by_path.reserve(unresolved_namespace_paths.size());
    constexpr std::size_t batch_size{400U};
    for (std::size_t offset{}; offset < unresolved_namespace_paths.size(); offset += batch_size) {
        const auto count = std::min(batch_size, unresolved_namespace_paths.size() - offset);
        const auto mappings = query->namespace_ids_by_current_paths_checked(
            std::span<const std::string>{unresolved_namespace_paths}.subspan(offset, count));
        if (!mappings)
            throw RpcError{-32001, "Unable to resolve generated source namespace paths: " + mappings.error().message};
        for (const auto& mapping : *mappings)
            namespace_ids_by_path.insert_or_assign(mapping.current_path, mapping.namespace_id);
    }
    const auto resolve_namespace_ids = [&namespace_ids_by_path](auto& rows) {
        for (auto& row : rows)
            if (row.namespace_id.empty())
                if (const auto found = namespace_ids_by_path.find(row.namespace_name);
                    found != namespace_ids_by_path.end())
                    row.namespace_id = found->second;
    };
    resolve_namespace_ids(input.types);
    resolve_namespace_ids(input.functions);
    resolve_namespace_ids(input.globals);

    std::vector<core::NamespaceId> namespace_ids;
    namespace_ids.reserve(input.types.size() + input.functions.size() + input.globals.size());
    std::unordered_set<core::NamespaceId> seen;
    seen.reserve(namespace_ids.capacity());
    const auto collect = [&namespace_ids, &seen](const auto& rows) {
        for (const auto& row : rows)
            if (!row.namespace_id.empty() && seen.emplace(row.namespace_id).second)
                namespace_ids.push_back(row.namespace_id);
    };
    collect(input.types);
    collect(input.functions);
    collect(input.globals);
    std::unordered_map<core::NamespaceId, std::string> current_paths;
    current_paths.reserve(namespace_ids.size());
    for (std::size_t offset{}; offset < namespace_ids.size(); offset += batch_size) {
        const auto count = std::min(batch_size, namespace_ids.size() - offset);
        const auto mappings = query->namespace_paths_by_identity_checked(
            std::span<const core::NamespaceId>{namespace_ids}.subspan(offset, count));
        if (!mappings)
            throw RpcError{-32001, "Unable to resolve source namespace identities: " + mappings.error().message};
        for (const auto& mapping : *mappings)
            current_paths.insert_or_assign(mapping.namespace_id, mapping.current_path);
    }
    const auto apply = [&current_paths](auto& rows) {
        for (auto& row : rows)
            if (const auto path = current_paths.find(row.namespace_id); path != current_paths.end())
                row.namespace_name = path->second;
    };
    apply(input.types);
    apply(input.functions);
    apply(input.globals);
}

[[nodiscard]] std::uint64_t BackendSourceRpcService::invoke_entity_last_modified(std::string_view id) const {
    return context_.entity_last_modified(id);
}

void BackendSourceRpcService::include_materialized_type_declarations(const std::filesystem::path& header_path, std::unordered_map<std::string, bool>& declarations, core::GeneratedSourceFile* layout) const {
    constexpr std::uintmax_t maximum_header_bytes{16U * 1024U * 1024U};
    constexpr std::uintmax_t maximum_layout_order_scan_bytes{64U * 1024U * 1024U};
    constexpr std::size_t maximum_cached_declarations{50'000U};
    constexpr std::size_t maximum_layout_order_members{200'000U};
    const bool layout_order_requested = layout != nullptr && !layout->members.empty();
    if (layout_order_requested && layout->members.size() > maximum_layout_order_members)
        throw RpcError{-32001, "Generated source layout exceeds the 200,000-member ordering limit"};
    const bool needs_type_scan =
        std::ranges::any_of(declarations, [](const auto& entry) { return !entry.second; });
    if (!needs_type_scan && !layout_order_requested)
        return;
    std::error_code error;
    const auto size = std::filesystem::file_size(header_path, error);
    if (error)
        return;
    if (layout_order_requested && size > maximum_layout_order_scan_bytes)
        throw RpcError{-32001, "Generated source file exceeds the 64 MiB layout ordering limit"};
    if (!layout_order_requested && size > maximum_header_bytes)
        return;
    const auto modified = std::filesystem::last_write_time(header_path, error);
    if (error)
        return;
    const auto normalized_path = std::filesystem::absolute(header_path, error).lexically_normal().generic_string();
    if (error)
        return;
    bool declarations_cached{};
    {
        std::scoped_lock lock{materialized_type_declaration_cache_mutex_};
        if (materialized_type_declaration_cache_ && materialized_type_declaration_cache_->path == normalized_path &&
            materialized_type_declaration_cache_->size == size &&
            materialized_type_declaration_cache_->modified == modified) {
            for (auto& [type_id, has_declaration] : declarations)
                if (!has_declaration && materialized_type_declaration_cache_->declared_type_ids.contains(type_id))
                    has_declaration = true;
            declarations_cached = true;
        }
    }
    const bool needs_type_scan_after_cache = needs_type_scan && !declarations_cached && size <= maximum_header_bytes;
    if (!needs_type_scan_after_cache && !layout_order_requested)
        return;

    std::ifstream input{header_path, std::ios::binary};
    if (!input)
        return;
    std::vector<std::string> unresolved_type_ids;
    if (needs_type_scan_after_cache) {
        unresolved_type_ids.reserve(declarations.size());
        for (const auto& [type_id, has_declaration] : declarations)
            if (!has_declaration)
                unresolved_type_ids.push_back(type_id);
    }
    const auto scan_byte_limit = layout_order_requested ? maximum_layout_order_scan_bytes : maximum_header_bytes;
    const auto scan = GeneratedSourceLayoutScanner::scan_header(
        input, unresolved_type_ids, layout_order_requested ? layout : nullptr, scan_byte_limit,
        static_cast<std::size_t>(scan_byte_limit), maximum_cached_declarations, maximum_layout_order_members);
    if (!scan)
        throw RpcError{-32001, "Unable to scan generated source markers: " + scan.error().message};

    for (const auto& type_id : scan->declared_type_ids)
        if (const auto found = declarations.find(type_id); found != declarations.end())
            found->second = true;
    if (needs_type_scan_after_cache && scan->declaration_cacheable) {
        std::unordered_set<std::string> declared_type_ids;
        declared_type_ids.reserve(scan->declared_type_ids.size());
        for (const auto& type_id : scan->declared_type_ids)
            declared_type_ids.emplace(type_id);
        std::scoped_lock lock{materialized_type_declaration_cache_mutex_};
        materialized_type_declaration_cache_ =
            MaterializedTypeDeclarationCache{normalized_path, size, modified, std::move(declared_type_ids)};
    }
    if (!scan->member_order.empty()) {
        std::vector<core::GeneratedSourceFileMember> ordered_members;
        ordered_members.reserve(layout->members.size());
        for (const auto index : scan->member_order)
            ordered_members.push_back(std::move(layout->members[index]));
        layout->members = std::move(ordered_members);
    }
}

[[nodiscard]] bool BackendSourceRpcService::has_process_local_source_overlays(std::string_view function_id) const {
    const std::string function_prefix = std::string{function_id} + ".";
    const auto has_scoped_overlay = [&](const auto& values, std::string_view prefix) {
        return std::ranges::any_of(values, [&](const auto& value) { return value.first.starts_with(prefix); });
    };
    return context_.source_state.function_renames.contains(std::string{function_id}) ||
           has_scoped_overlay(context_.source_state.variable_renames, function_prefix) ||
           // These name maps are populated while building ordinary artifacts and are caches of discovered
           // native names. User renames are recorded in variable_renames, so treating these caches as edits
           // needlessly rebuilds every durable presentation after the first source-tree publication.
           has_scoped_overlay(context_.source_state.local_type_overrides, function_prefix + "local.") ||
           has_scoped_overlay(context_.source_state.local_variable_type_bindings, function_prefix + "local.") ||
           context_.source_state.local_type_signature_overrides.contains(std::string{function_id}) ||
           !context_.source_state.global_renames.empty() || !context_.source_state.global_type_overrides.empty();
}

} // namespace recode::runtime::rpc::service
