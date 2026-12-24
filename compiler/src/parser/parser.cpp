#include<bits/stdc++.h>
#include<optional>

#include "../headers/tokens.hpp"
#include "../headers/error.hpp"
#include "../headers/abstract.hpp"

class Parser {
private:
    const std::vector<Token>& tokens;
    std::size_t cursor = 0;

    inline const Token& consume(TokenType expected){  // matches and consume and move the cursor ahead
        const auto next = peek();

        if(!next) 
            throw CompileError("Expected " + tokenTypeName(expected) + " before end of input", getLine());

        if(*next != expected)
            throw CompileError("Expected " + tokenTypeName(expected) + ", found " + tokenTypeName(*next), getLine());

        return tokens[cursor++];  // move ahead
    }

    inline std::optional<TokenType> peek(std::size_t ahead = 0) const{  // look for ahead input
        if(cursor +ahead >= tokens.size()) return std::nullopt;
        return tokens[cursor+ahead].type;
    }

public:
    Parser(const std::vector<Token>& tokens) : tokens(tokens) {} 

    int getLine() const {
        if(cursor < tokens.size()) return tokens[cursor].line;
        return tokens.empty() ? 1 : tokens.back().line;
    }

    // unique_ptr -> automatically deletes that object when its owner is destroyed
    // We are gonna use move() to transfer ownership, we can use a normal pointers thing but it will be too messy to delete the tree after that
    
    std::unique_ptr<Expression> parseUnit(){   // Unit can be a literal, variable or a funtion call
        const auto next = peek();
        
        if(next == TokenType::LEFT_OPEN) return parseBracket();
        if(next == TokenType::VARIABLE && peek(1) == TokenType::LEFT_OPEN) return parseCall();
        
        if(next && (*next == TokenType::VARIABLE || Literal::matches(*next))){
            const Token& t = consume(*next);
            auto exp = std::make_unique<Expression> (t);
            return exp;
        }

        throw CompileError("Expected a variable, literal, call, or opening parenthesis", getLine());
    }
    
    std::unique_ptr<Expression> parseBracket(){
        consume(TokenType::LEFT_OPEN);
        auto exp = parseExpression();
        consume(TokenType::RIGHT_OPEN);
        return exp;
    }
    
    std::unique_ptr<Expression> parseProduct(){
        auto left = parseUnit();    // first unit
        
        while(const auto next = peek()){
            if(!BinaryOperator::matchesProduct(*next)) break;
            
            const Token& op = consume(*next);
            auto node = std::make_unique<Expression> (op);
            
            // node->left = left;   // this is wwrong, we need to transfer ownership of unique_ptr
            node->left = std::move(left);   
            auto right = parseUnit();
            node->right = std::move(right);
            
            left = std::move(node);
        }
        return left;
    }    
    
    std::unique_ptr<Expression> parseSum(){
        auto left = parseProduct();    // very important, we are treating them as a product to first prioritize them
        
        while(const auto next = peek()){
            if(!BinaryOperator::matchesSum(*next)) break;
            
            const Token& op = consume(*next);
            auto node = std::make_unique<Expression> (op);
            
            // node->left = left;   // this is wwrong, we need to transfer ownership of unique_ptr
            node->left = std::move(left);   
            auto right = parseProduct();
            node->right = std::move(right);
            
            left = std::move(node);
        }
        return left;
    }
    
    std::unique_ptr<Expression> parseComparison(){
        auto left = parseSum();  // crucial, Sum automatically handles the multiplication
        
        while(const auto next = peek()){
            if(!BinaryOperator::matchesComparison(*next)) break;
            
            const Token& op = consume(*next);
            auto node = std::make_unique<Expression> (op);
            
            node->left = std::move(left);   
            auto right = parseSum();
            node->right = std::move(right);
            
            left = std::move(node);
        }
        return left;
    }
    
    std::unique_ptr<Expression> parseLogicalNot(){
        if(peek() != TokenType::NOT_OPERATOR) return parseComparison();

        auto node = std::make_unique<Expression>(consume(TokenType::NOT_OPERATOR));
        node->right = parseLogicalNot();
        return node;
    }

    std::unique_ptr<Expression> parseLogicalAnd(){
        auto left = parseLogicalNot();

        while(const auto next = peek()){
            if(*next != TokenType::AND_OPERATOR && *next != TokenType::NAND_OPERATOR) break;

            auto node = std::make_unique<Expression>(consume(*next));
            node->left = std::move(left);
            node->right = parseLogicalNot();
            left = std::move(node);
        }

        return left;
    }

    std::unique_ptr<Expression> parseLogicalXor(){
        auto left = parseLogicalAnd();

        while(peek() == TokenType::XOR_OPERATOR){
            auto node = std::make_unique<Expression>(consume(TokenType::XOR_OPERATOR));
            node->left = std::move(left);
            node->right = parseLogicalAnd();
            left = std::move(node);
        }

        return left;
    }

    std::unique_ptr<Expression> parseLogicalOr(){
        auto left = parseLogicalXor();

        while(peek() == TokenType::OR_OPERATOR){
            auto node = std::make_unique<Expression>(consume(TokenType::OR_OPERATOR));
            node->left = std::move(left);
            node->right = parseLogicalXor();
            left = std::move(node);
        }

        return left;
    }

    std::unique_ptr<Expression> parseExpression(){
        return parseLogicalOr();   // Imagine building tree upward by adding blocks
        // comparision alone, builds for no comparision as well
    }

    std::unique_ptr<Expression> parseCall(){   // a function call can be an expression max(a, b) + 1;
        const auto next = consume(TokenType::VARIABLE);  // to read the name
        auto exp = std::make_unique<CallExpression>(next);

        consume(TokenType::LEFT_OPEN);

        if(peek() != TokenType::RIGHT_OPEN){  //  arguments
            exp->arguments.push_back(parseExpression());
            while(peek() == TokenType::COMMA){
                consume(TokenType::COMMA);
                exp->arguments.push_back(parseExpression());
            }
        }

        consume(TokenType::RIGHT_OPEN);
        return exp;
    }
    
    std::unique_ptr<Statement> parseReturnStatement(){
        Token token = consume(TokenType::RETURN);
        if(peek() == TokenType::SEMI) return std::make_unique<ReturnStatement>(token, nullptr);
        return std::make_unique<ReturnStatement>(token, parseExpression());
    }
    
    std::unique_ptr<Statement> parseUpdate(){  // i++ or i-- (only)
        const Token& target = consume(TokenType::VARIABLE);
        const auto next = peek();
        
        if(!next || !UnaryOperator::matchesPostfix(*next)) throw CompileError("Expected '++' or '--'", getLine());
        
        const Token& op = consume(*next);
        return std::make_unique<UpdateStatement>(target, op);
    }
    
    std::unique_ptr<Statement> parseAssignment(){
        const Token& target = consume(TokenType::VARIABLE);
        const auto next = peek();
        
        if(next != TokenType::ASSIGN_OPERATOR && next != TokenType::ADD_ASSIGN_OPERATOR &&
            next != TokenType::SUB_ASSIGN_OPERATOR && next != TokenType::MUL_ASSIGN_OPERATOR &&
            next != TokenType::DIV_ASSIGN_OPERATOR){
                throw CompileError("Expected an assignment operator", getLine());
            }
            
            const Token& op = consume(*next);
            auto assignment = std::make_unique<Assignment>(target, parseExpression());
            assignment->op = op.type;
            
            return assignment;
        }
        
    Token parseType(){  // data type, returns a token
        auto next = peek();
        if(next && Datatype::matches(*next)) return consume(*next);
    
        throw CompileError("Expected a data type", getLine());
    }
    
    std::unique_ptr<Declaration> parseDeclaration(){
        Token t = parseType();
        Token v = consume(TokenType::VARIABLE);

        auto dec = std::make_unique<Declaration> (t, v);

        if(peek() == TokenType::ASSIGN_OPERATOR){
            consume(*(peek()));
            dec->initializer = parseExpression();
        }

        return dec;
    }
    
    std::unique_ptr<Statement> parseFrom(){
        consume(TokenType::FROM);
        
        auto node = std::make_unique<FromStatement>(); 
        
        consume(TokenType::LEFT_OPEN);
        node->initializer = std::move(parseDeclaration());
        consume(TokenType::RIGHT_OPEN);
        
        consume(TokenType::TO);
        node->end = std::move(parseBracket());
        
        consume(TokenType::STEP);
        node->step = std::move(parseBracket());

        node->body = std::move(parseBlock());

        return node;
    }
    
    std::unique_ptr<Statement> parseFor(){
        consume(TokenType::FOR);
        consume(TokenType::LEFT_OPEN);

        auto node = std::make_unique<ForStatement>();

        node->initializer = parseDeclaration();
        consume(TokenType::SEMI);

        node->condition = parseExpression();
        consume(TokenType::SEMI);

        const auto op = peek(1);
        if(op && UnaryOperator::matchesPostfix(*op)) node->update = parseUpdate();
        else node->update = parseAssignment();

        consume(TokenType::RIGHT_OPEN);
        node->body = parseBlock();

        return node;
    }

    std::unique_ptr<Statement> parseWhile(){
        consume(TokenType::WHILE);

        auto node = std::make_unique<WhileStatement>();
        node->condition = parseBracket();
        node->body = parseBlock();

        return node;
    }
    
    std::unique_ptr<Statement> parseIf(){
        consume(TokenType::IF);

        auto node = std::make_unique<IfStatement>();

        while(true){
            IfBranch branch;  // need to make a local copy to store in the vector
            branch.condition = parseBracket();
            branch.body = parseBlock();
            node->branches.push_back(std::move(branch));

            std::size_t ahead = 0;
            while(peek(ahead) == TokenType::NEW_LINE) ahead++;
            
            const auto next = peek(ahead);
            if(next != TokenType::ELSEIF && next != TokenType::ELSE) break;

            while(ahead--) consume(TokenType::NEW_LINE);

            if(next == TokenType::ELSE){
                consume(TokenType::ELSE);
                node->elseBody = parseBlock();
                break;
            }
            consume(TokenType::ELSEIF);
        }
        return node;
    }
        
    std::unique_ptr<Statement> parseStatement(){
        const auto next = peek();
        if(!next) throw CompileError("Expected a statement before end of input", getLine());

        if(*next == TokenType::IF) return parseIf();
        if(*next == TokenType::WHILE) return parseWhile();
        if(*next == TokenType::FOR) return parseFor();
        if(*next == TokenType::FROM) return parseFrom();

        std::unique_ptr<Statement> stmt;
        const auto after = peek(1);

        if(*next == TokenType::RETURN) stmt = parseReturnStatement();
        else if(Datatype::matches(*next)) stmt = parseDeclaration();
        else if(*next == TokenType::GETOUT || *next == TokenType::SKIP) stmt = std::make_unique<LoopControlStatement>(consume(*next));
        else if(*next == TokenType::VARIABLE && after && UnaryOperator::matchesPostfix(*after)) stmt = parseUpdate();
        
        else if(*next == TokenType::VARIABLE && (after == TokenType::ASSIGN_OPERATOR ||
                after == TokenType::ADD_ASSIGN_OPERATOR || after == TokenType::SUB_ASSIGN_OPERATOR ||
                after == TokenType::MUL_ASSIGN_OPERATOR || after == TokenType::DIV_ASSIGN_OPERATOR)){
            stmt = parseAssignment();
        }
        else stmt = std::make_unique<ExpressionStatement>(parseExpression());

        consume(TokenType::SEMI);
        return stmt;
    }
    
    Block parseBlock(){
        consume(TokenType::LEFT_CURLY);
        Block block;

        while(true){
            while(peek() == TokenType::NEW_LINE) consume(TokenType::NEW_LINE);

            const auto next = peek();
            if(!next || next == TokenType::RIGHT_CURLY) break;

            block.statements.push_back(parseStatement());
            
            const auto after = peek();
            if(after && after != TokenType::NEW_LINE && after != TokenType::RIGHT_CURLY)
                throw CompileError("Expected a newline or '}' after the statement", getLine());
        }
        consume(TokenType::RIGHT_CURLY);
        return block;
    }

    Parameter parseParameter(){
        Token type = parseType();
        const Token& name = consume(TokenType::VARIABLE);
        return Parameter{type, name};
    }

    Function parseFunction(){
        auto name = consume(TokenType::VARIABLE);
        consume(TokenType::FUNCTION_ARROW);
        auto returnType = parseType();
        
        Function f(name, returnType);  // function node
        
        consume(TokenType::LEFT_OPEN);

        if(peek() != TokenType::RIGHT_OPEN){  // parameters
           f.parameters.push_back(parseParameter());

            while(peek() == TokenType::COMMA){
                consume(TokenType::COMMA);
                f.parameters.push_back(parseParameter());
            }
        }

        consume(TokenType::RIGHT_OPEN);
        while(peek() == TokenType::NEW_LINE) consume(TokenType::NEW_LINE);
        f.body = parseBlock();
        return f;
    }

    Program parseProgram(){
        Program program;

        while(const auto next = peek()){
            if(*next == TokenType::NEW_LINE){
                consume(TokenType::NEW_LINE);
                continue;
            }
            program.functions.push_back(parseFunction());
        }
        return program;
    }
};