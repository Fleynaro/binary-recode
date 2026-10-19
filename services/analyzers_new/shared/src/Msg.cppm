// Module purpose: provide the console warning/error overloads used by selected
// translated analyzers, with the owning analyzer and active trace preserved as
// structured telemetry rather than depending on Ghidra's UI logging framework.
export module analyzers_new.Msg;
import std;
import recode.observability.telemetry;

export namespace ghidra::util {
/// Adapts the selected Ghidra console diagnostics to the shared telemetry API without GUI or logger state.
/// The class is stateless; every call emits one record on the caller's active operation context.
class Msg final {
private:
    /// Preserve the original non-instantiable static utility class.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/Msg.java (<init>())
    Msg() = default;

public:
    /// Emit a source-compatible warning without a GUI dialog.
    /// @param originator Original logger/class label; callers use stable analyzer names.
    /// @param message Original human-readable diagnostic supplied by the analyzer.
    /// @sideeffects Emits a WARN record on the active OpenTelemetry operation.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/Msg.java (warn(Object,Object))
    static void warn(std::string_view originator, std::string_view message) {
        using namespace recode::observability::telemetry;
        const std::array<Field, 1> fields{{{"ghidra.msg.originator", std::string(originator)}}};
        recode::observability::telemetry::log(Severity::warning, "analysis", message, fields);
    }

    /// Emit a source-compatible error without a GUI dialog.
    /// @param originator Original logger/class label; callers use stable analyzer names.
    /// @param message Original human-readable diagnostic supplied by the analyzer.
    /// @sideeffects Emits a mandatory ERROR record on the active OpenTelemetry operation.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/Msg.java (error(Object,Object))
    static void error(std::string_view originator, std::string_view message) {
        using namespace recode::observability::telemetry;
        const std::array<Field, 1> fields{{{"ghidra.msg.originator", std::string(originator)}}};
        recode::observability::telemetry::log_required(Severity::error, "analysis", message, fields);
    }

    /// Preserve error severity while preventing exception payloads from entering telemetry.
    /// @param originator Original logger/class label; callers use stable analyzer names.
    /// @param message Original human-readable diagnostic supplied by the analyzer.
    /// @param cause Native cause whose details may contain file contents or binary-derived text.
    /// @sideeffects Emits a mandatory ERROR record with a bounded exception category on the active operation.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/Msg.java (error(Object,Object,Throwable))
    static void error(std::string_view originator, std::string_view message, const std::exception& cause) {
        using namespace recode::observability::telemetry;
        // Keep the source exception object alive at the call boundary without logging its payload.
        static_cast<void>(cause);
        const std::array<Field, 2> fields{{
            {"ghidra.msg.originator", std::string(originator)},
            {"error.category", std::string("native_exception")},
        }};
        recode::observability::telemetry::log_required(Severity::error, "analysis", message, fields);
    }
};
}
