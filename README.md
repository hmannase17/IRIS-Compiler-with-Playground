<img align="right" src="PlayGround/client/src/assets/images/iris-logo.png" alt="IRIS logo" width="76">

# IRIS Compiler & Playground

IRIS is a statically typed language that compiles to native **Windows x64** programs. The C++ compiler translates IRIS source into assembly. GCC assembles and links it. The browser playground lets you edit code, supply input and see the output of the same toolchain.

[Run an example](#run-an-example) · [Start the playground](PlayGround/README.md) · [Learn IRIS](docs/language.md) · [Grammar](docs/language.md#grammar) · [Compiler stages](#compiler-stages) · [Example AST](#example-ast)

[![Play the IRIS demo showing how n * 7 compiles to a Windows x64 multiply instruction](docs/screenshots/iris-showcase.png)](https://github.com/user-attachments/assets/c93f420b-0b8d-47e7-8e21-0c5166852a4b)

**[Open the video (1:08)][showcase]** · Follow `print(n * 7);` from the editor through the syntax tree and x64 assembly to `42` in the console.

[showcase]: https://github.com/user-attachments/assets/9d832fb3-49c0-450c-93ec-dde267816be0

## Run an example

You'll need Windows x64 and a 64-bit MinGW-w64 toolchain with `g++` and `gcc` on your PATH. The command-line compiler works independently of Node.js.

### 1. Build the compiler

Open PowerShell at the repository root.

```powershell
g++ -std=c++17 IRIS-Compiler/src/main.cpp -o IRIS-Compiler/src/iris.exe
```

The playground also looks for the compiler at this path. Rebuild it when the compiler source changes.

### 2. Write a program

Save this as `example.iris` in the repository root. Execution starts in `start`. The compiler registers function signatures before checking bodies, so both helper functions can appear after their first use.

```text
start -> int(){
    int result = sumSquares(3, 4);
    print(result);
    return 0;
}

sumSquares -> int(int a, int b){
    return square(a) + square(b);
}

square -> int(int n){
    return n * n;
}
```

### 3. Compile, link and run

Run each command only after the previous one succeeds. These commands execute the example directly, outside the playground sandbox.

```powershell
.\IRIS-Compiler\src\iris.exe example.iris
gcc -x assembler assembly.asm -o example.exe
.\example.exe
```

The program prints **25** because 3² + 4² = 9 + 16. The final `return 0;` sets the process exit code. It doesn't print a second line.

The compiler writes `assembly.asm` in **the current working directory**. A failed compile can leave assembly from an earlier run. Check the diagnostic before running GCC again.

For a short program, pass the source directly with `-e`. This also writes `assembly.asm`.

```powershell
.\IRIS-Compiler\src\iris.exe -e 'start -> int(){ return 0; }'
```

## Try the playground

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/screenshots/playground-dark.png">
  <img src="docs/screenshots/playground-light.png" alt="IRIS playground showing source code, input and the program's console output" width="100%">
</picture>

[Functions in light mode](docs/screenshots/playground-light.png) · [Fibonacci in dark mode](docs/screenshots/playground-dark.png)

Follow the [Windows setup guide](PlayGround/README.md) to start the React editor and Express server. Open **Input → Examples → Multiplication table**, enter `7` and press **Run**. The console should print ten lines, from `7` through `70`.

The [eight examples](PlayGround/client/src/examples.js) cover variables, branches, loops, functions, multiplication tables, Fibonacci numbers and primes. For a closer look at the language, try [summing a range with skip](docs/language.md#sum-a-range) or [tracing a recursive call](docs/language.md#recursion).

> **Local use:** The playground runs the generated executable in a Windows AppContainer. The IRIS compiler and GCC run with the server account's permissions. Keep the endpoint private while those stages are outside the sandbox.

## Compiler stages

```text
IRIS source → tokens → abstract syntax tree → type-checked tree
            → stack frame layouts → x64 assembly → executable
```

| Stage | What happens to the example |
| --- | --- |
| [Lexer](IRIS-Compiler/src/lexer/lexer.cpp) | Splits `square(a)` into a name, opening parenthesis, name and closing parenthesis. Each token keeps its line number. |
| [Parser](IRIS-Compiler/src/parser/parser.cpp) | Uses recursive descent to recognize calls and build the tree below. Multiplication and addition become operator nodes. |
| [Semantic analysis](IRIS-Compiler/src/semantic/semantic.cpp) | Registers every function before checking bodies, so `start` can call `sumSquares` before its definition. The [symbol table](IRIS-Compiler/src/headers/symbol.hpp) tracks visible declarations. Expressions receive their resolved types. |
| [Frame planning](IRIS-Compiler/src/code_generator/code_generator.cpp) | Gives each parameter and local declaration a stack offset. Every call to `square` gets its own runtime frame. Nested blocks share their function’s frame. |
| [Code generation](IRIS-Compiler/src/code_generator/code_generator.cpp) | Emits Windows x64 instructions for calls, arithmetic, branches and returns. The [built-in](IRIS-Compiler/src/headers/builtIn.hpp) `print` uses the runtime’s `printf`. |
| Assembly and linking | GCC assembles the instructions and links the runtime. The executable computes 9 + 16, prints 25 and returns 0. |

## Example AST

The **abstract syntax tree** shows how the [example](#run-an-example) is organized. Read down for containment. A call holds its arguments, while each function definition appears once under `Program`. The tree omits punctuation and shows the types resolved during semantic analysis.

```text
Program
├── Function start() -> int
│   └── Block
│       ├── Declaration result : int
│       │   └── CallExpression sumSquares -> int
│       │       ├── Expression INT_LIT 3 : int
│       │       └── Expression INT_LIT 4 : int
│       ├── ExpressionStatement
│       │   └── CallExpression print -> void
│       │       └── Expression VARIABLE result : int
│       └── ReturnStatement
│           └── Expression INT_LIT 0 : int
├── Function sumSquares -> int
│   ├── Parameter a : int
│   ├── Parameter b : int
│   └── Block
│       └── ReturnStatement
│           └── Expression + : int
│               ├── CallExpression square -> int
│               │   └── Expression VARIABLE a : int
│               └── CallExpression square -> int
│                   └── Expression VARIABLE b : int
└── Function square -> int
    ├── Parameter n : int
    └── Block
        └── ReturnStatement
            └── Expression * : int
                ├── Expression VARIABLE n : int
                └── Expression VARIABLE n : int
```
