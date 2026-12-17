# crested

**CR**T + **ST**D lol. custom crt + std for windows, x64 + x86 user mode and x64 kernel mode, no msvc crt and no stl

btw this readme is written by ai cuz im lowkey lazy to write

## backstory

since i started with windows internals i always wanted my own crt(which i did) + std(which is what i did 2/3 years ago but failed miserably), never did it tho so i just vibecoded it for fun and it got way bigger than planned, kernel runtime, pe parser, regex, threading and a import resolver that walk the peb so the exe can have no import table at all. red teamers might have a use for it, small bins + no runtime dlls. theres plenty of projects like this and this one isnt perfect

## whats inside

- `Crt` startup, heap, sse2/avx2 asm `memcpy`/`strlen`, `printf` family, float text, math, string funcs, `qsort`, `errno`, `thread_local`, cfg
- `Std` `Vector`, `String`, `Span`, `Optional`, algorithms, `Regex`, threading
- `Nt` + `Pe` peb walking, exports with forwarders + api sets, `Pe/NoImports.h`
- `Io` files + registry over nt native calls

ideal if u care about file size, the linker only pull what u use so bins shrink a LOT. my vector + sort + printf test went from 155 KB with msvc `/MT` to 22.5 KB, 32 KB with no import table at all

## build

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl
cmake --build build
```

msvc, clang-cl, clang++ or mingw gcc ( needs `llvm-ml64` ). wdk installed -> x64 also gives `KernelRuntime.lib`

link ur program with `/NODEFAULTLIB /ENTRY:mainCRTStartup Std.lib Crt.lib kernel32.lib`, for drivers use `KernelRuntime.lib` + `/ENTRY:CrtDriverEntry`

## limits

no exceptions, no rtti, no iostreams, no `fopen`, no x86 kernel. kernel side isnt tested on a real box yet so use a vm. use it only on stuff ur allowed to test (something we can work on)

## credits
- my friend creep
- zypherion technologies (www.zypherion.tech)