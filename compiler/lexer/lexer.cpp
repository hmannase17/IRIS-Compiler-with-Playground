#include<bits/stdc++.h>
#include<fstream>
#include<sstream>
#include<optional>

enum class TokenType {
    RETURN,
    INT_LIT,
    FLOAT_LIT,
    CHAR_LIT,
    STRING_LIT,
    VARIABLE,
    SPECIAL,
    COMMA,
    LEFT_OPEN,
    RIGHT_OPEN,
    LEFT_CURLY,
    RIGHT_CURLY,
    DOUBLE_QUOTE,
    ADD_OPERATOR,
    SUB_OPERATOR,
    MUL_OPERATOR,
    DIV_OPERATOR,
    ASSIGN_OPERATOR,
    EQUALITY_OPERATOR,
    GREATER_OPERATOR,
    GREATER_EQUAL_OPERATOR,
    SMALLER_OPERATOR,
    SMALLER_EQUAL_OPERATOR,
    NOT_EQUAL_OPERATOR,
    NOT_OPERATOR,
    AND_OPERATOR,
    OR_OPERATOR,
    XOR_OPERATOR,
    NAND_OPERATOR,
    FUNCTION_ARROW,
    INCREMENT_OPERATOR,
    DECREMENT_OPERATOR,
    ADD_ASSIGN_OPERATOR,
    SUB_ASSIGN_OPERATOR,
    MUL_ASSIGN_OPERATOR,
    DIV_ASSIGN_OPERATOR,
    SEMI,

    PRINT,
    INT,
    CH,
    FLT,
    VOID,
    IF,
    ELSEIF,
    ELSE,
    WHILE,
    FOR,
    FROM,
    TO,
    STEP,
    GETOUT,
    SKIP,

    NEW_LINE,
    TAB
};

const std::unordered_map<std::string, TokenType> keywords{
    {"print",  TokenType::PRINT},
    {"int",    TokenType::INT},
    {"ch",     TokenType::CH},
    {"flt",    TokenType::FLT},
    {"void",   TokenType::VOID},

    {"return", TokenType::RETURN},
    {"if",     TokenType::IF},
    {"elseif", TokenType::ELSEIF},
    {"else",   TokenType::ELSE},

    {"while",  TokenType::WHILE},
    {"for",    TokenType::FOR},
    {"from",   TokenType::FROM},
    {"to",     TokenType::TO},
    {"step",   TokenType::STEP},
    {"getout", TokenType::GETOUT},
    {"skip",   TokenType::SKIP},

    {"OR",     TokenType::OR_OPERATOR},
    {"AND",    TokenType::AND_OPERATOR},
    {"XOR",    TokenType::XOR_OPERATOR},
    {"NAND",   TokenType::NAND_OPERATOR},
    {"NOT",    TokenType::NOT_OPERATOR},
};

const std::unordered_map<char, TokenType> singleOperators{
    {'+', TokenType::ADD_OPERATOR},
    {'-', TokenType::SUB_OPERATOR},
    {'*', TokenType::MUL_OPERATOR},
    {'/', TokenType::DIV_OPERATOR},
    {'=', TokenType::ASSIGN_OPERATOR},
    {'<', TokenType::SMALLER_OPERATOR},
    {'>', TokenType::GREATER_OPERATOR},

    {'(', TokenType::LEFT_OPEN},
    {')', TokenType::RIGHT_OPEN},
    {'{', TokenType::LEFT_CURLY},
    {'}', TokenType::RIGHT_CURLY},
    {',', TokenType::COMMA},
    {';', TokenType::SEMI},
};

const std::unordered_map<std::string, TokenType> doubleOperators{
    {"++", TokenType::INCREMENT_OPERATOR},
    {"--", TokenType::DECREMENT_OPERATOR},
    {"+=", TokenType::ADD_ASSIGN_OPERATOR},
    {"-=", TokenType::SUB_ASSIGN_OPERATOR},
    {"*=", TokenType::MUL_ASSIGN_OPERATOR},
    {"/=", TokenType::DIV_ASSIGN_OPERATOR},
    {"==", TokenType::EQUALITY_OPERATOR},
    {"!=", TokenType::NOT_EQUAL_OPERATOR},
    {">=", TokenType::GREATER_EQUAL_OPERATOR},
    {"<=", TokenType::SMALLER_EQUAL_OPERATOR},
    {"->", TokenType::FUNCTION_ARROW},
};

std::string tokenTypeName(TokenType type) {
    switch (type) {
        case TokenType::INT_LIT:    return "INT_LIT";
        case TokenType::FLOAT_LIT:  return "FLOAT_LIT";
        case TokenType::CHAR_LIT:   return "CHAR_LIT";
        case TokenType::STRING_LIT: return "STRING_LIT";
        case TokenType::VARIABLE:   return "VARIABLE";
        case TokenType::SPECIAL:    return "SPECIAL";

        case TokenType::COMMA:        return "COMMA";
        case TokenType::LEFT_OPEN:    return "LEFT_OPEN";
        case TokenType::RIGHT_OPEN:   return "RIGHT_OPEN";
        case TokenType::LEFT_CURLY:   return "LEFT_CURLY";
        case TokenType::RIGHT_CURLY:  return "RIGHT_CURLY";
        case TokenType::DOUBLE_QUOTE: return "DOUBLE_QUOTE";
        case TokenType::SEMI:         return "SEMI";

        case TokenType::ADD_OPERATOR:           return "ADD_OPERATOR";
        case TokenType::SUB_OPERATOR:           return "SUB_OPERATOR";
        case TokenType::MUL_OPERATOR:           return "MUL_OPERATOR";
        case TokenType::DIV_OPERATOR:           return "DIV_OPERATOR";
        case TokenType::ASSIGN_OPERATOR:        return "ASSIGN_OPERATOR";
        case TokenType::EQUALITY_OPERATOR:      return "EQUALITY_OPERATOR";
        case TokenType::GREATER_OPERATOR:       return "GREATER_OPERATOR";
        case TokenType::GREATER_EQUAL_OPERATOR: return "GREATER_EQUAL_OPERATOR";
        case TokenType::SMALLER_OPERATOR:       return "SMALLER_OPERATOR";
        case TokenType::SMALLER_EQUAL_OPERATOR: return "SMALLER_EQUAL_OPERATOR";
        case TokenType::NOT_EQUAL_OPERATOR:     return "NOT_EQUAL_OPERATOR";
        case TokenType::NOT_OPERATOR:           return "NOT_OPERATOR";
        case TokenType::AND_OPERATOR:           return "AND_OPERATOR";
        case TokenType::OR_OPERATOR:            return "OR_OPERATOR";
        case TokenType::XOR_OPERATOR:           return "XOR_OPERATOR";
        case TokenType::NAND_OPERATOR:          return "NAND_OPERATOR";
        case TokenType::FUNCTION_ARROW:         return "FUNCTION_ARROW";

        case TokenType::INCREMENT_OPERATOR:  return "INCREMENT_OPERATOR";
        case TokenType::DECREMENT_OPERATOR:  return "DECREMENT_OPERATOR";
        case TokenType::ADD_ASSIGN_OPERATOR: return "ADD_ASSIGN_OPERATOR";
        case TokenType::SUB_ASSIGN_OPERATOR: return "SUB_ASSIGN_OPERATOR";
        case TokenType::MUL_ASSIGN_OPERATOR: return "MUL_ASSIGN_OPERATOR";
        case TokenType::DIV_ASSIGN_OPERATOR: return "DIV_ASSIGN_OPERATOR";

        case TokenType::RETURN: return "RETURN";
        case TokenType::PRINT:  return "PRINT";
        case TokenType::INT:    return "INT";
        case TokenType::CH:     return "CH";
        case TokenType::FLT:    return "FLT";
        case TokenType::VOID:   return "VOID";

        case TokenType::IF:     return "IF";
        case TokenType::ELSEIF: return "ELSEIF";
        case TokenType::ELSE:   return "ELSE";

        case TokenType::WHILE:  return "WHILE";
        case TokenType::FOR:    return "FOR";
        case TokenType::FROM:   return "FROM";
        case TokenType::TO:     return "TO";
        case TokenType::STEP:   return "STEP";
        case TokenType::GETOUT: return "GETOUT";
        case TokenType::SKIP:   return "SKIP";

        case TokenType::NEW_LINE: return "NEW_LINE";
        case TokenType::TAB:      return "TAB";
    }

    return "UNKNOWN";
}

struct Token {
    TokenType type;
    int line;
    std::optional<std::string> value;

    Token(TokenType type, int currentLine, std::optional<std::string> value = std::nullopt){
        this->type = type;
        this->line = currentLine;
        this->value = value;   // will keep it epmty if nullopt
    }
};

class LexerError : public std::runtime_error {  // extend class for custom line 
public:
    int line;
    LexerError(const std::string& message, int line) : std::runtime_error(message), line(line) {}
};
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
                if(i >= n-1) throw LexerError("Closing ** not found for comment" , initialLine);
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
        if (result.ec == std::errc::result_out_of_range) throw LexerError("Numeric literal out of range: " + text, currentLine);
        if (result.ec != std::errc{} || result.ptr != end) throw LexerError("Invalid numeric literal: " + text, currentLine);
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
                throw LexerError(error, currentLine);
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
                    
                    if(decimal > 1) throw LexerError("Second decimal point in " + tmp, currentLine);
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
                    if(source[j] == '\n') throw LexerError("Missing closing quote on current line" ,currentLine);
                    tmp.push_back(source[j++]);
                }
                
                if(j == n) throw LexerError("Closing \" not found for string", currentLine);
                
                assignToken(TokenType::STRING_LIT, tmp);
                i = j; 
            }
            else if (source[j] == '\'') {  // character literal like 'a'
                j++ ;
                if (j >= n || source[j] == '\n') throw LexerError("Unterminated character literal", currentLine);
                if (source[j] == '\'') throw LexerError("Empty character literal", currentLine);

                tmp.push_back(source[j++]);

                if (j >= n || source[j] != '\'') throw LexerError("Expected a closing quote after one character", currentLine);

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
                else throw LexerError(std::string("Unexpected character: ") + source[j], currentLine);
            }
        }
    }
};

int main(int argc, char* argv[]){
    std::string source;

    if(argc == 3 && std::string(argv[1]) == "-e") source = argv[2];
    else if(argc == 2 && std::string(argv[1]) != "-e"){
        std::ifstream file(argv[1]);
        if(!file){
            std::cerr << "Could not open " << argv[1] << std::endl;  // give your compiler name
            return EXIT_FAILURE;
        }

        std::ostringstream sourceStream;
        sourceStream << file.rdbuf();
        source = sourceStream.str();
        file.close();  // optional, as the file goes out of scope, it automatically gets closed
    }
    else {
        std::cerr << "Invalid Command, Try: hydro <file> or hydro -e <source_code>" << std::endl;  // give your compiler name
        return EXIT_FAILURE;
    }
    
    try {
        Lexer l = Lexer(source);
    }
    catch(const LexerError& error){
        std::cerr << "Error in Line: " << error.line << "  ";
        std::cerr << error.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
