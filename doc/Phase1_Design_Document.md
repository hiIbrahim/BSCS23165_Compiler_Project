# Citu Compiler – Phase 1 Design Document

## 1. Introduction

Citu is a custom programming language inspired by C. It uses customized keywords and syntax while maintaining familiar programming concepts such as variable declarations, assignments, conditional statements, loops, and arithmetic expressions.

The objective of this project is to develop a compiler for the Citu language. The compiler will process Citu source code through multiple phases, including:

1. Lexical Analysis
2. Syntax Analysis
3. Semantic Analysis
4. Intermediate Code Generation
5. Code Optimization
6. Target Code Generation

Each compiler phase will generate an intermediate output file. The next phase will read that file as its input. This file-based approach will keep the compiler modular and make it easier to test individual components.

This document describes the language specifications, sample programs, data structures, and intermediate file formats required for the implementation.

---

# 2. Example Programs

Following are some sample programs

## 2.1 Program 1: Basic Variable Declaration and Arithmetic Operations

**Description:** Demonstrates integer variable declarations, assignment statements, and arithmetic expressions.

```text
main() shuru
    int a
    int b
    int result

    a medalo 10
    b medalo 5

    result medalo (a + b)
    result medalo (result * 2)
khatam
```

**Features demonstrated:**
- Main function
- Integer variable declarations
- Assignment statements
- Arithmetic addition
- Arithmetic multiplication
- Parenthesized expressions

## 2.2 Program 2: Conditional Statements

**Description:** Demonstrates conditional execution using `agar` and `magar`.

```text
main() shuru
    int marks
    int result

    marks medalo 75

    agar(marks >= 50) shuru
        result medalo 1
    magar
        result medalo 0
    khatam
khatam
```

**Features demonstrated:**
- Variable declarations
- Assignment statements
- If-else conditional statements
- Relational comparison operators
- Conditional execution

## 2.3 Program 3: Loops and Nested Conditions

**Description:** Demonstrates a while loop containing a nested if-else statement.

```text
main() shuru
    int i
    int size
    int result

    i medalo 0
    size medalo 5
    result medalo 0

    jabtak(i < size) shuru
        agar(i % 2 = 0) shuru
            result medalo (result + 1)
        magar
            result medalo result
        khatam

        i medalo (i + 1)
    khatam
khatam
```

**Features demonstrated:**
- While loops
- Nested conditional statements
- Modulo operator
- Relational operators
- Arithmetic expressions
- Multiple assignment statements

---

# 3. Citu Language Grammar

## 3.1 Language Overview

Citu is a C-like programming language that uses customized keywords and syntax.

| Citu Syntax | Equivalent C Syntax | Description |
|---|---|---|
| `main()` | `main()` | Main function |
| `shuru` | `{` | Beginning of a block |
| `khatam` | `}` | Ending of a block |
| `medalo` | `=` | Assignment operator |
| `jabtak` | `while` | While loop |
| `agar` | `if` | Conditional statement |
| `magar` | `else` | Alternative conditional branch |
| `=` | `==` | Equality comparison |

**Important distinction:** Citu uses `medalo` for assignment and a single `=` for equality comparison.

For example:

```text
i medalo 10
```

represents an assignment, whereas:

```text
agar(i = 10) shuru
```

represents an equality comparison.

Citu does not require semicolons at the end of statements.

## 3.2 Tokens

Tokens are the smallest meaningful units of a Citu program recognized by the lexical analyzer.

| Token Category | Tokens / Examples |
|---|---|
| Keywords | `main`, `int`, `shuru`, `khatam`, `medalo`, `jabtak`, `agar`, `magar` |
| Identifier | `i`, `size`, `count`, `total` |
| Integer Constant | `0`, `10`, `25`, `100` |
| Arithmetic Operators | `+`, `-`, `*`, `/`, `%` |
| Relational Operators | `=`, `<`, `>`, `<=`, `>=`, `!=` |
| Parentheses | `(`, `)` |

## 3.3 Lexical Rules

The following rules define how valid tokens are formed.

| Token | Lexical Rule | Examples |
|---|---|---|
| Identifier | Starts with a letter, followed by zero or more letters or digits | `i`, `size`, `count1` |
| Integer | One or more digits | `0`, `123`, `456` |
| Keyword | Exact reserved word | `int`, `jabtak` |
| Arithmetic Operator | One of `+`, `-`, `*`, `/`, `%` | `+`, `%` |
| Relational Operator | One of `=`, `<`, `>`, `<=`, `>=`, `!=` | `=`, `<=` |
| Parentheses | `(` or `)` | `(`, `)` |

Additional lexical conventions:

1. Identifiers are case-sensitive.
2. Keywords cannot be used as identifiers.
3. Spaces, tabs, and newlines separate tokens and are ignored by the lexical analyzer.
4. Integer constants contain digits only.
5. The longest matching operator is recognized first. For example, `<=` is recognized as one token.
6. Identifiers must begin with an alphabetic character.

## 3.4 Context-Free Grammar (CFG)

The following grammar defines the syntax of the Citu language.

**Start Symbol:** `<program>`

**Notation:** `ε` represents an empty production.

```text
<program> ::= main ( ) <block>

<block> ::= shuru <statement_list> khatam

<statement_list> ::= <statement> <statement_list>
                   | ε

<statement> ::= <declaration>
              | <assignment>
              | <while_loop>
              | <if_else>

<declaration> ::= int identifier

<assignment> ::= identifier medalo <expression>

<while_loop> ::= jabtak ( <condition> ) <block>

<if_else> ::= agar ( <condition> ) shuru
                  <statement_list>
              magar
                  <statement_list>
              khatam

<condition> ::= <expression> <relop> <expression>

<relop> ::= =
           | <
           | >
           | <=
           | >=
           | !=

<expression> ::= <term> <expression_tail>

<expression_tail> ::= + <term> <expression_tail>
                    | - <term> <expression_tail>
                    | ε

<term> ::= <factor> <term_tail>

<term_tail> ::= * <factor> <term_tail>
              | / <factor> <term_tail>
              | % <factor> <term_tail>
              | ε

<factor> ::= identifier
           | integer
           | ( <expression> )
```

### 3.5 Grammar Properties

The grammar has the following properties:

- It is a Context-Free Grammar (CFG).
- It does not contain left recursion.
- It uses separate `expression_tail` and `term_tail` productions to handle repeated arithmetic operations.
- Multiplication, division, and modulo have higher precedence than addition and subtraction.
- It is designed for predictive top-down parsing using an LL(1) parsing table.
- Identifiers and integer constants are recognized as tokens by the lexical analyzer.

### 3.6 Current Language Scope

The initial implementation of Citu supports:

| Supported Features | Not Included in Initial Scope |
|---|---|
| Integer variables | Float and double |
| Variable declarations | Arrays |
| Assignment statements | User-defined functions |
| Arithmetic expressions | Strings |
| If-else statements | Switch statements |
| While loops | For loops |
| Relational comparisons | Logical operators |

The language can be extended in future phases if required.

---

# 4. Data Structures

The compiler will use different data structures to store and process information during its execution.

The main data structures are described below.

## 4.1 Token Structure

The lexical analyzer converts the source code into a sequence of tokens.

Each token will contain the following information:

| Field | Data Type | Description |
|---|---|---|
| token_type | String | Category of the token |
| lexeme | String | Actual text from the source code |
| line | Integer | Source code line number |
| column | Integer | Starting column of the token |

Example token:

```json
{
    "token_type": "KEYWORD",
    "lexeme": "int",
    "line": 2,
    "column": 5
}
```

The lexer will store all generated tokens in an ordered token list.

## 4.2 Token List

The token list stores all tokens generated by the lexical analyzer in their original source-code order.

**Data Structure:** Array / List

Example:

```json
[
    {
        "token_type": "KEYWORD",
        "lexeme": "int",
        "line": 2,
        "column": 5
    },
    {
        "token_type": "IDENTIFIER",
        "lexeme": "i",
        "line": 2,
        "column": 9
    },
    {
        "token_type": "IDENTIFIER",
        "lexeme": "i",
        "line": 3,
        "column": 5
    },
    {
        "token_type": "ASSIGNMENT",
        "lexeme": "medalo",
        "line": 3,
        "column": 7
    },
    {
        "token_type": "INTEGER",
        "lexeme": "10",
        "line": 3,
        "column": 14
    }
]
```

The parser will read this token list instead of directly reading the original source code.

## 4.3 Symbol Table

The symbol table stores information about variables declared in the program.

It will be maintained by the semantic analyzer.

Each symbol table entry will contain:

| Field | Data Type | Description |
|---|---|---|
| name | String | Variable name |
| data_type | String | Variable data type |
| scope | String | Scope in which the variable is declared |
| line | Integer | Declaration line number |
| initialized | Boolean | Whether the variable has been initialized |

Example:

| Name | Data Type | Scope | Line | Initialized |
|---|---|---|---|---|
| i | int | main | 2 | true |
| size | int | main | 3 | true |
| result | int | main | 4 | true |

**Data Structure:** Hash Map / Dictionary

The symbol table will help detect:
- Undeclared variables
- Duplicate declarations in the same scope
- Invalid variable usage
- Type-related errors

## 4.4 Abstract Syntax Tree (AST)

The parser will construct an Abstract Syntax Tree (AST) representing the logical structure of the source program.

The AST removes unnecessary syntactic details and represents the program using nodes.

The following node types will be used:

| Node Type | Description |
|---|---|
| ProgramNode | Represents the complete program |
| BlockNode | Represents a block of statements |
| DeclarationNode | Represents variable declarations |
| AssignmentNode | Represents assignment statements |
| IfNode | Represents conditional statements |
| WhileNode | Represents while loops |
| BinaryOpNode | Represents arithmetic or relational operations |
| IdentifierNode | Represents variable references |
| IntegerNode | Represents integer constants |

**Data Structure:** Tree

The AST will be passed to the semantic analyzer and intermediate code generator.

## 4.5 Error Structure

The compiler will maintain a list of errors generated during different phases.

Each error entry will contain:

| Field | Description |
|---|---|
| phase | Compiler phase where the error occurred |
| error_type | Category of error |
| message | Description of the error |
| line | Source code line |
| column | Source code column |

Example:

```json
{
    "phase": "Semantic Analysis",
    "error_type": "Undeclared Variable",
    "message": "Variable x has not been declared.",
    "line": 5,
    "column": 3
}
```

Errors will be stored in an ordered list.

---

# 5. Intermediate File Format

## 5.1 Overview

The compiler will follow a file-based architecture.

Instead of passing data directly between compiler components through memory, each phase will generate an output file that will be stored in a designated directory.

The next compiler phase will read the generated file and use it as its input.

This approach provides modularity, easier debugging, and independent testing of compiler components.

## 5.2 Proposed Project Folder Structure

The following directory structure will be used:

```text
Citu-Compiler/
│
├── doc/
│   └── Phase1_Design_Document.md
│
├── examples/
│   ├── program1.citu
│   ├── program2.citu
│   └── program3.citu
│
├── input/
│   └── source.citu
│
├── output/
│   │
│   ├── 01_lexer/
│   │   └── tokens.json
│   │
│   ├── 02_parser/
│   │   └── ast.json
│   │
│   ├── 03_semantic/
│   │   ├── symbol_table.json
│   │   └── semantic_result.json
│   │
│   ├── 04_intermediate_code/
│   │   └── intermediate.ir
│   │
│   ├── 05_optimizer/
│   │   └── optimized.ir
│   │
│   └── 06_code_generator/
│       └── target_code.c
│
└── README.md
```

## 5.3 Compiler File Flow

The compiler will process files in the following order:

```text
source.citu
     |
     v
Lexical Analyzer
     |
     v
tokens.json
     |
     v
Syntax Analyzer
     |
     v
ast.json
     |
     v
Semantic Analyzer
     |
     v
symbol_table.json
semantic_result.json
     |
     v
Intermediate Code Generator
     |
     v
intermediate.ir
     |
     v
Code Optimizer
     |
     v
optimized.ir
     |
     v
Code Generator
     |
     v
target_code.c
```

Each phase will read the output of the previous phase from the file system.

If a phase detects an error, the compiler will report the error and prevent invalid input from being passed to subsequent phases.

## 5.4 File Handling Rules

The following rules will be followed throughout the compiler implementation:

1. Every compiler phase will have a designated input and output file.
2. Each phase will read the output generated by the previous phase.
3. Output files will be stored in their respective directories.
4. A phase must complete successfully before its output is passed to the next phase.
5. Previous phase outputs will be retained for debugging and testing.
6. JSON will be used for structured data, while plain text will be used for intermediate and optimized code.
7. Error information will be reported with the corresponding source code location.

---

# 6. Conclusion

This document defines the initial design and specifications of the Citu programming language and its compiler.

It provides three example programs, the lexical and syntactic rules of Citu, the data structures required for compiler implementation, and the file-based intermediate format.

The compiler will be developed incrementally, with each phase implemented and tested independently. The file-based architecture will ensure that the outputs of one phase can be used as inputs for the next phase.

These specifications will serve as the foundation for the subsequent implementation phases of the Citu compiler project.