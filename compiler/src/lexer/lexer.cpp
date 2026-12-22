#include<bits/stdc++.h>
#include<fstream>
#include<sstream>
#include<optional>

#include<./headers/tokens.hpp>
#include<./headers/error.hpp>

class Lexer {
private:
    int currentLine = 1;
    std::vector<Token> tokens;
public:
    Lexer(){
        std::cout << "I am a lexer" << std::endl;
    }
    
    Lexer(std::string& source){
        source = removeComments(source);  
        tokenize(source);
        print();
    }

    std::vector<Token> getTokens(){
        return tokens;
    }

    void print(){
        for(auto& v : tokens){
            // v.type contains the int of enum class
            std::cout << v.line << " " << tokenTypeName(v.type) << " " << v.value.value_or("") << std::endl;
        }
    }
    
    std::string removeComments(const std::string& source){
        std::string res;
        int n = source.size();
        currentLine = 1;
        
        for(int i = 0; i<n; i++){
            // make sure that the ** inside the strings are ignored
            if(source[i] == '"' || source[i] == '\''){  // what if " is a character literal '"'
                const char quote = source[i];
                res.push_back(source[i++]);  // Copy the opening quote.

                while (i<n && source[i] != quote && source[i] != '\n') res.push_back(source[i++]);
                if (i<n && source[i] == quote) res.push_back(source[i]);  // closing quote.
                else i--;
                continue; 
            }

            if(source[i] == '*' && i<n-1 && source[i+1] == '*'){
                res.push_back(' ');  // foo** comment ** bar, add a space to differentiate
                int initialLine = currentLine;   // to report error
                i+=2;  // skip first **

                // we want the rightmost closing **
                while (i<n-1 && (source[i] != '*' || source[i+1] != '*')){
                    if (source[i++] == '\n') {
                        res.push_back('\n');
                        currentLine++;
                    }
                }
                if(i >= n-1) throw CompileError("Closing ** not found for comment" , initialLine);
                i++;  // skip 
            }
            else {
                res.push_back(source[i]);
                if(source[i] == '\n') currentLine++;
            }
        }
        return res;
    }

    void assignToken(TokenType type, std::optional<std::string> value = std::nullopt){
        tokens.push_back(Token(type, currentLine, value));
    }

    template <typename Number> void checkNumericRange(const std::string& text) const {
        Number number{};
        const char* end = text.data() + text.size();
        const auto result = std::from_chars(text.data(), end, number);  // reads one by one and check for any overflow and error

        //.ec tells success and failure
        if (result.ec == std::errc::result_out_of_range) throw CompileError("Numeric literal out of range: " + text, currentLine);
        if (result.ec != std::errc{} || result.ptr != end) throw CompileError("Invalid numeric literal: " + text, currentLine);
    }

    void tokenize(const std::string& source){
        int n = source.size();
        currentLine = 1;  //reset

        for(int i = 0; i<n; i++){
            if(source[i] == ' ' || source[i] == '\t') continue;  // remove spaces
            
            std::string tmp;
            int j = i;

            if(source[j] == '\n'){
                assignToken(TokenType::NEW_LINE);
                currentLine++ ;
            }
            else if(source[j] == '_'){
                std::string error = "Could not start with _";
                throw CompileError(error, currentLine);
            }
            else if(std::isalpha(source[j])){  // Handle the Variable
                while(j<n && (std::isalnum(source[j]) || source[j] == '_')) tmp.push_back(source[j++]);
                i = j-1;  // reassign i
        
                // check given is keyword or variable 
                const auto it = keywords.find(tmp);
                if(it != end(keywords)) assignToken(it->second);   // assign the Keyword Token
                else {
                    assignToken(TokenType::VARIABLE, tmp);
                    // assign variable token  // add to symbol table as well
                }
            }
            else if(std::isdigit(source[j])){  // Handle a numerical value
                int decimal = 0;
                
                while(j<n && (std::isdigit(source[j]) || source[j] == '.')) {
                    if(source[j] == '.') decimal++ ;
                    
                    if(decimal > 1) throw CompileError("Second decimal point in " + tmp, currentLine);
                    tmp.push_back(source[j++]);
                }
                
                if(!decimal) {
                    checkNumericRange<int32_t>(tmp);
                    assignToken(TokenType::INT_LIT, tmp);
                }
                else {  
                    checkNumericRange<float>(tmp);                    
                    assignToken(TokenType::FLOAT_LIT, tmp);
                }    
                i = j-1;
            }
            else if(source[j] == '"'){  // handle the string
                j++ ;
                while(j<n && source[j] != '"') {
                    if(source[j] == '\n') throw CompileError("Missing closing quote on current line" ,currentLine);
                    tmp.push_back(source[j++]);
                }
                
                if(j == n) throw CompileError("Closing \" not found for string", currentLine);
                
                assignToken(TokenType::STRING_LIT, tmp);
                i = j; 
            }
            else if (source[j] == '\'') {  // character literal like 'a'
                j++ ;
                if (j >= n || source[j] == '\n') throw CompileError("Unterminated character literal", currentLine);
                if (source[j] == '\'') throw CompileError("Empty character literal", currentLine);

                tmp.push_back(source[j++]);

                if (j >= n || source[j] != '\'') throw CompileError("Expected a closing quote after one character", currentLine);

                assignToken(TokenType::CHAR_LIT, tmp);
                i = j;  
            }
            else {  // check for operators
                if (j<n-1) {
                    const auto it = doubleOperators.find(source.substr(j, 2));
                    if (it != doubleOperators.end()) {
                        assignToken(it->second);
                        i++;
                        continue;
                    }
                }

                const auto it = singleOperators.find(source[j]);
                if (it != singleOperators.end()) assignToken(it->second);
                else throw CompileError(std::string("Unexpected character: ") + source[j], currentLine);
            }
        }
    }
};