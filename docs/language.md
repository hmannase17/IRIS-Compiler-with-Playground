<img align="right" src="../PlayGround/client/src/assets/images/iris-logo.png" alt="IRIS logo" width="76">

# IRIS language reference

[Compiler quick start](../README.md#run-an-example) · [Playground](../PlayGround/README.md) · [Language rules](#language-rules) · [Grammar](#grammar)

Each example below is a complete program. Paste one at a time into the editor or save it as `example.iris` and follow the [compile and run steps](../README.md#3-compile-link-and-run).

## Sum a range

Enter `5` in **Input** before running. At the command line, type it when the executable is waiting for input and press Enter.

```text
start -> int() {
    int n = get();
    int total = 0;
    from(int i = 1) to(n) step(1) {
        if (i == 3) {
            skip;
        }
        total += i;
    }
    print(total);
    return 0;
}
```

The upper bound is inclusive. On the third iteration, `skip;` jumps to the update step. The remaining terms add up to 1 + 2 + 4 + 5, so the program prints **12**. Try `3` as the input. It prints **3**, since only 1 and 2 reach the addition.

## Recursion

```text
start -> int() {
    print(factorial(5));
    return 0;
}

factorial -> int(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}
```

Each call keeps its own copy of `n`. When `n` reaches 1, the function returns 1. The earlier calls then finish their multiplications and `start` prints **120**. No input is required.

## Read a diagnostic

This program deliberately assigns a floating-point literal to an integer.

```text
start -> int() {
    int score = 3.5;
    return 0;
}
```

```text
Error in Line: 2  Initializer type does not match the variable's declared type
```

Change the declaration to `flt score = 3.5;` to keep the fractional part, or use an integer literal such as `int score = 3;`. The compiler checks this before generating assembly.

## Language rules

### Source and types

- Names are case-sensitive. Start with a letter, then use letters, digits or underscores.
- Put each statement on its own line. End simple statements with `;`. Braced statements need no trailing semicolon. Blank lines are allowed.
- Use `** comment **` for single-line or multiline comments. The next `**` closes the comment. Inside quotes, those characters are ordinary text.
- Declare a variable before using it. Without an initializer it gets the default below. Types must match exactly. There is no implicit conversion between `int` and `flt`.

| Type | Example | Default |
| --- | --- | --- |
| `int` | `int count = 3;` | Signed 32-bit zero |
| `flt` | `flt price = 2.5;` | Single-precision `0.0` |
| `ch` | `ch grade = 'A';` | Zero byte |
| `void` | `log -> void(int x){ print(x); }` | No return value |

Character literals contain one byte in single quotes. Double-quoted strings such as `"hello"` can be printed. Quoted literals stay on one line and do not interpret escape sequences. Arrays, string variables and global variables are outside the current language.

### Functions and scope

- Define exactly one `start -> int()` with no parameters. Define every function at the top level, with its body. Functions can appear in any order and call themselves.
- Pass arguments by value. A user-defined function has one signature. A variable or parameter cannot reuse a function or built-in name.
- A nested block can declare its own `x` and temporarily hide the outer `x`. An assignment updates the nearest visible declaration. Redeclaring a name in the same scope is an error.
- A non-void function must return a matching value on every path. A loop alone cannot guarantee a return. A void function can use `return;` or reach its closing brace.

### Input and output

| Call | Behavior |
| --- | --- |
| `get()` | Reads one `int`, `flt` or `ch` at runtime. The expected type selects the format. With no type context it reads an `int`. |
| `print(value)` | Prints one number, character or string literal followed by a newline. Returns `void`. |
| `min(a, b)`, `max(a, b)` | Accept two integers or two floats and return the smaller or larger value of that type. |

For example, `flt rate = get();` reads a float. Character input skips whitespace. Failed conversion or end of input leaves the default zero value.

### Expressions and control flow

Operators below run from highest to lowest precedence. Binary operators at the same level group from left to right.

| Level | Operators | Rule |
| --- | --- | --- |
| 1 | Calls and parentheses | Use parentheses to override grouping. |
| 2–3 | `* /` then `+ -` | Matching numeric types. Integer division truncates toward zero. |
| 4 | `== != < <= > >=` | Compare matching numeric or character values. |
| 5–8 | `NOT`, then `AND NAND`, then `XOR`, then `OR` | Logical operands and conditions use integers. Zero is false. |

Comparisons and logical operations produce `0` or `1`. `AND`, `NAND` and `OR` skip the right operand when the left decides the answer. `XOR` evaluates both. Use `0 - 1` for a negative value. Unary minus is unavailable.

Assignments (`= += -= *= /=`) and postfix updates (`i++`, `i--`) are statements. Updates work on integers and floats.

| Form | Behavior |
| --- | --- |
| `if(test){…} elseif(test){…} else {…}` | Run the first matching branch. Both `elseif` and `else` are optional. |
| `while(test){…}` | Check the condition before each iteration. |
| `for(int i = 0; i < 5; i++){…}` | Declare once, test, run the body, then update. |
| `from(int i = 1) to(5) step(2){…}` | Visit 1, 3 and 5. The integer bound is inclusive. Bound and step are evaluated once. A negative step descends. A zero step runs no iterations. |

Use `skip;` to continue the nearest loop and `getout;` to leave it. In `for` and `from`, skipping still performs the update. Keep the opening brace on the control header’s line.

## Grammar

<details>
<summary>Expand the grammar and AST node names</summary>

Each rule is named after a node in [abstract.hpp](../IRIS-Compiler/src/headers/abstract.hpp). Uppercase names such as `VARIABLE` and `INT_LIT` are [token kinds](../IRIS-Compiler/src/headers/tokens.hpp). Quoted text appears literally in the source.

`->` introduces a rule, `|` separates alternatives, `*` means zero or more, `+` means one or more, and `?` means optional. The quoted `"->"` is the arrow in an IRIS function definition.

```text
Program              -> Function+
Function             -> VARIABLE "->" ("int" | "flt" | "ch" | "void")
                        "(" (Parameter ("," Parameter)*)? ")" Block
Parameter            -> ("int" | "flt" | "ch") VARIABLE
Block                -> "{" Statement* "}"

Statement            -> (Declaration | Assignment | UpdateStatement
                         | ReturnStatement | LoopControlStatement | ExpressionStatement) ";"
                      | IfStatement | WhileStatement | ForStatement | FromStatement

Declaration          -> ("int" | "flt" | "ch") VARIABLE ("=" Expression)?
Assignment           -> VARIABLE ("=" | "+=" | "-=" | "*=" | "/=") Expression
UpdateStatement      -> VARIABLE ("++" | "--")
ReturnStatement      -> "return" Expression?
LoopControlStatement -> "skip" | "getout"
ExpressionStatement  -> Expression

IfStatement          -> "if" IfBranch ("elseif" IfBranch)* ("else" Block)?
IfBranch             -> "(" Expression ")" Block
WhileStatement       -> "while" "(" Expression ")" Block
ForStatement         -> "for" "(" Declaration ";" Expression ";"
                        (Assignment | UpdateStatement) ")" Block
FromStatement        -> "from" "(" Declaration ")" "to" "(" Expression ")"
                        "step" "(" Expression ")" Block

Expression           -> VARIABLE | INT_LIT | FLOAT_LIT | CHAR_LIT | STRING_LIT
                      | CallExpression | "(" Expression ")" | "NOT" Expression
                      | Expression ("*" | "/" | "+" | "-" | "==" | "!=" | "<" | "<="
                                  | ">" | ">=" | "AND" | "NAND" | "XOR" | "OR") Expression
CallExpression       -> VARIABLE "(" (Expression ("," Expression)*)? ")"
```

The compact `Expression` rule shows the tree structure. Use the [precedence table](#expressions-and-control-flow) to group operators. For example, `a + b * 2` builds an `Expression` for `+` with the `*` expression on its right. The [parser](../IRIS-Compiler/src/parser/parser.cpp) handles precedence in separate functions. Parentheses change grouping without adding a node.

The parser stores names and literals used as operands in the `token` field of an `Expression`. A function call uses `CallExpression`, which extends `Expression` with an argument list.

Semantic checks enforce the entry signature, types, scope, loop context and return paths. The declaration, bound and step of a `from` loop must all be integer-valued.

</details>
