module recode.decompiler;
import std;
import recode.decompiler.block_switch;
// Port provenance: mechanically copied from Ghidra/Features/Decompiler/src/decompile/cpp/printc.cc.
// The implementation is preserved from the original native decompiler source.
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

namespace ghidra {

/// Given a \e switch block and an index indicating a particular \e case block,
/// look up all the labels associated with that \e case and emit them
/// using formal labels with the \b case keyword and a ':' terminator.
/// \param casenum is the given index of the \e case block
/// \param switchbl is the root block of the switch
void PrintC::emitSwitchCase(int4 casenum, const BlockSwitch* switchbl)

{
    int4 i, num;
    uintb val;
    const Datatype* ct;
    const PcodeOp* op;

    ct = switchbl->getSwitchType();
    op = switchbl->getCaseBlock(casenum)->firstOp();

    if (switchbl->isDefaultCase(casenum)) {
        val = switchbl->getLabel(casenum, 0);
        emit->tagLine();
        emit->tagCaseLabel(KEYWORD_DEFAULT, EmitMarkup::keyword_color, op, val);
        emit->print(COLON);
    } else {
        num = switchbl->getNumLabels(casenum);
        uint4 displayFormat = switchbl->getDisplayFormat();
        if (displayFormat == 0)
            displayFormat = ct->getDisplayFormat();
        for (i = 0; i < num; ++i) {
            val = switchbl->getLabel(casenum, i);
            emit->tagLine();
            emit->print(KEYWORD_CASE, EmitMarkup::keyword_color);
            emit->spaces(1);
            pushConstant(val, ct, casetoken, (Varnode*)0, op, displayFormat);
            recurse();
            emit->print(COLON);
        }
    }
}

/// Emits the switch graph and cases using BlockSwitch dispatch metadata.

void PrintC::emitBlockSwitch(const BlockSwitch* bl)

{
    FlowBlock* bl2;

    pushMod();
    unsetMod(no_branch | only_branch);
    pushMod();
    setMod(no_branch);
    bl->getSwitchBlock()->emit(this);
    popMod();
    emit->tagLine();
    pushMod();
    setMod(only_branch | comma_separate);
    bl->getSwitchBlock()->emit(this);
    popMod();
    emit->openBrace(OPEN_CURLY, option_brace_switch);

    for (int4 i = 0; i < bl->getNumCaseBlocks(); ++i) {
        emitSwitchCase(i, bl);
        int4 id = emit->startIndent();
        if (bl->getGotoType(i) != 0) {
            emit->tagLine();
            emitGotoStatement(bl->getBlock(0), bl->getCaseBlock(i), bl->getGotoType(i));
        } else {
            bl2 = bl->getCaseBlock(i);
            int4 id2 = emit->beginBlock(bl2);
            bl2->emit(this);
            if (bl->isExit(i) && (i != bl->getNumCaseBlocks() - 1)) { // Blocks that formally exit the switch
                emit->tagLine();
                emitGotoStatement(bl2, (const FlowBlock*)0,
                                  FlowBlock::f_break_goto); // need an explicit break statement
            }
            emit->endBlock(id2);
        }
        emit->stopIndent(id);
    }
    emit->tagLine();
    emit->print(CLOSE_CURLY);
    popMod();
}

} // End namespace ghidra
