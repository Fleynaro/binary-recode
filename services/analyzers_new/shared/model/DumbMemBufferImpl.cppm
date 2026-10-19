/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve the original small-cache MemoryBufferImpl subtype used
// by pointer-value decoding; all cache/failure semantics remain in its source parent.
export module analyzers_new.model:DumbMemBufferImpl;
export import :MemoryBufferImpl;

export namespace ghidra::program::model::mem {
/// Original sixteen-byte buffered memory view; borrows Program memory.
class DumbMemBufferImpl : public MemoryBufferImpl {
    /// Source cache size chosen specifically for small pointer/value reads.
    static constexpr int BUF_SIZE = 16;
public:
    /// Create the original compact memory view. @param mem Borrowed Program memory. @param addr Retained starting address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/DumbMemBufferImpl.java
    DumbMemBufferImpl(Memory& mem, address::AddressPtr addr) : MemoryBufferImpl(mem, std::move(addr), BUF_SIZE) {}
};
}
