# SpongeBob language — draft

SpongeBob is the planned native programming language for SpongeOS.

- Source extension: `.spc` (SpongeBobCode).
- Compiled application extension: `.spa` (SpongeBobApplication).
- This document records the syntax decisions discussed so far. Other features remain proposals until agreed and implemented.

## Functions

Use `Func` to declare a function and `Fim` to close it:

```spc
Func Saudacao()
    Escrever("Ola!")
Fim
```

## Variables

Variables use direct assignment:

```spc
nome = "Henri"
idade = 15
```

## Conditions

Use `Se` for the condition and `Então` for the alternative branch:

```spc
Se idade >= 18
    Escrever("Maior de idade")
Então
    Escrever("Menor de idade")
Fim
```

## Planned features (not implemented)

- Numbers, text, booleans, and lists.
- Arithmetic and comparison operators.
- Function parameters and return values.
- Loops and repetition.
- Modules and standard libraries.
- Compiler errors with line and column.
- Desktop UI and event APIs.

## Compiler plan

1. Lexer and tokens.
2. Parser and syntax tree.
3. Semantic validation.
4. Code generation for the SpongeOS runtime.
5. Packaging as `.spa`.
6. Native `.spa` application loader.

The compiler and runtime do not exist yet. A `.spc` file is source code, not an executable at this stage.
