#include<bits/stdc++.h>
#include<optional>

#include "./headers/tokens.hpp"
#include "./headers/error.hpp"
#include "./headers/ast.hpp"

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

    void parseCall(){
        
    }

    Unit parseUnit(){
        const auto next = peek();
        if(next && (*next == TokenType::VARIABLE || Literal::matches(*next))) return Unit{consume(*next)};

        throw CompileError("Expected a variable or literal", getLine());
    }

    void parseBracket(){

    }

    void parseSum(){
        
    }
    
    void parseProduct(){
        
    }    
    
    void parseComparison(){
        
    }
    
    std::unique_ptr<Expression> parseExpression(){
        Unit first = parseUnit();
        auto left = std::make_unique<Expression>(first.token);
        
        while(const auto next = peek()){
            if(!BinaryOperator::matches(*next)) break;
            
            const Token& op = consume(*next);
            Unit right = parseUnit();
            
            // Build the operator node using left, op and right
            auto binary = std::make_unique<Expression>(op);
            binary->left = std::move(left);
            binary->right = std::make_unique<Expression>(right.token);
            left = std::move(binary);
        }
        return left;
    }

    void parseFrom(){}
    void parseFor(){}
    void parseWhile(){}

    void parseIf(){
        
    }
    
    ReturnStatement parseReturnStatement(){
        Token token = consume(TokenType::RETURN);
        return ReturnStatement(token, parseExpression());
    }
    
    void parseUpdate(){
        
    }
    
    Assignment parseAssignment(){
        Token target = consume(TokenType::VARIABLE);
        consume(TokenType::ASSIGN_OPERATOR);
        
        return Assignment{std::move(target), parseExpression()};
    }
    
    void parseDeclaration(){
        
    }
    
    void parseStatement(){
        Assignment statement = parseAssignment();
        consume(TokenType::SEMI);
    }
    
    void parseBlock(){
        
    }
    
    void parseParameter(){

    }

    void parseType(){

    }

    void parseFunction(){

    }

    void parseProgram(){

    }
};