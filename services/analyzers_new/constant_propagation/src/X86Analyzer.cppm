/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Preserve the x86-selected propagation evaluator, including LEA
// reference creation after symbolic context evaluation and the exclusion of
// flow references outside memory unless the destination is external.
export module analyzers_new.X86Analyzer;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.ConstantPropagationAnalyzer;
import analyzers_new.ConstantPropagationContextEvaluator;
import analyzers_new.SymbolicPropogator;
import analyzers_new.VarnodeContext;
import analyzers_new.reference_types;
import analyzers_new.SourceType;

export namespace ghidra::app::plugin::core::analysis {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::lang;
using namespace ghidra::program::model::symbol;
using ghidra::program::util::SymbolicPropogator;
using ghidra::program::util::VarnodeContext;
using ghidra::util::task::TaskMonitor;

/// The original x86 analyzer selected by the processor identity, not display aliases.
class X86Analyzer final : public ConstantPropagationAnalyzer {
    /// Original processor singleton name used for registration and selection.
    static constexpr std::string_view PROCESSOR_NAME = "x86";
public:
    /// Claim x86 and retain the inherited constant-reference options/priority.
    /// Original: Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java
    X86Analyzer() : ConstantPropagationAnalyzer(std::string(PROCESSOR_NAME)) {}

    /// Select x86 without invoking the base class's canAnalyze default mutation.
    /// @param program Program whose processor singleton is compared by value.
    /// @return True only for the original x86 processor identity.
    /// Original: Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java
    bool canAnalyze(Program& program) override {
        return program.getLanguage().getProcessor().equals(
            Processor::findOrPossiblyCreateProcessor(std::string(PROCESSOR_NAME)));
    }

    /// Flow constants through an x86-specialized evaluator with original option setters.
    /// @param program Program whose memory bounds filter x86 reference candidates.
    /// @param flowStart Entry at which symbolic state begins.
    /// @param flowSet Optional original restriction view.
    /// @param symEval Propagator retained by the caller for this operation.
    /// @param monitor Cancellation monitor shared with evaluation.
    /// @return All addresses followed by the original symbolic engine.
    /// Original: Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java
    std::shared_ptr<AddressSetView> flowConstants(Program& program, AddressPtr flowStart,
        const AddressSetView* flowSet, SymbolicPropogator& symEval, TaskMonitor& monitor) override {
        /// Local evaluator preserves the source anonymous subclass's borrowed Program.
        class Evaluator final : public ConstantPropagationContextEvaluator {
            /// Borrowed program lives through the synchronous symbolic flow operation.
            Program& program;
        public:
            /// Retain the exact program and writable-memory setting for x86 callbacks.
            /// @param program Program supplying LEA address validation.
            /// @param monitor Original operation cancellation monitor.
            /// @param trustWriteMemOption Original effective writable-memory trust.
            /// Original: Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java
            Evaluator(Program& program, TaskMonitor& monitor, bool trustWriteMemOption)
                : ConstantPropagationContextEvaluator(monitor, trustWriteMemOption), program(program) {}
            /// Add a LEA operand-one DATA reference only when no reference already exists.
            /// @param context Symbolic register state following the current instruction.
            /// @param instr Current instruction, whose operand zero may be a register.
            /// @return False, allowing the propagator to continue after this callback.
            /// Original: Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java
            bool evaluateContext(VarnodeContext& context, const InstructionPtr& instr) override {
                auto mnemonic = instr->getMnemonicString();
                if (mnemonic == "LEA") {
                    auto operandAddress = instr->getAddress(0);
                    // The new model exposes operand addresses and Program register lookup, not Instruction::getRegister.
                    auto reg = operandAddress ? program.getRegister(operandAddress) : nullptr;
                    if (reg != nullptr) {
                        auto val = context.getValue(reg, false);
                        if (val) {
                            auto lval = val->longValue();
                            auto refAddr = instr->getMinAddress()->getNewAddress(lval);
                            if ((lval > 4096 || lval < 0) && program.getMemory().contains(refAddr)) {
                                if (instr->getOperandReferences(1).empty()) {
                                    instr->addOperandReference(1, refAddr, RefType::DATA, SourceType::ANALYSIS);
                                }
                            }
                        }
                    }
                }
                return false;
            }

            /// Reject flow outside memory before invoking the shared reference evaluator.
            /// @param context Symbolic state used by the base evaluator.
            /// @param instr Current instruction providing memory access.
            /// @param pcodeop Source p-code operation opcode.
            /// @param address Candidate reference destination.
            /// @param size Referenced byte width.
            /// @param dataType Optional inferred reference datatype.
            /// @param refType Original proposed reference kind.
            /// @return Base decision after the x86 memory/external guard.
            /// Original: Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java
            bool evaluateReference(VarnodeContext& context, const InstructionPtr& instr,
                std::int32_t pcodeop, AddressPtr address, std::int32_t size,
                DataTypePtr dataType, const RefType& refType) override {
                // Program memory is the model-owned equivalent of the Java Instruction.getMemory() view.
                if (refType.isFlow() && !program.getMemory().contains(address) && !address->isExternalAddress()) {
                    return false;
                }
                return ConstantPropagationContextEvaluator::evaluateReference(
                    context, instr, pcodeop, std::move(address), size, std::move(dataType), refType);
            }
        };
        Evaluator eval(program, monitor, trustWriteMemOption);
        eval.setTrustWritableMemory(trustWriteMemOption)
            .setMinSpeculativeOffset(minSpeculativeRefAddress)
            .setMaxSpeculativeOffset(maxSpeculativeRefAddress)
            .setMinStoreLoadOffset(minStoreLoadRefAddress)
            .setCreateComplexDataFromPointers(createComplexDataFromPointers);
        auto resultSet = symEval.flowConstants(flowStart, flowSet, eval, true, monitor);
        return std::make_shared<AddressSet>(std::move(resultSet));
    }
};
}
