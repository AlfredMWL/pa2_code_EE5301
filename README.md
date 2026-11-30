# FastPlace Phase 2

This C++17 program implements the assignment's simplified analytic placement
flow through Phase 2. It builds the sparse quadratic system, solves the x/y
systems with conjugate gradient, applies 5x5-grid spreading, and repeats the
spread/reoptimization step ten times.

## Build and run

Run these commands from this directory. The only Phase 2 outputs are:

- `<benchmark>_pre_spreading.txt`
- `<benchmark>_post_spreading.txt`
- `<benchmark>_wire_length.txt`

```sh
make
./suraj_parser toy01
```

The benchmarks currently included here can be run the same way:

```sh
./suraj_parser toy02
./suraj_parser ibm01
./suraj_parser ibm03
```

To create benchmark-prefixed visualization files after a run:

```sh
make visualize BASE=toy02
```

This writes `toy02_visualizer_plot.png`,
`toy02_pre_spreading.svg`, and `toy02_post_spreading.svg`.

Running `python3 visualizer.py` with no arguments also works when exactly one
benchmark pre-spreading file is present. It writes `visualizer_plot.png`,
`pre_spreading.svg`, and `post_spreading.svg`.

Each run of `suraj_parser` writes `<benchmark>_pre_spreading.txt`,
`<benchmark>_post_spreading.txt`, and `<benchmark>_wire_length.txt`. The
executable accepts a benchmark basename without
extensions and expects its `.net`, `.are`, and `.kiaPad` inputs in the
current directory.

## Method and assumptions

The implementation follows the assignment's simplified assumptions rather
than reproducing the complete FastPlace paper: star-model hyperedges, the
specified quadratic wirelength formulation, 5x5 spreading, alpha values of
0.8, and fixed I/O-pad coordinates. It does not implement the paper's full
nonlinear density model or global-placement machinery. Spreading assigns
cells to grid bins and directs cells in overfull bins toward the nearest
initially underfilled bins. For larger designs, the spreading force is
normalized by target bin occupancy and movable coordinates are clipped to
the chip boundary to keep the simplified update bounded.

Wirelength is the square root of the weighted sum of squared lengths on
negative-Q edges between movable variables, following the assignment hint;
fixed-pad connections are excluded. The initial placement reported as
“before spreading” is the CG solution of the unspread quadratic system, not
the all-cells-at-center initial guess.

The conjugate-gradient solver stops when its residual tolerance is met
(`1e-8`) and fails after 2000 iterations. This is solver convergence only:
the placement controller does not use a wirelength convergence stop and
always runs all ten spreading iterations. Therefore a plateau or oscillation
in the recorded wirelength does not end the run early.

For toy01, the unspread result is `1.94015`, matching the checklist example.
The current deterministic nearest-bin update gives approximately `2.2814`
after its first iteration, compared with the checklist's optional reference
`2.29892`. The small difference reflects the specific grid-boundary
assignment and tie-breaking used here; it is not forced by a hard-coded
wirelength value. The program still records the first result and completes
all ten iterations.

## Source modules

- `net_model` and `matrix_assembler` translate parser hyperedges into the
  weighted star model and assemble the sparse system.
- `system_builder` and `sparse_matrix` own the placement problem and sparse
  matrix operations.
- `cg_solver` solves each coordinate system; `grid_spreading` computes
  density-balancing forces; `iteration_controller` coordinates Phase 2.
- `phase2_io` exports the pre-spreading, post-spreading, and wirelength text data.
