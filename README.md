[![Build Status](https://github.com/pqrs-org/cpp-duktape/workflows/CI/badge.svg)](https://github.com/pqrs-org/cpp-duktape/actions)
[![License](https://img.shields.io/badge/license-Boost%20Software%20License-blue.svg)](https://github.com/pqrs-org/cpp-duktape/blob/main/LICENSE.md)

# cpp-duktape

A C++ wrapper for Duktape with bounded JavaScript evaluation.

## Requirements

cpp-duktape depends the following classes.

- [duktape](https://github.com/svaarala/duktape-releases/)
- [json](https://github.com/nlohmann/json)
- [pqrs::string](https://github.com/pqrs-org/cpp-string)

## Install

Copy `include` and `src` into your project. Add `include` to the header search paths and compile the three `src/*_wrapper.c` files as C sources. For a standalone checkout, add `vendor/vendor/include` to the header search paths for the other dependencies.

## Refreshing vendored dependencies

Run the following command from the repository root.

```shell
make -C vendor update
```
