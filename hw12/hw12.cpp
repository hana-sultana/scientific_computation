#include <Eigen/Dense>
#include <algorithm>
#include <cmath>
#include <print>
#include <sstream>

using Eigen::Index;
using Eigen::MatrixXd;
using Eigen::PartialPivLU;
using Eigen::VectorXd;



double max_difference(const VectorXd& x, const VectorXd& y) {
    double difference = 0.0;
    for (Index i = 0; i < x.size(); ++i) {
        difference = std::max(difference, std::abs(x(i) - y(i)));
    }
    return difference;
}

// Exercise 2, Jacobi using indices
VectorXd jacobi_indexed(const MatrixXd& A, const VectorXd& rhs,
                        const VectorXd& x) {
    VectorXd next(A.rows());
    for (Index i = 0; i < A.rows(); ++i) {
        double sum = 0.0;
        for (Index j = 0; j < A.cols(); ++j) {
            if (i != j) {
                sum += A(i, j) * x(j);
            }
        }
        next(i) = (rhs(i) - sum) / A(i, i);
    }
    return next;
}





// Exercise 2, Jacobi using Eigen block()
VectorXd jacobi_block(const MatrixXd& A, const VectorXd& rhs,
                      const VectorXd& x) {
    VectorXd next(A.rows());
    for (Index i = 0; i < A.rows(); ++i) {
        double sum = 0.0;
        // Use the parts of the row on either side of the diagonal.
        if (i > 0) {
            sum += (A.block(i, 0, 1, i) * x.block(0, 0, i, 1))(0, 0);
        }
        const Index start = i + 1;
        const Index count = A.cols() - start;
        if (count > 0) {
            sum += (A.block(i, start, 1, count)
                    * x.block(start, 0, count, 1))(0, 0);
        }
        next(i) = (rhs(i) - sum) / A(i, i);
    }
    return next;
}






// Exercise 2, optional range-based version
VectorXd jacobi_range(const MatrixXd& A, const VectorXd& rhs,
                      const VectorXd& x) {
    VectorXd next(A.rows());
    for (Index i = 0; i < A.rows(); ++i) {
        double sum = 0.0;
        Index j = 0;
        for (const auto& value : x) {
            if (i != j) {
                sum += A(i, j) * value;
            }
            ++j;
        }
        next(i) = (rhs(i) - sum) / A(i, i);
    }
    return next;
}

int main() {
    const int sizes[] = {5, 10, 20};
    const double dominance_factors[] = {1.1, 1.5, 2.0};
    const double tolerance = 1.0e-10;
    bool passed = true;





    
    for (int size : sizes) {
        for (double dominance : dominance_factors) {
            MatrixXd A(size, size);
            VectorXd x_true(size);

            for (Index i = 0; i < size; ++i) {
                double row_sum = 0.0;
                for (Index j = 0; j < size; ++j) {
                    if (i != j) {
                        A(i, j) = i + j;
                        row_sum += std::abs(A(i, j));
                    }
                }
                A(i, i) = dominance * row_sum;
                x_true(i) = i;
            }

            const VectorXd rhs = A * x_true;
            std::println("\nMatrix size = {}, dominance factor = {:.1f}", size, dominance);

            // Exercise 2
            VectorXd indexed = VectorXd::Zero(size);
            VectorXd blocked = indexed;
            VectorXd ranged = indexed;
            int steps = 0;
            double error = max_difference(indexed, x_true);
            double block_difference = 0.0;
            double range_difference = 0.0;









	    while (error > tolerance && steps < 10000) {
                indexed = jacobi_indexed(A, rhs, indexed);
                blocked = jacobi_block(A, rhs, blocked);
                ranged = jacobi_range(A, rhs, ranged);
                ++steps;

                error = std::max({max_difference(indexed, x_true),
                                  max_difference(blocked, x_true),
                                  max_difference(ranged, x_true)});
                block_difference = std::max(block_difference,
                                            max_difference(indexed, blocked));
                range_difference = std::max(range_difference,
                                            max_difference(indexed, ranged));

                if (size == sizes[0] && dominance == dominance_factors[0]
                    && steps <= 5) {
                    // Use Eigen's stream output to turn the vector into text.
                    std::ostringstream row;
                    row << indexed.transpose();
                    std::println("  Jacobi step {}  {}", steps, row.str());
                }
            }

            std::println("  Jacobi steps = {}", steps);
            std::println("  Jacobi max error = {:.3e}", error);
            std::println("  Indexed vs. block = {:.3e}", block_difference);
            std::println("  Indexed vs. range = {:.3e}", range_difference);








	    
            passed = passed && error <= tolerance
                     && block_difference <= 1.0e-12
                     && range_difference <= 1.0e-12;

            //
            const VectorXd x_inverse = A.inverse() * rhs;
            const PartialPivLU<MatrixXd> lu(A);
            const VectorXd x_lu = lu.solve(rhs);

            std::println("  Inverse max error = {:.3e}", max_difference(x_inverse, x_true));
            std::println("  LU max error = {:.3e}", max_difference(x_lu, x_true));
        }
    }

    return passed ? 0 : 1;
}
