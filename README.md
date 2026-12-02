Fastplace ReadMe

Commands:
```sh
make
./suraj_parser toy01
./suraj_parser toy02
./suraj_parser ibm01
./suraj_parser ibm03
python3 visualizer.py

To visualize only one benchmark, you can pass its folder name:

python3 visualizer.py toy02
The Command create these files within the folder associated with benchmarks

- `pre_spreading.txt`
- `post_spreading.txt`
- `wire_length.txt`
- `visualizer_plot.png`


The executable accepts a benchmark basename without extensions and expects its
`.net`, `.are`, and `.kiaPad` input files in the current directory. The PNG
placement panels and wirelength chart are laid out in separate regions.

## Method and assumptions

This project follows the assumptions given in the assignment, anncouments, the added
`Goals_pa2_code_FastPlace` hints and not the full Fastplace Paper:

- Movable cells have 1×1 dimensions. The chip extent includes the maximum pad
  coordinate plus one cell dimension; the 5×5 grid covers this region. Each
  movable cell is assigned to one bin, and pads remain fixed.
- Two-pin nets use their net weight `W`. A degree-`k` hyperedge uses a star
  auxiliary node with edge weight `kγW`, where `γ = 1/(k-1)`. This produces a
  sparse symmetric Q matrix and x/y constant vectors, including grounded
  fixed-pad terms.
- The initial coordinates are solved independently for x and y from
  `Qx = -dx` and `Qy = -dy`, using conjugate gradient. The initial guess is
  the chip center.
- Each of ten spreading iterations computes cell-count bin occupancy, assigns
  cells from overfull bins to the nearest underfilled bins. For each target,
  the cell coordinate is first shifted using
  `x_new = x + 0.8(x_target - x)` and
  `y_new = y + 0.8(y_target - y)`. The same occupancy snapshot is used for
  both axes. The resulting shifts are then applied as density-normalized
  spreading terms on the right-hand sides, and Q is solved again for x and y.
  The solver result is the iteration's final placement.
- Wirelength is `sqrt(sum(-Q[i,j] * ((xi-xj)^2 + (yi-yj)^2)))` over each
  negative off-diagonal Q entry once. This includes movable solver variables
  such as star nodes and excludes fixed-pad connections, following the
  Goals appendix's Q-matrix procedure. It is a weighted squared-Euclidean
  metric, not HPWL.
- The CG residual tolerance is `1e-8`, with a 2000-iteration limit.

On toy01, the current code reports `1.94014750357` before spreading, matching
the reference `1.94015`. Its first iteration reports `2.28140083368`, about
`0.76%` below the reference `2.29892`. This remaining difference is in the
spreading result, not initial Q construction: the goals specify nearest
underfilled-bin movement but do not fully define bin occupancy thresholds,
target-coordinate selection, or tie-breaking. The implementation uses
fractional average occupancy, Manhattan distance between bins, row-major
tie-breaking, and destination-bin centers. Matching the reference exactly
requires the course's specific choice for those details; the output values
are calculated, not hard-coded.

## File guide

| Files
| Makefile: Builds the C++17 placement executable and removes build artifacts.
| `Goals.txt` | Assignment requirements, modeling assumptions, and reference values. |
| `config.h` | Centralizes the placement, spreading, and solver parameters. |
| `main.cpp` | Validates the benchmark name and runs parsing, placement, and output writing. |
| `suraj_parser.cpp/h` | Parse benchmark inputs and expose the parsed net, node, and pad data. |
| `system_builder.cpp/h` | Build the placement problem, node data, and chip bounds from parser data. |
| `net_model.cpp/h` | Convert nets into weighted two-pin or star-model connections. |
| `matrix_assembler.cpp/h` | Assemble the sparse quadratic matrix and identify ungrounded nodes. |
| `sparse_matrix.cpp/h` | Store the quadratic matrix sparsely and provide matrix lookup operations. |
| `placement.cpp/h` | Represent placements, initialize coordinates, and calculate wirelength. |
| `cg_solver.cpp/h` | Solve coordinate systems with diagonally preconditioned conjugate gradient. |
| `grid_spreading.cpp/h` | Assign cells to grid bins and compute damped spreading shifts. |
| `iteration_controller.cpp/h` | Run initial placement and repeated spreading/re-solve iterations. |
| `phase2_io.cpp/h` | Write the pre-spreading, post-spreading, and wirelength outputs. |
| `debug.cpp/h` | Provide optional diagnostic logging for placement systems. |
| `visualizer.py` | Reads benchmark outputs and writes each `visualizer_plot.png`. |
| `png_renderer.py` | Provides the dependency-free canvas and PNG writer used by the visualizer. |
| `plot_placement.py` | Legacy Phase 1 CSV-to-SVG plotting utility, not used by the Phase 2 workflow. |
Chat Transcripts Phase 1/2: The prompts used to code the project
Other files have been provided as inputs and parsers. 

The `.net`, `.are`, and `.kiaPad` files are benchmark inputs. Each benchmark
output folder contains `pre_spreading.txt` (initial placement),
`post_spreading.txt` (final placement), `wire_length.txt` (initial and
per-iteration wirelength), and `visualizer_plot.png` (placement and
wirelength visualization).
