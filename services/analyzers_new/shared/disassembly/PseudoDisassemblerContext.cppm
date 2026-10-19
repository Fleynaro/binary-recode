// Module purpose: hold temporary processor-context overrides used by pseudo
// disassembly without mutating Program's persistent register map. Overrides are
// ordered by address and can be queried for the nearest effective value.
export module analyzers_new.PseudoDisassemblerContext;
import std;
import analyzers_new.model;
import analyzers_new.BigInteger;
import recode.core.processor_context;

export namespace ghidra::app::util {
using ghidra::program::model::address::AddressPtr;
using ghidra::program::model::lang::RegisterPtr;
using ghidra::program::model::lang::RegisterValuePtr;
using ghidra::program::model::lang::RegisterValue;
using ghidra::program::model::listing::ProgramContext;
using java::math::BigInteger;

/// Overlay temporary values on ProgramContext while preserving its read-only base.
class PseudoDisassemblerContext {
public:
    /// Each override retains source register/address identities and exact value bits.
    struct Override {
        /// Register whose context bits are overridden.
        RegisterPtr reg;
        /// Address where the override becomes effective.
        AddressPtr address;
        /// Exact arbitrary-width context value.
        BigInteger value;
    };

private:
    /// Program state is borrowed and must outlive this pseudo context.
    ProgramContext& base_;
    /// Latest address used by source methods without an explicit address parameter.
    AddressPtr currentAddress_;
    /// Overrides retain insertion order so later same-address writes replace earlier ones.
    std::vector<Override> overrides_;

public:
    /// Construct a temporary context view over the Program's persistent context.
    /// @param programContext Program-owned context; must outlive this view.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassemblerContext.java
    explicit PseudoDisassemblerContext(ProgramContext& programContext) : base_(programContext) {}

    /// Start a source flow at an address before resolving its register values.
    /// @param address Flow entry address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassemblerContext.java
    void flowStart(AddressPtr const& address) { currentAddress_ = address; }

    /// Read the language's base context register.
    /// @return Program context's base register identity, or null if none exists.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassemblerContext.java
    RegisterPtr getBaseContextRegister() const { return base_.getBaseContextRegister(); }

    /// Set a future context value without changing persistent Program state.
    /// @param reg Register receiving the override.
    /// @param address Inclusive address where the value begins.
    /// @param value Exact arbitrary-width value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassemblerContext.java
    void setValue(RegisterPtr const& reg, AddressPtr const& address, BigInteger const& value) {
        if (!reg || !address) {
            throw std::invalid_argument("Pseudo-disassembly context requires a register and address");
        }
        auto existing = std::ranges::find_if(overrides_, [&](Override const& item) {
            return item.reg == reg && item.address->equals(address);
        });
        if (existing != overrides_.end()) {
            existing->value = value;
        }
        else {
            overrides_.push_back({reg, address, value});
        }
    }

    /// Accept optional source RegisterValue values used by FunctionStart patterns.
    /// @param reg Register receiving the override.
    /// @param address Inclusive address where the value begins.
    /// @param value Optional unsigned RegisterValue; absent values do not alter context.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassemblerContext.java
    void setValue(RegisterPtr const& reg, AddressPtr const& address,
        std::optional<BigInteger> const& value) {
        if (value) {
            setValue(reg, address, *value);
        }
    }

    /// Seed from a RegisterValue while retaining only its complete unsigned value.
    /// @param address Address where the value applies.
    /// @param value Register and masked value to install.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassemblerContext.java
    void setFutureRegisterValue(AddressPtr const& address, RegisterValuePtr const& value) {
        if (value) {
            setValue(value->getRegister(), address, value->getUnsignedValue());
        }
    }

    /// Resolve the most recent temporary or persistent value for a register/address.
    /// @param reg Register being read.
    /// @param address Query address; null uses the current flow start.
    /// @return RegisterValue synthesized from the selected context or null when no value exists.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassemblerContext.java
    RegisterValuePtr getRegisterValue(RegisterPtr const& reg, AddressPtr const& address) const {
        auto query = address ? address : currentAddress_;
        if (!reg || !query) {
            return nullptr;
        }
        Override const* best = nullptr;
        for (auto const& item : overrides_) {
            if (item.reg == reg && item.address->getAddressSpace().equals(query->getAddressSpace()) &&
                item.address->compareTo(query) <= 0 &&
                (!best || item.address->compareTo(best->address) >= 0)) {
                best = std::addressof(item);
            }
        }
        if (best) {
            return std::make_shared<RegisterValue>(reg, best->value);
        }
        return base_.getRegisterValue(reg, query);
    }

    /// Resolve a register at the current flow start.
    /// @param reg Register being queried.
    /// @return Temporary/persistent value or null when undefined.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassemblerContext.java
    RegisterValuePtr getRegisterValue(RegisterPtr const& reg) const {
        return getRegisterValue(reg, currentAddress_);
    }

    /// Expose ordered overrides for a context-aware decoder bridge.
    /// @return Read-only override view valid until this context changes or is destroyed.
    /// Original: C++ analyzer runtime bridge for Ghidra PseudoDisassemblerContext.
    const std::vector<Override>& getOverrides() const { return overrides_; }
    /// Build the named Sleigh context using effective temporary values before persistent defaults.
    /// @param language Source language metadata; register identities come from the bound context.
    /// @param address Decode location whose latest effective overrides are selected.
    /// @return Immutable primitive decoder fields; no persistent ProgramContext writes occur.
    /// Original: native decoder bridge for Ghidra PseudoDisassemblerContext.getRegisterValue.
    recode::core::ProcessorContext build(const ghidra::program::model::lang::Language& language,
        const AddressPtr& address) const {
        if (!address) throw std::invalid_argument("Decode context requires an address");
        static_cast<void>(language);
        recode::core::ProcessorContextBuilder builder;
        auto registers = base_.getRegistersWithValues();
        for (const auto& entry : overrides_) {
            if (entry.reg && entry.reg->isProcessorContext() &&
                std::ranges::find(registers, entry.reg) == registers.end()) registers.push_back(entry.reg);
        }
        for (const auto& reg : registers) {
            if (!reg || !reg->isProcessorContext()) continue;
            const auto value = getRegisterValue(reg, address);
            if (!value) continue;
            const auto bits = value->getUnsignedValue();
            if (!bits) continue;
            const auto bytes = bits->toByteArray();
            std::uint64_t raw = 0;
            const auto first = bytes.size() > sizeof(raw) ? bytes.size() - sizeof(raw) : 0;
            for (std::size_t index = first; index < bytes.size(); ++index)
                raw = (raw << 8) | static_cast<std::uint8_t>(bytes[index]);
            builder.set(reg->getName(), raw);
        }
        return std::move(builder).build();
    }
};
}
