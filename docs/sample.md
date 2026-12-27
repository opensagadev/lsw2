# The sample game

`res/orig/hello.exe` greets everyone it is told to, and prints a checksum. `src/hello/` is its decompilation, with one function
missing. `make init` deletes all of it, this page too.

## The exercise

```sh
make match                          # 4 functions match
make next                           # what is left
make brief FUNC=0x004010f0          # who calls it, and what stands around it
make new FUNC=0x004010f0            # shows its code, and leaves a TODO in src/hello/text.cpp
```

`src/hello/text.h` already declares it, because `main` calls it: `unsigned int Checksum(const char *text)`. Write it where the
TODO is, then:

```sh
tools/decomp.py symbols --set 0x004010f0 Checksum
make match FUNC=0x004010f0          # until it says matched
make proof                          # 5 functions matched, 100%
make link                           # with nothing missing, the program works:
wibo build/hello.exe Ada
```

<details>
<summary>The solution</summary>

`shl esi, 5` and `add esi, eax` are a multiplication by 33, and 0x1505 is 5381: this is the well-known djb2 hash.

```cpp
unsigned int Checksum(const char *text) {
    unsigned int sum = 5381;
    while (*text != '\0') {
        sum = sum * 33 + *text;
        text++;
    }
    return sum;
}
```

</details>

## How it was built

From the same source with the compiler that `make setup` gets, and the flags in `tools/match.py`, except `/Z7`. The objects
were linked in the order main, greeting, text:

```sh
link.exe /out:hello.exe /opt:ref /opt:noicf /subsystem:console main.obj greeting.obj text.obj libcmt.lib kernel32.lib
```
