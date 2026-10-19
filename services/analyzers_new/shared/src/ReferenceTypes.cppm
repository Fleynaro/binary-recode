/* ###
 * IP: GHIDRA
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 * 
 *      http://www.apache.org/licenses/LICENSE-2.0
 * 
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// C++23 translation of Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
// Module purpose: Instantiate the original mutually dependent reference-type singleton
// table after both final subclasses are complete. Initializer flags and signed-byte IDs
// are transferred mechanically from the locked Java source; this module adds no inference.
export module analyzers_new.reference_types;
export import :RefType;
export import :FlowType;
export import :DataRefType;

namespace ghidra::program::model::symbol {

// Original singleton INVALID; preserve its serialized ID and complete Java initializer.
const FlowType RefType::INVALID = FlowType::Builder(-2, "INVALID") .setHasFall() .build();

// Original singleton FLOW; preserve its serialized ID and complete Java initializer.
const FlowType RefType::FLOW = FlowType::Builder(-1, "FLOW") .setHasFall() .build();

// Original singleton FALL_THROUGH; preserve its serialized ID and complete Java initializer.
const FlowType RefType::FALL_THROUGH = FlowType::Builder(0, "FALL_THROUGH") .setHasFall() .build();

// Original singleton UNCONDITIONAL_JUMP; preserve its serialized ID and complete Java initializer.
const FlowType RefType::UNCONDITIONAL_JUMP = FlowType::Builder(1, "UNCONDITIONAL_JUMP") .setIsJump() .build();

// Original singleton CONDITIONAL_JUMP; preserve its serialized ID and complete Java initializer.
const FlowType RefType::CONDITIONAL_JUMP = FlowType::Builder(2, "CONDITIONAL_JUMP") .setHasFall() .setIsJump() .setIsConditional() .build();

// Original singleton UNCONDITIONAL_CALL; preserve its serialized ID and complete Java initializer.
const FlowType RefType::UNCONDITIONAL_CALL = FlowType::Builder(3, "UNCONDITIONAL_CALL") .setHasFall() .setIsCall() .build();

// Original singleton CONDITIONAL_CALL; preserve its serialized ID and complete Java initializer.
const FlowType RefType::CONDITIONAL_CALL = FlowType::Builder(4, "CONDITIONAL_CALL") .setHasFall() .setIsCall() .setIsConditional() .build();

// Original singleton TERMINATOR; preserve its serialized ID and complete Java initializer.
const FlowType RefType::TERMINATOR = FlowType::Builder(5, "TERMINATOR") .setIsTerminal() .build();

// Original singleton COMPUTED_JUMP; preserve its serialized ID and complete Java initializer.
const FlowType RefType::COMPUTED_JUMP = FlowType::Builder(6, "COMPUTED_JUMP") .setIsJump() .setIsComputed() .build();

// Original singleton CONDITIONAL_TERMINATOR; preserve its serialized ID and complete Java initializer.
const FlowType RefType::CONDITIONAL_TERMINATOR = FlowType::Builder(7, "CONDITIONAL_TERMINATOR") .setHasFall() .setIsTerminal() .setIsConditional() .build();

// Original singleton COMPUTED_CALL; preserve its serialized ID and complete Java initializer.
const FlowType RefType::COMPUTED_CALL = FlowType::Builder(8, "COMPUTED_CALL") .setHasFall() .setIsCall() .setIsComputed() .build();

// Original singleton CALL_TERMINATOR; preserve its serialized ID and complete Java initializer.
const FlowType RefType::CALL_TERMINATOR = FlowType::Builder(10, "CALL_TERMINATOR") .setIsCall() .setIsTerminal() .build();

// Original singleton COMPUTED_CALL_TERMINATOR; preserve its serialized ID and complete Java initializer.
const FlowType RefType::COMPUTED_CALL_TERMINATOR = FlowType::Builder(15, "COMPUTED_CALL_TERMINATOR") .setIsCall() .setIsTerminal() .setIsComputed() .build();

// Original singleton CONDITIONAL_CALL_TERMINATOR; preserve its serialized ID and complete Java initializer.
const FlowType RefType::CONDITIONAL_CALL_TERMINATOR = FlowType::Builder(14, "CONDITIONAL_CALL_TERMINATOR") .setIsCall() .setIsTerminal() .setIsConditional() .build();

// Original singleton CONDITIONAL_COMPUTED_CALL; preserve its serialized ID and complete Java initializer.
const FlowType RefType::CONDITIONAL_COMPUTED_CALL = FlowType::Builder( 13, "CONDITIONAL_COMPUTED_CALL") .setHasFall() .setIsCall() .setIsComputed() .setIsConditional() .build();

// Original singleton CONDITIONAL_COMPUTED_JUMP; preserve its serialized ID and complete Java initializer.
const FlowType RefType::CONDITIONAL_COMPUTED_JUMP = FlowType::Builder(12, "CONDITIONAL_COMPUTED_JUMP") .setHasFall() .setIsJump() .setIsComputed() .setIsConditional() .build();

// Original singleton JUMP_TERMINATOR; preserve its serialized ID and complete Java initializer.
const FlowType RefType::JUMP_TERMINATOR = FlowType::Builder(11, "JUMP_TERMINATOR") .setIsJump() .setIsTerminal() .build();

// Original singleton INDIRECTION; preserve its serialized ID and complete Java initializer.
const FlowType RefType::INDIRECTION = FlowType::Builder(9, "INDIRECTION") .build();

// Original singleton CALL_OVERRIDE_UNCONDITIONAL; preserve its serialized ID and complete Java initializer.
const FlowType RefType::CALL_OVERRIDE_UNCONDITIONAL = FlowType::Builder(16, "CALL_OVERRIDE_UNCONDITIONAL") .setHasFall() .setIsCall() .setIsOverride() .build();

// Original singleton JUMP_OVERRIDE_UNCONDITIONAL; preserve its serialized ID and complete Java initializer.
const FlowType RefType::JUMP_OVERRIDE_UNCONDITIONAL = FlowType::Builder(17, "JUMP_OVERRIDE_UNCONDITIONAL") .setIsJump() .setIsOverride() .build();

// Original singleton CALLOTHER_OVERRIDE_CALL; preserve its serialized ID and complete Java initializer.
const FlowType RefType::CALLOTHER_OVERRIDE_CALL = FlowType::Builder(18, "CALLOTHER_OVERRIDE_CALL") .setHasFall() .setIsCall() .setIsOverride() .build();

// Original singleton CALLOTHER_OVERRIDE_JUMP; preserve its serialized ID and complete Java initializer.
const FlowType RefType::CALLOTHER_OVERRIDE_JUMP = FlowType::Builder(19, "CALLOTHER_OVERRIDE_JUMP") .setIsJump() .setIsOverride() .build();

// Original singleton THUNK; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType THUNK_instance = DataRefType(127, "THUNK", 0); }
const RefType& RefType::THUNK = THUNK_instance;

// Original singleton DATA; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType DATA_instance = DataRefType(100, "DATA", 0); }
const RefType& RefType::DATA = DATA_instance;

// Original singleton PARAM; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType PARAM_instance = DataRefType(107, "PARAM", 0); }
const RefType& RefType::PARAM = PARAM_instance;

// Original singleton DATA_IND; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType DATA_IND_instance = DataRefType(114, "DATA_IND", DataRefType::INDX); }
const RefType& RefType::DATA_IND = DATA_IND_instance;

// Original singleton READ; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType READ_instance = DataRefType(101, "READ", DataRefType::READX); }
const RefType& RefType::READ = READ_instance;

// Original singleton WRITE; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType WRITE_instance = DataRefType(102, "WRITE", DataRefType::WRITEX); }
const RefType& RefType::WRITE = WRITE_instance;

// Original singleton READ_WRITE; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType READ_WRITE_instance = DataRefType(103, "READ_WRITE", DataRefType::READX | DataRefType::WRITEX); }
const RefType& RefType::READ_WRITE = READ_WRITE_instance;

// Original singleton READ_IND; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType READ_IND_instance = DataRefType(104, "READ_IND", DataRefType::READX | DataRefType::INDX); }
const RefType& RefType::READ_IND = READ_IND_instance;

// Original singleton WRITE_IND; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType WRITE_IND_instance = DataRefType(105, "WRITE_IND", DataRefType::WRITEX | DataRefType::INDX); }
const RefType& RefType::WRITE_IND = WRITE_IND_instance;

// Original singleton READ_WRITE_IND; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType READ_WRITE_IND_instance = DataRefType(106, "READ_WRITE_IND", DataRefType::READX | DataRefType::WRITEX | DataRefType::INDX); }
const RefType& RefType::READ_WRITE_IND = READ_WRITE_IND_instance;

// Original singleton EXTERNAL_REF; preserve its serialized ID and complete Java initializer.
namespace { const DataRefType EXTERNAL_REF_instance = DataRefType(113, "EXTERNAL", 0); }
const RefType& RefType::EXTERNAL_REF = EXTERNAL_REF_instance;

} // namespace ghidra::program::model::symbol
