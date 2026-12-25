# Kozmos


[![NO AI](https://www.aihonestybadge.com/badges/no-ai-large.svg)](https://www.aihonestybadge.com)

![memory-safe](https://img.shields.io/badge/memory--safe-YES-brightgreen?style=for-the-badge)

## How to build

This project uses [`nob.h`](https://github.com/tsoding/nob.h/) as the build system

Follow the below steps to build the project

> [!NOTE]
> The project is compiled using the [`safe-c`](https://safe-c-project.github.io/) compiler for memory-safety. So if you want a memory-safe program install that compiler.

```bash
clang nob.c -o nob     # gcc is also fine
./nob                  # Builds the project
./build/kozmos         # Run the project
```

To remove the build artifacts

```bash
./nob clean            # Deletes the build folder
```

## References

1. [`ncurses` HOWTO](https://tldp.org/HOWTO/NCURSES-Programming-HOWTO/index.html)
