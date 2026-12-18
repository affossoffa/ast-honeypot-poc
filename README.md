# AST-Based Honeypot PoC

## Overview

A proof of concept extending a C compiler with AST-based function call rewriting for source-code-based honeypot research.

## Key Features

- Abstract Syntax Tree construction and traversal
- Semantic analysis and function signature checking
- AST-level function call rewriting
- Decoy responses and request logging
- Assembly code generation and execution

## Experimental Results

| | Before | After |
|---|---|---|
| Function Call | get_status(10) | mock_status(10) |
| Return Value | 110 | 0 |
| Request Logging | None | Request: 10 |
| Execution | Success | Success |

## Future Research

- Attack surface identification through AST analysis
- Automated decoy code insertion
- Semantic consistency validation
- Stateful honeypot generation

## Limitations

The current prototype replaces a specific function call with a predefined mock function. Automated honeypot generation remains a future research objective.
