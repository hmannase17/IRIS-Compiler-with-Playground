#pragma once
#include<bits/stdc++.h>
#include<iostream>

#include "tokens.hpp"
#include "abstract.hpp"
#include "error.hpp"
#include "symbol.hpp"
#include "builtIn.hpp"

struct frameLayout{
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
        emit(".intel_syntax noprefix");  // tells assembler we are using intel notation
        emit(".text");
        for(auto& function: program.functions) generateFunction(function);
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
        static const char* intRegisters[] = {"ecx", "edx", "r8d", "r9d"};
        static const char* charRegisters[] = {"cl", "dl", "r8b", "r9b"};

        const Token& name = parameter.name;
        TokenType type = parameter.type.type;
        int offset = currentFrame->variableOffset.at(&name);
        std::string width = (type == TokenType::CH) ? "BYTE PTR " : "DWORD PTR ";
        std::string slot = width + "[rbp" + std::to_string(offset) + "]";

        if(index >= 4){ // After push rbp, the fifth Windows x64 argument is at rbp + 48.
            std::string reg = (type == TokenType::CH) ? "al" : "eax";
            emit("mov " + reg + ", " + width + "[rbp+" + std::to_string(16 + index * 8) + "]");
            emit("mov " + slot + ", " + reg);
        }
        else if(type == TokenType::FLT) emit("movss " + slot + ", xmm" + std::to_string(index));
        else emit("mov " + slot + ", " + (type == TokenType::CH ? charRegisters[index] : intRegisters[index]));

        // update the symbol table as well
        st.declareVariable(name.value.value(), type, name.line, offset);
    }

    void generateBlock(const Block& block){
        for(auto& stmt : block.statements) generateStatement(*stmt);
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

    void generateAssignment(const Assignment& ass){}
    void generateExpressionStatement(const ExpressionStatement& expStmt){}
    void generateIf(const IfStatement& ifStmt){}
    void generateWhile(const WhileStatement& whileStmt){}
    void generateFor(const ForStatement& forStmt){}
    void generateFrom(const FromStatement& fromStmt){}
    void generateUpdate(const UpdateStatement& updateStmt){}
    void generateLoopControl(const LoopControlStatement& loopControlStmt){}

    void generateExpression(const Expression& exp){
        // handle callexpression
        
        // handle literal
        // handle variable
        // handle arithmetic
        // handle logical
        // handle not
        //handle comparision
        throw CompileError("Expression generation is not implemented yet", exp.token.line);
    }
    void generateCallExpression(const CallExpression& call){}

};