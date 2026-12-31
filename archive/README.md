# Archive

`original/` holds the first version of the mapper, kept for reference. It is not part of the build.

- It is greedy only, and has known bugs: it allows 64 blocks in series where the checker accepts 16,
  prices every custom block RAM as a 128 Kbit one, and writes a RAM type the checker rejects in mode 2.
- `circuit.cpp` also contains `perform_advanced_core_mapper`, an unfinished architecture search that
  was commented out and never used.

Use the code in [`src/`](../src/) instead.
