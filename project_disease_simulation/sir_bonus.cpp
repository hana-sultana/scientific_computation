#include <Eigen/Dense>
#include <iostream>

#referencethelecture 

using namespace Eigen;

const int state_size = 3;

Matrix<double, state_size, state_size> make_rate_matrix(double susceptible_fraction,
                                                       double transmission_rate,
                                                       double recovery_rate) {
    double infection_coefficient = transmission_rate * susceptible_fraction;
    Matrix<double, state_size, state_size> rates =
        Matrix<double, state_size, state_size>::Zero();
    // Each derivative is proportional to entry 1, the infected fraction.
    rates(0, 1) = -infection_coefficient;
    rates(1, 1) = infection_coefficient - recovery_rate;
    rates(2, 1) = recovery_rate;
    return rates;
}

// The three entries of the vector are susceptible, infected, and recovered.
Vector<double, state_size> take_euler_step(Vector<double, state_size> current,
                                         double transmission_rate, double recovery_rate,
                                         double step_size) {
    auto rates = make_rate_matrix(current(0), transmission_rate, recovery_rate);
    Vector<double, state_size> derivative = rates * current;
    return current + step_size * derivative;
}

Vector<double, state_size> run_euler(Vector<double, state_size> current,
                                    double transmission_rate, double recovery_rate,
                                    double step_size, int step_count) {
    for (int step = 0; step < step_count; ++step) {
        current = take_euler_step(current, transmission_rate, recovery_rate, step_size);
    }
    return current;
}

int main() {
    // These fixed numbers define a dimensionless classroom example.
    double transmission_rate = 0.4;
    double recovery_rate = 0.2;
    double final_time = 20.0;
    Vector<double, state_size> starting_fractions(0.99, 0.01, 0.0);
    double fine_step_size = 1.0 / 512.0;
    int fine_step_count = static_cast<int>(final_time / fine_step_size);
    auto fine_result = run_euler(starting_fractions, transmission_rate,
                                 recovery_rate, fine_step_size, fine_step_count);

    std::cout << "Exercise 49.10, Euler step sizes at a fixed end time\n";
    std::cout << "dt,infected_at_end,l1_difference_from_fine_run,total\n";
    std::cout << std::fixed;
    std::cout.precision(8);
    double step_sizes[] = {1.0, 0.5, 0.25, 0.125};
    double total_tolerance = 1.0e-12;
    double previous_difference = 1.0;
    for (double step_size : step_sizes) {
        int step_count = static_cast<int>(final_time / step_size);
        auto result = run_euler(starting_fractions, transmission_rate,
                                recovery_rate, step_size, step_count);
        double total_fraction = result.sum();
        double difference_from_fine_run = (result - fine_result).cwiseAbs().sum();
        bool total_is_one = total_fraction >= 1.0 - total_tolerance &&
                            total_fraction <= 1.0 + total_tolerance;
        if (!total_is_one || !(difference_from_fine_run < previous_difference)) {
            std::cout << "CHECK FAILED: Conservation or convergence check failed.\n";
            return 1;
        }
        previous_difference = difference_from_fine_run;
        std::cout << step_size << ',' << result(1) << ','
                  << difference_from_fine_run << ',' << total_fraction << '\n';
    }

    std::cout << "Exercise 49.11, eigenvalues and the first Euler step\n";
    std::cout << "initial_susceptible,growth_eigenvalue,change_in_infected\n";
    double susceptible_threshold = recovery_rate / transmission_rate;
    double susceptible_fractions[] = {0.25, 0.75};
    for (double starting_susceptible : susceptible_fractions) {
        // At zero infection, the rate matrix is also the Jacobian.
        auto jacobian = make_rate_matrix(starting_susceptible, transmission_rate, recovery_rate);

        EigenSolver<Matrix<double, state_size, state_size>> solver(jacobian, false);
        if (solver.info() != Success) {
            std::cout << "CHECK FAILED: Eigen could not find the eigenvalues.\n";
            return 1;
        }
        auto eigenvalues = solver.eigenvalues();
        // Two eigenvalues are zero, so their sum is the growth eigenvalue.
        double growth_eigenvalue = eigenvalues.sum().real();

        double starting_infected = 0.01;
        Vector<double, state_size> before_step(starting_susceptible, starting_infected,
                                              1.0 - starting_susceptible - starting_infected);
        auto after_step = take_euler_step(before_step, transmission_rate, recovery_rate, 0.5);
        double infected_change = after_step(1) - before_step(1);
        bool growth_expected = starting_susceptible > susceptible_threshold;
        if ((infected_change > 0.0) != growth_expected ||
            (growth_eigenvalue > 0.0) != growth_expected) {
            std::cout << "CHECK FAILED: The eigenvalue or Euler update disagrees with the threshold.\n";
            return 1;
        }
        std::cout << starting_susceptible << ',' << growth_eigenvalue << ',' << infected_change << '\n';
    }
    std::cout << "All mathematical checks passed.\n";


}
