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
// Module purpose: Preserve the command boundary used by shared-return analysis
// when setting a flow override on one instruction or an instruction address set.
// Reference and p-code repair remains the Instruction model's responsibility.
export module analyzers_new.SetFlowOverrideCmd;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.command;

export namespace ghidra::app::cmd::disassemble {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using ghidra::util::task::TaskMonitor;
using ghidra::framework::cmd::BackgroundCommand;

/// Applies an override through the model so instruction/reference events remain visible.
class SetFlowOverrideCmd final : public BackgroundCommand<Program> {
    /// Single instruction target; null when the range constructor is used.
    AddressPtr instAddr;
    /// Borrowed instruction-set view; null for the single-address constructor.
    const AddressSetView* set;
    /// Requested stable Java FlowOverride ordinal.
    FlowOverride flowOverride;

    /// Initialize the mutually exclusive set/address command state.
    /// @param set Optional view retained until applyTo completes.
    /// @param instAddr Optional single instruction address.
    /// @param flowOverride Requested instruction-flow replacement.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/SetFlowOverrideCmd.java
    SetFlowOverrideCmd(const AddressSetView* set, AddressPtr instAddr, FlowOverride flowOverride)
        : BackgroundCommand<Program>("Set Flow Override", true, true, true),
          instAddr(std::move(instAddr)), set(set), flowOverride(flowOverride) {}

public:
    /// Address one instruction without expanding its function body.
    /// @param instAddr Address of the instruction to override.
    /// @param flowOverride Requested flow replacement.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/SetFlowOverrideCmd.java
    SetFlowOverrideCmd(AddressPtr instAddr, FlowOverride flowOverride)
        : SetFlowOverrideCmd(nullptr, std::move(instAddr), flowOverride) {}

    /// Address all instructions whose starts belong to a borrowed set view.
    /// @param set Set retained by reference until applyTo returns.
    /// @param flowOverride Requested flow replacement.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/SetFlowOverrideCmd.java
    SetFlowOverrideCmd(const AddressSetView& set, FlowOverride flowOverride)
        : SetFlowOverrideCmd(&set, nullptr, flowOverride) {}

    using BackgroundCommand<Program>::applyTo;

    /// Apply in listing order; set-mode cancellation returns success as in Java.
    /// @param program Program whose instruction model owns mutation side effects.
    /// @param monitor Progress and cancellation monitor for set mode.
    /// @return False only when the single addressed instruction does not exist.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/SetFlowOverrideCmd.java
    bool applyTo(Program& program, TaskMonitor& monitor) override {
        if (set != nullptr) {
            std::int32_t cnt = 0;
            // The source approximates one instruction per address range deliberately.
            monitor.initialize(set->getNumAddressRanges());
            auto instructions = program.getListing().getInstructions(*set, true);
            while (instructions.hasNext()) {
                auto instr = instructions.next();
                if (monitor.isCancelled()) {
                    break;
                }
                instr->setFlowOverride(flowOverride);
                monitor.setProgress(++cnt);
            }
            return true;
        }
        auto instr = program.getListing().getInstructionAt(instAddr);
        if (instr == nullptr) {
            return false;
        }
        if (instr->getFlowOverride() == flowOverride) {
            return true;
        }
        instr->setFlowOverride(flowOverride);
        return true;
    }
};
}
