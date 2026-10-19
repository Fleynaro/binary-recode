/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve source transaction identity used by analyzer persistent state.
// These are original abstract model contracts; concrete storage and behavioral
// dependencies remain explicit and cannot produce successful placeholder results.
export module analyzers_new.model:TransactionInfo;
import std;
export import :ModelTypes;


export namespace ghidra::framework::model {
/// Original transaction states; values preserve source declaration order.
enum class Status {
    /// Outer/nested work remains active.
    NOT_DONE,
    /// All work was committed.
    COMMITTED,
    /// Work was aborted.
    ABORTED,
    /// Work remains open but an abort already requires rollback.
    NOT_DONE_BUT_ABORTED
};
/// Preserve source transaction identity used by analyzer persistent state.
class TransactionInfo {
public:
    /// Destroy a concrete TransactionInfo through its source interface.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/TransactionInfo.java
    virtual ~TransactionInfo() = default;
    /// Read active outer transaction ID. @return Source identity, stable across nested subtransactions.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/TransactionInfo.java
    virtual std::int64_t getID() const = 0;
    /// Read source outer transaction description. @return Description text.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/TransactionInfo.java
    virtual std::string getDescription() const = 0;
    /// Read active nested transaction descriptions. @return Source-order strings.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/TransactionInfo.java
    virtual std::vector<std::string> getOpenSubTransactions() const = 0;
    /// Read source transaction lifecycle. @return Original status value.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/TransactionInfo.java
    virtual Status getStatus() const = 0;
    /// Test source commit completion. @return True when corresponding complete transaction committed.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/TransactionInfo.java
    virtual bool hasCommittedDBTransaction() const = 0;
};
}

