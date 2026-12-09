# Contact Patterns and Vaccination in a Classroom Disease Simulation



Hana Sultana · COE 322 Scientific Computation

This project uses a C++ classroom model to compare no contact, grid-neighbor contact, and random contact. The experiments track outbreak duration and the share of initially susceptible people who stay healthy.

- [Project write-up (PDF)](Disease_Simulation_Write_up.pdf)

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

