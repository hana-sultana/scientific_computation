# Contact Patterns and Vaccination in a Classroom Disease Simulation

Hana Sultana · COE 322 Scientific Computation

This project uses a C++ classroom model to compare no contact, grid-neighbor contact, and random contact. The experiments track outbreak duration and the share of initially susceptible people who stay healthy.

- [`code/`](code/) contains the source files, CMake configuration, and bonus runner.
- [`write_up/`](write_up/) contains the report PDF.

Run the following commands from the `project_disease_simulation` folder.

```bash
cmake -S code -B build -DBUILD_BONUS=ON
cmake --build build
(
  cd build
  OMP_NUM_THREADS=4 ctest --output-on-failure
)
```

With the bonus option enabled, CTest runs six checks. Set `-DBUILD_BONUS=OFF` to build and test the three main programs.

## View the simulation output

```bash
(
  cd build
  printf '50\n' | ./population
  ./sir_bonus
)
```

The `50` sets the vaccination percentage for the interactive neighbor example. The program also runs the random-contact parameter sweep and saves `build/random_results.csv`. The Eigen bonus prints the Euler step-size and eigenvalue results.

