# Credits and sources

Things this project leans on that it did not produce. Add to it when you use something new: a release with symbols, another
project's source, format documentation.

## Tools

- [decomp-template-msvc](https://github.com/opensagadev/decomp-template-msvc): this repository started as a copy of it. Its
  layout, checks and documentation come from [lij1](https://github.com/opensagadev/lij1),
  [saga-pc](https://github.com/opensagadev/saga-pc) and [lb1](https://github.com/wasdhjklxyz/lb1).
- [decomp-tools](https://github.com/opensagadev/decomp-tools): the matching tools and the compiler notes, written for
  saga-pc and lb1.
- [wibo](https://github.com/decompals/wibo) (decompals) runs the compiler; Ghidra (NSA) and
  [reccmp](https://github.com/isledecomp/reccmp) (isledecomp) are good for reading the original.

## Source and names

- [matohero](https://github.com/ChristopherJMiller/matohero) (Christopher Miller, GPL-3.0): the decompilation of BIONICLE
  Heroes, which was built on the same engine with the same generation of compiler. Files that come from it say so at the top.
- [saga-pc](https://github.com/opensagadev/saga-pc) (GPL-3.0): the next game on the engine.
- bonkle: opensaga's own decompilation of BIONICLE Heroes for the PlayStation 2 (not public yet), whose debug information
  has the engine's own names of functions, types and members.
- The names in `config/confirmed.txt`: a function of matohero or saga-pc compiles to exactly the code at that one address,
  and the Mac version of LEGO Star Wars II has a function of the same name.
