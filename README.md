# FPGA RAM Mapper

A C++ tool that maps the logical RAMs of a circuit onto the physical memory blocks of an FPGA
(LUTRAM and block RAM) while minimizing estimated chip area, using a greedy pass followed by
simulated annealing.

**Course:** ECE1756, University of Toronto, Fall 2025 (Lab 3: RAM Mapping and RAM Architecture)  
**Author:** Kuan-Yu Chang

## How it works

For each of the 69 benchmark circuits, the mapper:

1. **Lists the options** for every logical RAM: each physical RAM type at each legal depth × width,
   with the blocks needed in parallel (for width) and in series (for depth, at most 16), plus the
   extra LUTs for the decoders and multiplexers that series stacking requires.
2. **Maps greedily**, giving each RAM the option that needs the smallest chip so far.
3. **Refines with simulated annealing**, repeatedly moving a random RAM to another option. This can
   undo early greedy choices. The random seed is fixed, so runs are repeatable.

Chip size is set by whichever resource runs out first: logic blocks, LUTRAM-capable logic blocks, or
any type of block RAM. Port-mode rules are enforced: LUTRAM cannot implement true dual-port RAMs, and
a block RAM's widest configuration is unavailable in true dual-port mode.

All 69 circuits map in about 3 seconds.

### Flowchart

```mermaid
flowchart TD
    A([Start]) --> B[Read logical RAMs and logic block counts]
    B --> C{Arguments valid?}
    C -- no --> X([Print error or usage, exit])
    C -- yes --> D[Build the physical RAM types and their depth × width options]
    D --> E[Take the next circuit]

    subgraph G [Greedy pass]
        F[List the legal options for the next logical RAM] --> F1{Any option?}
        F1 -- yes --> F2[Choose the option needing the fewest logic blocks]
        F2 --> F3{More RAMs?}
        F3 -- yes --> F
    end

    subgraph SA [Simulated annealing]
        H{Moves left, and chip larger<br/>than the original logic?}
        H -- yes --> I[Move a random RAM to a random option]
        I --> J{Cheaper, or accepted<br/>by temperature?}
        J -- yes --> K[Keep the move, and record the mapping if it is the best]
        J -- no --> L[Undo the move]
        K --> H
        L --> H
    end

    E --> F
    F1 -- no --> X2([Print error, exit])
    F3 -- no --> H
    H -- no --> M[Compute chip area from the best mapping]
    M --> N{More circuits?}
    N -- yes --> E
    N -- no --> O[Write mapping and area files, print geometric average]
    O --> P([End])
```

### Stacking block RAMs in series

When a logical RAM is deeper than one physical block, the mapper stacks blocks in series. This
example builds a 512 × 16 RAM from two 4 Kbit blocks configured as 256 × 16. It costs 17 extra LUTs:
1 for the decoder and 16 for the multiplexer.

```mermaid
flowchart LR
    AD["addr[8:0]"] -- "addr[7:0]" --> B0["Block 0<br/>256 × 16"]
    AD -- "addr[7:0]" --> B1["Block 1<br/>256 × 16"]
    AD -- "addr[8]" --> DEC["Decoder<br/>1 LUT"]
    WE[we] --> DEC
    DEC -- we0 --> B0
    DEC -- we1 --> B1
    DI["din[15:0]"] --> B0
    DI --> B1
    AD -- "addr[8]" --> R[Register]
    B0 -- q0 --> M["2:1 multiplexer<br/>16 LUTs"]
    B1 -- q1 --> M
    R -- sel_q --> M
    M --> DO["dout[15:0]"]
```

![Timing diagram of two block RAMs in series](docs/timing_series_stacking.svg)

Bit 8 of the address steers each write to one block. On a read, both blocks respond one cycle later
and the registered bit 8 selects the output, so the multiplexer adds delay after the block RAM. The
waveform is illustrative, not simulated: the mapper models the area of this logic, not its delay.

## Results

Geometric average area over the 69 circuits, in minimum-width transistor areas. Every mapping passes
the course checker, and the mapper's own area figures match the checker's.

| Architecture | Mapper | Area | Change |
|---|---|---|---|
| Stratix IV-like (8K + 128K, half of LBs support LUTRAM) | Greedy (original submission) | 2.147e8 | – |
| Stratix IV-like | Greedy + annealing | 2.033e8 | −5.3% |
| One block RAM: 8K × 16 wide, ratio 7; 1 in 5 LBs support LUTRAM | Greedy + annealing | 1.939e8 | −9.7% |
| **Two block RAMs: 4K × 16 wide, ratio 10, and 32K × 32 wide, ratio 40; 1 in 5 LBs support LUTRAM** | Greedy + annealing | **1.915e8** | **−10.8%** |

The last two architectures come from an automated search over block RAM size, width and ratio and the
share of LUTRAM. They were tuned on these same circuits: when the search saw only half of them, the
two-block-RAM architecture it found saved about 4% over Stratix IV on the other half (estimated from
lower bounds, with the mapper held equal). The model covers area only, not delay or routing.

### One block RAM type

| Block RAM | Without LUTRAM: width, ratio | Area | With LUTRAM (1 in 2 LBs): width, ratio | Area |
|---|---|---|---|---|
| 1 Kbit | 4, 1 | 2.498e8 | 2, 1 | 2.385e8 |
| 2 Kbit | 16, 2 | 2.347e8 | 8, 2 | 2.180e8 |
| 4 Kbit | 16, 4 | 2.172e8 | 16, 4 | **2.064e8** |
| 8 Kbit | 32, 6 | **2.141e8** | 32, 6 | 2.088e8 |
| 16 Kbit | 32, 8 | 2.215e8 | 32, 8 | 2.106e8 |
| 32 Kbit | 64, 12 | 2.427e8 | 64, 15 | 2.165e8 |
| 64 Kbit | 64, 16 | 2.841e8 | 64, 30 | 2.221e8 |
| 128 Kbit | 128, 25 | 3.519e8 | 64, 40 | 2.502e8 |

Blocks of 4–8 Kbit are the most area-efficient; larger ones waste capacity on these circuits.

## Repository layout

```
src/       Mapper source (main.cpp, circuit.cpp, circuit.h)
data/      Benchmark inputs: logical RAMs and logic block counts per circuit
results/   Generated mapping and area files (not tracked)
docs/      Lab report (PDF) and timing diagram
tools/     Place the course-provided checker here (not included)
archive/   Original greedy-only version, for reference (not built)
Makefile   Build and example run targets
```

### Code structure

```mermaid
flowchart LR
    subgraph IN [data/]
        LR[logical_rams.txt]
        LB[logic_block_count.txt]
    end

    subgraph MAIN [main.cpp]
        M["main()<br/>arguments and mode"]
        PI["parse_input_file()"]
        OM["output_mapping_result()"]
        OA["output_my_area()"]
    end

    subgraph CIR [circuit.cpp]
        CR["construct_resource()"]
        PM["perform_basic_circuit_mapper()<br/>greedy + annealing"]
        LC["list_candidates()"]
        SL["stacking_luts()"]
        RL["required_lbs()"]
        CA["chip_area()"]
    end

    subgraph OUT [results/]
        MF[mapping_*.txt]
        AF[area_mapping_*.txt]
    end

    CK[Course checker]

    LR --> PI
    LB --> PI
    PI -- "circuits, logicRam" --> PM
    M -- input_config --> CR
    CR -- "resource list" --> PM
    PM -. calls .-> LC
    LC -. calls .-> SL
    PM -. calls .-> RL
    PM -. calls .-> CA
    PM -- mappedRam --> OM
    PM -- "circuit area" --> OA
    OM --> MF
    OA --> AF
    MF --> CK
```

Solid arrows are data; dotted arrows are function calls.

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
| `3` | One block RAM type, with LUTRAM | `./mapper 3 8192 32 10` or `./mapper 3 8192 16 7 5` |
| `4` | Two block RAM types, with LUTRAM | `./mapper 4 5 4096 16 10 32768 32 40` |

Modes 2 and 3 take `<size in bits> <max width> <ratio>`; mode 3 also accepts an optional
`<LUTRAM ratio>` (default 2). Mode 4 takes `<LUTRAM ratio>` followed by the three values for each
block RAM type. A block RAM ratio of 10 means one block RAM per 10 logic blocks. A LUTRAM ratio of 5
means one in 5 logic blocks supports LUTRAM.

Each run writes two files to `results/`:

- `mapping_*.txt`: one line per logical RAM with its chosen physical mapping
- `area_mapping_*.txt`: the estimated area of each circuit

## Validating a mapping

With the course checker in `tools/`, `-d` checks against the default Stratix IV-like architecture:

```bash
./tools/checker -d data/logical_rams.txt data/logic_block_count.txt results/mapping_STRATXIV.txt
```

For other architectures, describe each block RAM with `-b <size> <max width> <ratio> 1`. If LUTRAM is
used, add `-l <A> 1`, where `A` is the LUTRAM ratio minus one:

```bash
./tools/checker -l 4 1 -b 4096 16 10 1 -b 32768 32 40 1 data/logical_rams.txt \
    data/logic_block_count.txt results/mapping_MBWITHLUTRAM_5_4096_16_10_32768_32_40.txt
```

## Report

The [lab report](docs/FPGA_RAM_Mapper_Report.pdf) is the original course submission and describes the
greedy mapper only. **Its Tables 1 and 2 are incorrect:** the areas are far too high, and the
conclusion that larger block RAMs are always better does not hold. The mapper priced every custom
block RAM as a 128 Kbit one. Use the results above instead.

## Known limitations

- Only area is modelled. Deeper series stacking with small block RAMs may cost speed.
- Each physical block holds one logical RAM; packing two small RAMs into one block is not attempted.
- Annealing is a heuristic. For the Stratix IV-like architecture, the result is about 2% above a
  computed lower bound.
