# FPGA RAM Mapper

A C++ tool that maps the logical RAMs of a circuit onto the physical memory blocks of an FPGA
(LUTRAM and block RAM) while greedily minimizing estimated chip area.

**Course:** ECE1756, University of Toronto, Fall 2025 (Lab 3: RAM Mapping and RAM Architecture)  
**Author:** Kuan-Yu Chang

## How it works

For each logical RAM in each of the 69 benchmark circuits, the mapper:

1. Tries every physical RAM type in the target architecture, at every legal depth × width configuration.
2. Works out how many blocks are needed in parallel (for width) and in series (for depth), plus
   the extra LUTs for the decoders and multiplexers that series stacking requires.
3. Estimates the total circuit area with that choice and keeps the cheapest one.

Port-mode rules are enforced: LUTRAM cannot implement true dual-port RAMs, and a block RAM's
widest configuration is unavailable in true dual-port mode. With *N* logical RAMs and *M*
physical configurations, the running time is O(N·M); all 69 circuits map in well under a second.

## Repository layout

```
src/       Mapper source (main.cpp, circuit.cpp, circuit.h)
data/      Benchmark inputs: logical RAMs and logic block counts per circuit
results/   Generated mapping and area files (not tracked)
docs/      Lab report (PDF)
tools/     Place the course-provided checker here (not included)
Makefile   Build and example run targets
```

## Build

Requires a C++11 compiler. Run from the repository root:

```bash
make
# or, without make:
g++ -O2 -std=c++11 src/main.cpp src/circuit.cpp -o mapper
```

On Windows, add `-static` if the program crashes or reports a missing DLL at startup; this avoids
picking up another program's MinGW runtime from `PATH`.

## Run

Run from the repository root (`.\mapper` in PowerShell):

| Mode | Architecture | Example |
|---|---|---|
| `1` | Stratix IV-like: LUTRAM + 8 Kbit + 128 Kbit block RAM | `./mapper 1` |
| `2` | One block RAM type, no LUTRAM | `./mapper 2 8192 32 10` |
| `3` | One block RAM type, with LUTRAM | `./mapper 3 8192 32 10` |
| `4` | Two block RAM types, with LUTRAM | `./mapper 4 2 8192 32 10 131072 128 300` |

Modes 2 and 3 take `<size in bits> <max width> <ratio>`. Mode 4 takes `<LUTRAM ratio>` followed by
those three values for each block RAM type. A ratio of 10 means one block RAM per 10 logic blocks.

Each run writes two files to `results/`:

- `mapping_*.txt`: one line per logical RAM with its chosen physical mapping
- `area_mapping_*.txt`: the estimated area of each circuit

## Validating a mapping

With the course checker in `tools/`, `-d` checks against the default Stratix IV-like architecture:

```bash
./tools/checker -d data/logical_rams.txt data/logic_block_count.txt results/mapping_STRATXIV.txt
```

## Report

The [lab report](docs/FPGA_RAM_Mapper_Report.pdf) covers the algorithm, its complexity, and how
block RAM size affects area with and without LUTRAM support. Its checker output and area figures
date from the original submission and may differ from what the current code produces.

## Known limitations

- The mapper allows up to 64 blocks in series, but the checker accepts at most 16, so some
  circuits currently fail validation.
- The area estimate always uses the Stratix IV-like block RAM sizes and ratios, so in modes 2–4
  the mapper's own area figures do not reflect custom block RAM parameters.
