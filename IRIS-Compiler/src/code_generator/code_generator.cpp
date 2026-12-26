#pragma once
#include<bits/stdc++.h>
#include<iostream>

#include "../headers/tokens.hpp"
#include "../headers/abstract.hpp"
#include "../headers/error.hpp"
#include "../headers/symbol.hpp"
#include "../headers/builtIn.hpp"

struct frameLayout{
public:
    int frameSize = 0;
    std::string entryLabel;

    std::unordered_map<const Token*, int> variableOffset;
    // The key is the address of the declaration's name token -> so it will be unique
    // The variable name alone can not be the key as it can be shadowed

    void allot(const Token& token, TokenType type){
        if(variableOffset.find(&token) != end(variableOffset)) throw CompileError("Frame slot already allocated for this declaration", token.line);

        int size, alignment;

        switch(type){
            case TokenType::INT:
            case TokenType::FLT:
                size = 4;
                alignment = 4;
                break;

            case TokenType::CH:
                size = 1;
                alignment = 1;
                break;

            default: throw CompileError("Unsupported type for a frame slot", token.line);
        }
        // Increase frame size and add padding if required
        int rem = frameSize % alignment;
        if(rem != 0) frameSize += alignment - rem;

        frameSize += size;
        variableOffset[&token] = -frameSize;   // negative because of the stack notation
    }
};

class CodeGenerator {
    std::ostream& output;
    SymbolTable& st;   // we will update this
    
    std::unordered_map<std::string, frameLayout> functionFrameLayout;

    struct LoopTargets{ std::string skip, getout; };
    std::vector<LoopTargets> activeLoops;
    std::map<std::string, std::string> stringLabels;
    
    int labelCount = 0;
    const frameLayout* currentFrame = nullptr;
    std::string currentExitLabel;  // tells where to return, make sure to create a local copy

    std::string makeEntryLabel(const std::string& prefix){
        return "Label_" + prefix + "_" + std::to_string(labelCount++);
    }

    std::string makeExitLabel(const std::string& prefix){
        return "Label_exit_" + prefix + "_" + std::to_string(labelCount++);
    }

    void emit(const std::string& code){
        output << code << '\n';
    }

public:
    CodeGenerator(std::ostream& output, SymbolTable& st) : output(output), st(st) {}

    void mapFrameLayout(const Program& program){
        for(auto& function: program.functions){
            frameLayout frame;
            frame.entryLabel = makeEntryLabel(function.name.value.value());

            // First parameters
            for(auto& parameter: function.parameters) frame.allot(parameter.name, parameter.type.type);
            mapBlock(function.body, frame);

            functionFrameLayout[function.name.value.value()] = std::move(frame);
        }
    }

    void mapBlock(const Block& block, frameLayout& frame){
        for(const auto& stmt : block.statements) mapStatement(*stmt, frame);
    }

    void mapStatement(const Statement& stmt, frameLayout& frame){
        if(auto dec = dynamic_cast<const Declaration*>(&stmt)) frame.allot(dec->target, dec->type.type);

        else if(auto ifStmt = dynamic_cast<const IfStatement*>(&stmt)){
            for(const auto& branch : ifStmt->branches) mapBlock(branch.body, frame);
            if(ifStmt->elseBody) mapBlock(*ifStmt->elseBody, frame);
        }

        else if(auto whileStmt = dynamic_cast<const WhileStatement*>(&stmt)) mapBlock(whileStmt->body, frame);

        else if(auto forStmt = dynamic_cast<const ForStatement*>(&stmt)){
            if(forStmt->initializer) mapStatement(*forStmt->initializer, frame);
            mapBlock(forStmt->body, frame);
        }
        
        else if(auto fromStmt = dynamic_cast<const FromStatement*>(&stmt)){
            if(fromStmt->initializer) mapStatement(*fromStmt->initializer, frame);
            mapBlock(fromStmt->body, frame);
        }
        // Assignments, returns and updates introduce no local variables.
    }

    void generateProgram(const Program& program){
        stringLabels.clear();
        emit(".intel_syntax noprefix");  // tells assembler we are using intel notation
        emit(".text");
        for(auto& function: program.functions) generateFunction(function);

        if(!stringLabels.empty()) emit(".section .rdata,\"dr\"");
        for(const auto& [value, label] : stringLabels){
            emit(label + ':');
            for(unsigned char byte : value) emit(".byte " + std::to_string(byte));
            emit(".byte 0");  // terminate the string for the runtime
        }
    }

    void generateFunction(const Function& function){
        const auto& name = function.name.value.value();
        currentFrame = &functionFrameLayout.at(name);

        currentExitLabel = makeExitLabel(name);

        if(name == "start"){  // start is our main function
            emit(".globl main");
            emit("main:");
        }

        emit(currentFrame->entryLabel + ':');

        // Emit frame setup
        emit("push rbp");  // saves callaer's frame pointer
        emit("mov rbp, rsp");  // use current stack pos as this call's reference for another nested block or call

        int sz = (currentFrame->frameSize + 15) / 16 * 16;  // with padding, considered
        if(sz) emit("sub rsp, " + std::to_string(sz));   // reserves 16 bytes below 

        int scope = st.enterScope();
        try {
            for(std::size_t i = 0; i<function.parameters.size(); i++) bindParameter(function.parameters[i], i);
            generateBlock(function.body);
        }
        catch(...){
            st.leaveScope(scope);
            throw;
        }
        st.leaveScope(scope);

        emit(currentExitLabel + ':');

        emit("leave");  // matching frame cleanup
        emit("ret");  // return from the routine
    }

    // Most confusing function till yet, need to know the rules and registers for each type 
    // adds the argument of the function in their respective places
    void bindParameter(const Parameter& parameter, std::size_t index){
        // Windows x64 uses the argument position (index 0-3) to pick the register.
        // A ch uses the low byte of the same register that an int would use.
        static const char* intRegisters[] = {"ecx", "edx", "r8d", "r9d"};
        static const char* charRegisters[] = {"cl", "dl", "r8b", "r9b"};

        const Token& name = parameter.name;
        TokenType type = parameter.type.type;
        // Frame assigned this parameter a local slot, for example DWORD PTR [rbp-4].
        int offset = currentFrame->variableOffset.at(&name);  // the assigned destination (offset from the base pointer)
        std::string width = (type == TokenType::CH) ? "BYTE PTR " : "DWORD PTR ";
        std::string slot = width + "[rbp" + std::to_string(offset) + "]";

        if(index >= 4){ // After push rbp, the fifth Windows x64 argument is at rbp + 48.
            // Saved rbp, the return address and 32 bytes of shadow space account for those 48 bytes.
            // Each further stack argument starts 8 bytes later. Copy through a register
            // because mov cannot copy directly between two memory slots. For flt, eax copies the bits.
            std::string reg = (type == TokenType::CH) ? "al" : "eax";
            emit("mov " + reg + ", " + width + "[rbp+" + std::to_string(16 + index*8) + "]");
            emit("mov " + slot + ", " + reg);
        }
        // In the first four positions a flt arrives in the matching XMM register (e.g. xmm1 at index 1).
        else if(type == TokenType::FLT) emit("movss " + slot + ", xmm" + std::to_string(index));
        else emit("mov " + slot + ", " + (type == TokenType::CH ? charRegisters[index] : intRegisters[index]));

        // Record the name and offset now so later uses of the parameter load from this slot.
        st.declareVariable(name.value.value(), type, name.line, offset);
    }

    void generateBlock(const Block& block){
        for(auto& stmt : block.statements) generateStatement(*stmt);
    }

    void generateScopedBlock(const Block& block){
        int scope = st.enterScope();
        try {
            generateBlock(block);
        }
        catch(...){
            st.leaveScope(scope);
            throw;
        }
        st.leaveScope(scope);
    }

    void generateStatement(const Statement& stmt){
        if(auto ret = dynamic_cast<const ReturnStatement*>(&stmt)) generateReturn(*ret);
        else if(auto dec = dynamic_cast<const Declaration*>(&stmt)) generateDeclaration(*dec);
        else if(auto ass = dynamic_cast<const Assignment*>(&stmt)) generateAssignment(*ass);
        else if(auto expStmt = dynamic_cast<const ExpressionStatement*>(&stmt)) generateExpressionStatement(*expStmt);
        else if(auto ifStmt = dynamic_cast<const IfStatement*>(&stmt)) generateIf(*ifStmt);
        else if(auto whileStmt = dynamic_cast<const WhileStatement*>(&stmt)) generateWhile(*whileStmt);
        else if(auto forStmt = dynamic_cast<const ForStatement*>(&stmt)) generateFor(*forStmt);
        else if(auto fromStmt = dynamic_cast<const FromStatement*>(&stmt)) generateFrom(*fromStmt);
        else if(auto update = dynamic_cast<const UpdateStatement*>(&stmt)) generateUpdate(*update);
        else if(auto control = dynamic_cast<const LoopControlStatement*>(&stmt)) generateLoopControl(*control);
        else throw CompileError("Unsupported statement", -1);
    }

    void generateReturn(const ReturnStatement& ret){
        if(ret.value) generateExpression(*ret.value);
        emit("jmp " + currentExitLabel);
    }
    
    void generateDeclaration(const Declaration& dec){
        const Token& target = dec.target;
        const TokenType type = dec.type.type;
        const int offset = currentFrame->variableOffset.at(&target);
        const std::string slot = "[rbp" + std::to_string(offset) + "]";

        if(dec.initializer) generateExpression(*dec.initializer);

        switch(type){
            case TokenType::INT:
                emit("mov DWORD PTR " + slot + (dec.initializer ? ", eax" : ", 0"));
                break;

            case TokenType::CH:
                emit("mov BYTE PTR " + slot + (dec.initializer ? ", al" : ", 0"));
                break;

            case TokenType::FLT:
                if(dec.initializer) emit("movss DWORD PTR " + slot + ", xmm0");
                else emit("mov DWORD PTR " + slot + ", 0");  // 0.0f has all zero bits
                break;

            default: throw CompileError("Unsupported type for a declaration", target.line);
        }
        // update the symbol table as well
        st.declareVariable(target.value.value(), type, target.line, offset);
    }

    void generateAssignment(const Assignment& ass){
        const auto& name = ass.target.value.value();
        const auto* var = st.findVariable(name);

        if(!var) throw CompileError("Undeclared variable: " + name, ass.target.line);
        if(!var->offset) throw CompileError("Missing stack slot for " + name, ass.target.line);

        const std::string slot = "[rbp" + std::to_string(var->offset.value()) + "]";
        generateExpression(*ass.value);

        if(var->type == TokenType::FLT){
            // xmm0 holds the right-hand side. For a compound assignment, xmm1 holds the old value.
            if(ass.op == TokenType::ASSIGN_OPERATOR){
                emit("movss DWORD PTR " + slot + ", xmm0");
                return;
            }

            emit("movss xmm1, DWORD PTR " + slot);
            switch(ass.op){
                case TokenType::ADD_ASSIGN_OPERATOR: emit("addss xmm1, xmm0"); break;
                case TokenType::SUB_ASSIGN_OPERATOR: emit("subss xmm1, xmm0"); break;
                case TokenType::MUL_ASSIGN_OPERATOR: emit("mulss xmm1, xmm0"); break;
                case TokenType::DIV_ASSIGN_OPERATOR: emit("divss xmm1, xmm0"); break;
                default: throw CompileError("Unsupported assignment operator", ass.target.line);
            }
            emit("movss DWORD PTR " + slot + ", xmm1");
            return;
        }

        if(var->type != TokenType::INT && var->type != TokenType::CH) throw CompileError("Unsupported assignment type", ass.target.line);

        const bool isChar = var->type == TokenType::CH;
        const std::string dest = (isChar ? "BYTE PTR " : "DWORD PTR ") + slot;
        const std::string reg = isChar ? "al" : "eax";

        switch(ass.op){
            case TokenType::ASSIGN_OPERATOR:
                emit("mov " + dest + ", " + reg);
                break;

            case TokenType::ADD_ASSIGN_OPERATOR:
                emit("add " + dest + ", " + reg);
                break;

            case TokenType::SUB_ASSIGN_OPERATOR:
                emit("sub " + dest + ", " + reg);
                break;

            case TokenType::MUL_ASSIGN_OPERATOR:
            case TokenType::DIV_ASSIGN_OPERATOR:
                // Save the RHS in ecx, then load the old value into eax.
                emit(isChar ? "movzx ecx, al" : "mov ecx, eax");
                emit((isChar ? "movzx eax, " : "mov eax, ") + dest);

                if(ass.op == TokenType::MUL_ASSIGN_OPERATOR) emit("imul eax, ecx");
                else {
                    emit("cdq");
                    emit("idiv ecx");
                }

                emit("mov " + dest + ", " + reg);
                break;

            default: throw CompileError("Unsupported assignment operator", ass.target.line);
        }
    }

    void generateExpressionStatement(const ExpressionStatement& expStmt){
        generateExpression(*expStmt.value);
    }
    
    void generateIf(const IfStatement& ifStmt){
        const std::string done = makeExitLabel("if");

        // Each branch has its own scope so its local variables stay inside it
        for(const auto& branch : ifStmt.branches){
            const std::string next = makeEntryLabel("next_branch");

            generateExpression(*branch.condition);
            emit("test eax, eax");
            emit("jz " + next);           // false: try the next branch

            generateScopedBlock(branch.body);
            emit("jmp " + done);          // true: skip all remaining branches
            emit(next + ':');
        }
        
        if(ifStmt.elseBody) generateScopedBlock(*ifStmt.elseBody);
        emit(done + ':');
    }
    
    void generateWhile(const WhileStatement& whileStmt){
        const std::string done = makeExitLabel("while");
        const std::string test = makeEntryLabel("while");
        
        emit(test + ':');

        generateExpression(*whileStmt.condition);
        emit("test eax, eax");
        emit("jz " + done);           // false: break ahead
    
        generateLoopBody(whileStmt.body, test, done);
        emit("jmp " + test);          // repeat
        
        emit(done + ':');
    }

    void generateFor(const ForStatement& forStmt){
        const auto test = makeEntryLabel("for");
        const auto update = makeEntryLabel("for_update");
        const auto done = makeExitLabel("for");

        int scope = st.enterScope();
        try {
            generateStatement(*forStmt.initializer);
            emit(test + ':');
            generateExpression(*forStmt.condition);
            emit("test eax, eax");
            emit("jz " + done);

            generateLoopBody(forStmt.body, update, done);
            emit(update + ':');  // skip still runs the update
            generateStatement(*forStmt.update);
            emit("jmp " + test);
            emit(done + ':');
        }
        catch(...){
            st.leaveScope(scope);
            throw;
        }
        st.leaveScope(scope);
    }

    void generateFrom(const FromStatement& fromStmt){
        const auto test = makeEntryLabel("from");
        const auto descending = makeEntryLabel("from_descending");
        const auto body = makeEntryLabel("from_body");
        const auto update = makeEntryLabel("from_step");
        const auto done = makeExitLabel("from");

        int scope = st.enterScope();
        try {
            generateDeclaration(*fromStmt.initializer);
            int offset = currentFrame->variableOffset.at(&fromStmt.initializer->target);
            const std::string index = "DWORD PTR [rbp" + std::to_string(offset) + "]";

            // Keep the inclusive bound and signed step for the lifetime of this loop.
            emit("sub rsp, 16");
            generateExpression(*fromStmt.end);
            emit("mov DWORD PTR [rsp], eax");
            generateExpression(*fromStmt.step);
            emit("mov DWORD PTR [rsp+4], eax");

            emit(test + ':');
            emit("mov eax, " + index);
            emit("cmp DWORD PTR [rsp+4], 0");
            emit("je " + done);  // zero step runs zero iterations
            emit("jl " + descending);
            emit("cmp eax, DWORD PTR [rsp]");
            emit("jg " + done);
            emit("jmp " + body);
            emit(descending + ':');
            emit("cmp eax, DWORD PTR [rsp]");
            emit("jl " + done);

            emit(body + ':');
            generateLoopBody(fromStmt.body, update, done);
            emit(update + ':');
            emit("mov eax, DWORD PTR [rsp+4]");
            emit("add " + index + ", eax");
            emit("jno " + test);  // stop if the next index would wrap around
            emit(done + ':');
            emit("add rsp, 16");
        }
        catch(...){
            st.leaveScope(scope);
            throw;
        }
        st.leaveScope(scope);
    }

    void generateUpdate(const UpdateStatement& updateStmt){
        const auto& name = updateStmt.target.value.value();
        const auto* var = st.findVariable(name);
        if(!var || !var->offset) throw CompileError("Missing stack slot for " + name, updateStmt.target.line);
        const auto slot = "DWORD PTR [rbp" + std::to_string(var->offset.value()) + "]";
        bool increment = updateStmt.op.type == TokenType::INCREMENT_OPERATOR;

        if(var->type == TokenType::INT){
            emit(std::string(increment ? "inc " : "dec ") + slot);
        }
        else if(var->type == TokenType::FLT){
            emit("mov eax, 1");
            emit("cvtsi2ss xmm1, eax");  // convert integer 1 to float 1.0
            emit("movss xmm0, " + slot);
            emit(increment ? "addss xmm0, xmm1" : "subss xmm0, xmm1");
            emit("movss " + slot + ", xmm0");
        }
        else throw CompileError("Update requires INT or FLT", updateStmt.target.line);
    }

    void generateLoopBody(const Block& body, const std::string& skip, const std::string& getout){
        activeLoops.push_back({skip, getout}); // use this to track where to jump in case of skip and getout
        try {
            generateScopedBlock(body);
        }
        catch(...){
            activeLoops.pop_back();
            throw;
        }
        activeLoops.pop_back();
    }

    void generateLoopControl(const LoopControlStatement& stmt){
        if(activeLoops.empty()) throw CompileError("Loop control outside a loop", stmt.token.line);
        const auto& loop = activeLoops.back();
        if(stmt.token.type == TokenType::SKIP) emit("jmp " + loop.skip);
        else if(stmt.token.type == TokenType::GETOUT) emit("jmp " + loop.getout);
        else throw CompileError("Unknown loop control statement", stmt.token.line);
    }

    void generateExpression(const Expression& exp){
        // handle callexpression
        if(auto call = dynamic_cast<const CallExpression*>(&exp)){
            generateCallExpression(*call);
            return;
        }

        // handle literal
        if(exp.token.type == TokenType::INT_LIT){
            const auto value = std::stoi(exp.token.value.value(), nullptr, 10);
            emit("mov eax, " + std::to_string(value));
            return;
        }
        else if(exp.token.type == TokenType::FLOAT_LIT){
            // Parse the source text (e.g. "1.5") during compilation.
            const float value = std::stof(exp.token.value.value());
            std::uint32_t bits;
            static_assert(sizeof(bits) == sizeof(value));
            // Preserve the float's exact bits: 1.5f is 0x3FC00000. An integer cast would give 1.
            std::memcpy(&bits, &value, sizeof(bits));
            emit("mov eax, " + std::to_string(bits));
            emit("movd xmm0, eax");  // At runtime, movd copies the 32 bits from eax into xmm0 unchanged.
            return;
        }
        else if(exp.token.type == TokenType::STRING_LIT){
            emit("lea rax, [rip+" + stringLabel(exp.token.value.value()) + "]");  // result is the address of the first byte
            return;
        }
        else if(exp.token.type == TokenType::CHAR_LIT){
            const auto value = static_cast<unsigned char>(exp.token.value.value().at(0));
            emit("mov eax, " + std::to_string(value));
            return;
        }
        
        // handle variable
        if(exp.token.type == TokenType::VARIABLE){
            // find the value in the symbol table and based on type use different structures
            const auto& name = exp.token.value.value();
            const auto* var = st.findVariable(name);
            if(!var || !var->offset) throw CompileError("Missing stack slot for " + name, exp.token.line);
            
            const std::string slot = "[rbp" + std::to_string(var->offset.value()) + "]";

            if(var->type == TokenType::INT)      emit("mov eax, DWORD PTR " + slot);
            else if(var->type == TokenType::FLT) emit("movss xmm0, DWORD PTR " + slot);
            else if(var->type == TokenType::CH)  emit("movzx eax, BYTE PTR " + slot);
            else throw CompileError("Unsupported variable type", exp.token.line);
            return;
        }

        // handle operations, like semanticAnalyzer
        const TokenType op = exp.token.type;

        if(op == TokenType::NOT_OPERATOR){    // NOT has only a right operand.
            generateExpression(*exp.right);
            emit("test eax, eax");
            emit("sete al");           // 1 if the operand was zero
            emit("movzx eax, al");     // result is exactly 0 or 1
            return;
        }

        // AND, OR and NAND can skip the right operand at runtime, early exit
        if(op == TokenType::AND_OPERATOR || op == TokenType::OR_OPERATOR || op == TokenType::NAND_OPERATOR){
            const auto done = makeExitLabel("logical");

            generateExpression(*exp.left);

            emit("test eax, eax");  // turns integer to 0 or 1
            emit("setne al");
            emit("movzx eax, al");
            emit("test eax, eax");

            if(op == TokenType::OR_OPERATOR) emit("jnz " + done);  // true OR anything, early exit
            else emit("jz " + done);                               // false AND anything

            generateExpression(*exp.right);

            emit("test eax, eax");
            emit("setne al");
            emit("movzx eax, al");

            emit(done + ':');
            if(op == TokenType::NAND_OPERATOR) emit("xor eax, 1");  // invert AND
            return;
        }

        const bool comparison = BinaryOperator::matchesComparison(op);
        if(BinaryOperator::matches(op) || comparison || op == TokenType::XOR_OPERATOR){
            const bool isFloat = exp.left->resultType.value() == TokenType::FLT;

            // Save the left result before the right expression overwrites eax or xmm0.
            generateExpression(*exp.left);
            emit("sub rsp, 16");

            if(isFloat) emit("movss DWORD PTR [rsp], xmm0");
            else emit("mov DWORD PTR [rsp], eax");

            generateExpression(*exp.right);

            // Restore operand order: left in eax/xmm0, right in ecx/xmm1.
            if(isFloat){
                emit("movaps xmm1, xmm0");
                emit("movss xmm0, DWORD PTR [rsp]");
            }
            else {
                emit("mov ecx, eax");
                emit("mov eax, DWORD PTR [rsp]");
            }
            emit("add rsp, 16");

            if(op == TokenType::XOR_OPERATOR){
                emit("test eax, eax");
                emit("setne al");
                emit("test ecx, ecx");
                emit("setne cl");
                emit("xor al, cl");
                emit("movzx eax, al");
                return;
            }

            if(comparison){
                emit(isFloat ? "ucomiss xmm0, xmm1" : "cmp eax, ecx");

                if(op == TokenType::EQUALITY_OPERATOR)           emit("sete al");
                else if(op == TokenType::NOT_EQUAL_OPERATOR)     emit("setne al");
                else if(op == TokenType::SMALLER_OPERATOR)       emit(isFloat ? "setb al"  : "setl al");
                else if(op == TokenType::SMALLER_EQUAL_OPERATOR) emit(isFloat ? "setbe al" : "setle al");
                else if(op == TokenType::GREATER_OPERATOR)       emit(isFloat ? "seta al"  : "setg al");
                else                                             emit(isFloat ? "setae al" : "setge al");

                if(isFloat){
                    if(op == TokenType::NOT_EQUAL_OPERATOR){
                        emit("setp dl");
                        emit("or al, dl");
                    }
                    else {
                        emit("setnp dl");
                        emit("and al, dl");
                    }
                }
                emit("movzx eax, al");
                return;
            }

            if(op == TokenType::ADD_OPERATOR)      emit(isFloat ? "addss xmm0, xmm1" : "add eax, ecx");
            else if(op == TokenType::SUB_OPERATOR) emit(isFloat ? "subss xmm0, xmm1" : "sub eax, ecx");
            else if(op == TokenType::MUL_OPERATOR) emit(isFloat ? "mulss xmm0, xmm1" : "imul eax, ecx");
            else if(isFloat)                       emit("divss xmm0, xmm1");
            else {
                emit("cdq");       // sign-extend the left operand into edx:eax
                emit("idiv ecx");  // signed quotient goes into eax
            }
            return;
        }        
        throw CompileError("Unsupported expression in code generation: " + std::string(tokenTypeName(exp.token.type)), exp.token.line);
    }

    const std::string& stringLabel(const std::string& value){
        auto [it, inserted] = stringLabels.try_emplace(value);
        if(inserted) it->second = makeEntryLabel("string");
        return it->second;
    }

    void generateBuiltinCall(const CallExpression& call){
        const auto& name = call.token.value.value();
        if(name == "get"){
            const auto type = call.resultType.value();
            const char* format = "%d";
            if(type == TokenType::FLT) format = "%f";
            if(type == TokenType::CH) format = " %c";  // skip whitespace left by the previous input
            // Reserve shadow space and a zero-initialized destination for scanf.
            emit("sub rsp, 48");
            emit("mov DWORD PTR [rsp+32], 0");
            emit("lea rdx, [rsp+32]");
            emit("lea rcx, [rip+" + stringLabel(format) + "]");
            emit("call scanf");
            if(type == TokenType::FLT) emit("movss xmm0, DWORD PTR [rsp+32]");
            else if(type == TokenType::CH) emit("movzx eax, BYTE PTR [rsp+32]");
            else emit("mov eax, DWORD PTR [rsp+32]");
            emit("add rsp, 48");
            return;
        }

        TokenType type = call.arguments.at(0)->resultType.value();
        generateExpression(*call.arguments[0]);
        if(name == "print"){
            std::string format;
            switch(type){
                case TokenType::INT:    format = "%d\n"; emit("mov edx, eax"); break;
                case TokenType::CH:     format = "%c\n"; emit("movzx edx, al"); break;
                case TokenType::STRING: format = "%s\n"; emit("mov rdx, rax"); break;
                case TokenType::FLT:
                    format = "%g\n";
                    // Windows x64 variadic calls pass the promoted double in both registers.
                    emit("cvtss2sd xmm1, xmm0");
                    emit("movq rdx, xmm1");
                    break;
                default: throw CompileError("Unsupported type for print", call.token.line);
            }
            emit("lea rcx, [rip+" + stringLabel(format) + "]");
            emit("sub rsp, 32");
            emit("call printf");
            emit("add rsp, 32");
            return;
        }

        if(name != "min" && name != "max") throw CompileError("Unknown built-in " + name, call.token.line);
        // Preserve the first argument while evaluating the second.
        const bool isFloat = type == TokenType::FLT;
        emit("sub rsp, 16");
        emit(isFloat ? "movss DWORD PTR [rsp], xmm0" : "mov DWORD PTR [rsp], eax");
        generateExpression(*call.arguments[1]);
        if(isFloat){
            emit("movaps xmm1, xmm0");
            emit("movss xmm0, DWORD PTR [rsp]");
            emit(name == "min" ? "minss xmm0, xmm1" : "maxss xmm0, xmm1");
        } else {
            emit("mov ecx, DWORD PTR [rsp]");
            emit("cmp eax, ecx");
            emit(name == "min" ? "cmovg eax, ecx" : "cmovl eax, ecx");
        }
        emit("add rsp, 16");
    }

    void generateCallExpression(const CallExpression& call){
        // push all the arguments, first 4 uses the registers and from 5th stay on the stack
        const auto& name = call.token.value.value();
        if(builtInFunction.find(name) != builtInFunction.end()){
            generateBuiltinCall(call);
            return;
        }
        const auto* func = st.findFunction(name);  // check in symbol table
        if(!func) throw CompileError("Expected a user-defined function: " + name, call.token.line);

        const auto& parameters = func->ptr->parameters;
        static const char* registers[] = {"ecx", "edx", "r8d", "r9d"};

         // Reserve at least 32 bytes of shadow space and keep rsp 16-byte aligned.
        std::size_t slots = std::max<std::size_t>(4, call.arguments.size());
        std::size_t bytes = (slots*8 + 15) / 16*16;
        emit("sub rsp, " + std::to_string(bytes));  // reserves the requires bits

        // Save each result before evaluating the next argument, which may itself be a call.
        for(std::size_t i = 0; i<call.arguments.size(); i++){
            generateExpression(*call.arguments[i]);
            std::string slot = "[rsp+" + std::to_string(i*8) + "]";

            if(parameters[i].type.type == TokenType::FLT) emit("movss DWORD PTR " + slot + ", xmm0");
            else emit("mov DWORD PTR " + slot + ", eax");
        }

        // Load the first four positions into registers. Later arguments stay in their slots.
        for(std::size_t i = 0; i<std::min<std::size_t>(4, parameters.size()); i++){
            std::string slot = "[rsp+" + std::to_string(i * 8) + "]";

            if(parameters[i].type.type == TokenType::FLT) emit("movss xmm" + std::to_string(i) + ", DWORD PTR " + slot);
            else emit("mov " + std::string(registers[i]) + ", DWORD PTR " + slot);
        }

        emit("call " + functionFrameLayout.at(name).entryLabel);
        emit("add rsp, " + std::to_string(bytes));
    }
};