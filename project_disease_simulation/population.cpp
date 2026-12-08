#include "infect.hpp"

#include <fstream>
#include <iostream>
#include <random>
#include <vector>

class PopulationCounts {
public:
    int susceptible = 0;
    int sick = 0;
    int recovered = 0;
    int vaccinated = 0;
};









class Population {
public:
    Population(int side)
        : side_(side), people_(side, std::vector<Person>(side)) {}

    Person& person_at(int row, int column) {
        return people_.at(row).at(column);
    }

    bool random_infection(Disease& disease, int count, std::default_random_engine& generator) {
        std::vector<int> positions = pick_susceptible_positions(count, generator);
        if (static_cast<int>(positions.size()) != count) {
            return false;
        }
        for (int position : positions) {
            person_at(position / side_, position % side_).start_illness(disease);
        }
        return true;
    }
















    bool random_vaccination(int count, std::default_random_engine& generator) {
        std::vector<int> positions = pick_susceptible_positions(count, generator);
        if (static_cast<int>(positions.size()) != count) {
            return false;
        }
        for (int position : positions) {
            person_at(position / side_, position % side_).vaccinate();
        }
        return true;
    }

    void one_more_day() {
        for (std::vector<Person>& row : people_) {
            for (Person& person : row) {
                person.one_more_day(1);
            }
        }
    }

    void one_more_day_with_neighbors(std::default_random_engine& generator) {
        // Save the starting grid and advance the countdowns already in progress.
        std::vector<std::vector<Person>> start_of_day = people_;
        one_more_day();

        for (int row = 0; row < side_; ++row) {
            for (int column = 0; column < side_; ++column) {
                Person& source = start_of_day[row][column];
                if (!source.is_infected()) {
                    continue;
                }

                if (row > 0) {
                    person_at(row - 1, column).contact(source, generator);
                }
                if (row + 1 < side_) {
                    person_at(row + 1, column).contact(source, generator);
                }
                if (column > 0) {
                    person_at(row, column - 1).contact(source, generator);
                }
                if (column + 1 < side_) {
                    person_at(row, column + 1).contact(source, generator);
                }
            }
        }
    }

    void one_more_day_with_random_contacts(int contacts, std::default_random_engine& generator) {
        std::vector<std::vector<Person>> start_of_day = people_;
        one_more_day();
        int size = side_ * side_;
        if (size < 2) {
            return;
        }

        std::uniform_int_distribution<int> choose_person(0, size - 2);
        for (int position = 0; position < size; ++position) {
            Person& source = start_of_day[position / side_][position % side_];
            if (!source.is_infected()) {
                continue;
            }

            for (int contact_number = 0; contact_number < contacts; ++contact_number) {
                int target = choose_person(generator);
                // Skip the source person's own position.
                if (target >= position) {
                    ++target;
                }
                person_at(target / side_, target % side_).contact(source, generator);
            }
        }
    }

    PopulationCounts counts() {
        PopulationCounts total;
        for (std::vector<Person>& row : people_) {
            for (Person& person : row) {
                if (person.is_infected()) {
                    ++total.sick;
                } else if (person.is_recovered()) {
                    ++total.recovered;
                } else if (person.is_vaccinated()) {
                    ++total.vaccinated;
                } else {
                    ++total.susceptible;
                }
            }
        }
        return total;
    }

    void display() {
        for (std::vector<Person>& row : people_) {
            for (Person& person : row) {
                char symbol = '?';
                if (person.is_infected()) {
                    symbol = '+';
                } else if (person.is_recovered()) {
                    symbol = '-';
                } else if (person.is_vaccinated()) {
                    symbol = 'V';
                }
                std::cout << symbol << ' ';
            }
            std::cout << '\n';
        }
    }

private:
    std::vector<int> pick_susceptible_positions(int count, std::default_random_engine& generator) {
        std::vector<int> available;
        for (int row = 0; row < side_; ++row) {
            for (int column = 0; column < side_; ++column) {
                if (person_at(row, column).is_susceptible()) {
                    available.push_back(row * side_ + column);
                }
            }
        }

        std::vector<int> picked;
        int remaining = static_cast<int>(available.size());
        if (count < 0 || count > remaining) {
            return picked;
        }

        for (int index = 0; index < count; ++index) {
            std::uniform_int_distribution<int> choose(0, remaining - 1);
            int chosen = choose(generator);
            picked.push_back(available[chosen]);

            // Remove this position so each person can be picked only once.
            available[chosen] = available.back();
            available.pop_back();
            --remaining;
        }
        return picked;
    }

    int side_;
    std::vector<std::vector<Person>> people_;
};

bool run_neighbor_example(int side, float probability, int vaccination_percent = 0) {
    std::default_random_engine generator;
    Disease disease;
    if (!disease.set_duration(2) || !disease.set_transfer_probability(probability)) {
        return false;
    }

    Population population(side);
    int size = side * side;
    int vaccinated = size * vaccination_percent / 100;
    if (!population.random_vaccination(vaccinated, generator)) {
        std::cout << "CHECK FAILED: Could not set up vaccination.\n";
        return false;
    }
    if (vaccinated == 0) {
        population.person_at(0, 0).start_illness(disease);
    } else if (vaccinated < size && !population.random_infection(disease, 1, generator)) {
        std::cout << "CHECK FAILED: Could not set up the first sick person.\n";
        return false;
    }

    std::cout << "\nNeighbor test: " << side << " by " << side
              << ", p = " << probability << ", " << vaccinated << " of " << size
              << " vaccinated\n";
    std::cout << "Day 0\n";
    population.display();

    PopulationCounts counts = population.counts();
    int day = 0;
    while (counts.sick > 0) {
        population.one_more_day_with_neighbors(generator);
        counts = population.counts();
        ++day;
        if (day == 1) {
            std::cout << "Day 1\n";
            population.display();
            std::cout << counts.sick << " sick\n";
            if (vaccinated == 0 && probability == 1.0f &&
                (counts.sick != 3 || !population.person_at(1, 1).is_susceptible())) {
                std::cout << "CHECK FAILED: Only the two corner neighbors should become sick on day 1.\n";
                return false;
            }
        }
    }

    std::cout << "Finished on day " << day << ": " << counts.recovered
              << " recovered, " << counts.susceptible << " still susceptible, "
              << counts.vaccinated << " vaccinated\n";
    if (counts.vaccinated != vaccinated ||
        counts.recovered + counts.susceptible + counts.vaccinated != size) {
        std::cout << "CHECK FAILED: The final counts are incorrect.\n";
        return false;
    }
    if (vaccinated == 0 && probability == 1.0f && counts.recovered != size) {
        std::cout << "CHECK FAILED: The full-exposure grid should all recover.\n";
        return false;
    }
    return true;
}

bool run_random_contact_experiments() {
    int side = 4;
    int size = side * side;
    int contacts_per_day = 4;
    int repetitions = 100;
    float probabilities[] = {0.25f, 0.5f};
    int vaccination_percentages[] = {0, 25, 50, 75, 100};
    std::default_random_engine generator;
    std::ofstream results("random_results.csv");
    if (!results) {
        std::cout << "Could not open random_results.csv.\n";
        return false;
    }

    results << "population,contact_probability,vaccination_percent,contacts_per_day,runs,mean_days,"
               "initially_susceptible,never_sick,never_sick_percent\n";
    std::cout << "\nRandom-contact experiments (4 by 4 grid)\n";

    for (float probability : probabilities) {
        Disease disease;
        if (!disease.set_duration(2) || !disease.set_transfer_probability(probability)) {
            std::cout << "Invalid settings for the random-contact experiments.\n";
            return false;
        }

        bool passed_target = false;
        for (int percent : vaccination_percentages) {
            int vaccinated = size * percent / 100;
            double total_days = 0.0;
            int initially_susceptible = 0;
            int never_sick = 0;

            for (int run = 0; run < repetitions; ++run) {
                Population population(side);
                if (!population.random_vaccination(vaccinated, generator) ||
                    (vaccinated < size && !population.random_infection(disease, 1, generator))) {
                    std::cout << "Could not set up a random-contact run.\n";
                    return false;
                }

                // Count people who start susceptible, excluding the initial case.
                initially_susceptible += population.counts().susceptible;
                while (population.counts().sick > 0) {
                    population.one_more_day_with_random_contacts(contacts_per_day, generator);
                    ++total_days;
                }
                never_sick += population.counts().susceptible;
            }

            double mean_days = total_days / repetitions;
            results << size << ',' << probability << ',' << percent << ',' << contacts_per_day
                    << ',' << repetitions << ',' << mean_days << ','
                    << initially_susceptible << ',' << never_sick << ',';
            std::cout << "p = " << probability << ", vaccination = " << percent
                      << "%: mean days = " << mean_days;

            if (initially_susceptible == 0) {
                results << "N/A\n";
                std::cout << ", never sick among initially susceptible = N/A\n";
            } else {
                double never_sick_percent = 100.0 * never_sick / initially_susceptible;
                results << never_sick_percent << '\n';
                std::cout << ", never sick among initially susceptible = "
                          << never_sick_percent << "%\n";
                if (!passed_target && never_sick_percent > 95.0) {
                    std::cout << "First tested vaccination level above 95%: " << percent << "%\n";
                    passed_target = true;
                }
            }
        }
        if (!passed_target) {
            std::cout << "At p = " << probability
                      << ", no tested vaccination level was above 95%.\n";
        }
    }

    results.close();
    if (!results) {
        std::cout << "Could not finish writing random_results.csv.\n";
        return false;
    }
    std::cout << "Results saved to random_results.csv.\n";
    return true;
}

int main() {
    std::default_random_engine generator;
    int duration = 5;
    int side = 3;
    int size = side * side;
    Disease disease;

    if (!disease.set_duration(duration) || !disease.set_transfer_probability(0.0f)) {
        std::cout << "Invalid settings for the no-contact test.\n";
        return 1;
    }

    Population population(side);
    if (population.counts().susceptible != size ||
        !population.random_infection(disease, 1, generator)) {
        std::cout << "CHECK FAILED: Could not start the grid with one sick person.\n";
        return 1;
    }

    std::cout << "? susceptible, + sick, - recovered, V vaccinated\n";
    for (int day = 0; day <= duration; ++day) {
        PopulationCounts counts = population.counts();
        std::cout << "\nDay " << day << '\n';
        population.display();
        std::cout << counts.susceptible << " susceptible, " << counts.sick
                  << " sick, " << counts.recovered << " recovered\n";

        if (counts.susceptible != size - 1 || counts.sick + counts.recovered != 1) {
            std::cout << "CHECK FAILED: The no-contact test should have exactly one case.\n";
            return 1;
        }
        if (day < duration && counts.sick != 1) {
            std::cout << "CHECK FAILED: The person recovered too early.\n";
            return 1;
        }
        if (day == duration && counts.recovered != 1) {
            std::cout << "CHECK FAILED: The person did not recover on time.\n";
            return 1;
        }
        population.one_more_day();
    }

    Population all_vaccinated(side);
    if (!all_vaccinated.random_vaccination(size, generator) ||
        all_vaccinated.counts().vaccinated != size) {
        std::cout << "CHECK FAILED: Everyone should be vaccinated in the full-coverage test.\n";
        return 1;
    }

    Population all_sick(side);
    if (!all_sick.random_infection(disease, size, generator) || all_sick.counts().sick != size) {
        std::cout << "CHECK FAILED: Everyone should start sick in the full-grid test.\n";
        return 1;
    }
    for (int day = 0; day < duration; ++day) {
        all_sick.one_more_day();
    }
    if (all_sick.counts().recovered != size) {
        std::cout << "CHECK FAILED: Everyone in the full-grid test should recover.\n";
        return 1;
    }

    if (!run_neighbor_example(3, 1.0f) || !run_neighbor_example(4, 1.0f) ||
        !run_neighbor_example(4, 0.5f)) {
        return 1;
    }

    int vaccination_percent = 50;
    std::cout << "\nEnter the vaccination percentage (0 to 100): ";
    std::cin >> std::ws;
    if (std::cin.eof()) {
        std::cout << "Using 50% for this run.\n";
    } else if (!(std::cin >> vaccination_percent) || vaccination_percent < 0 || vaccination_percent > 100) {
        std::cout << "Enter a whole number from 0 to 100.\n";
        return 1;
    }
    if (!run_neighbor_example(4, 1.0f, vaccination_percent)) {
        return 1;
    }
    if (!run_random_contact_experiments()) {
        return 1;
    }
    std::cout << "All population checks passed.\n";
}
