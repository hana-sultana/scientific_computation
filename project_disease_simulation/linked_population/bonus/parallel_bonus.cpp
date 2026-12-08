#include "../infect.hpp"

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <vector>

#include <omp.h>

void update_one_at_a_time(std::vector<Person>& population, int) {
    for (Person& person : population) {
        person.one_more_day();
    }
}

void update_with_parallel_loop(std::vector<Person>& population, int thread_count) {
    std::size_t population_size = population.size();
    #pragma omp parallel for schedule(static) num_threads(thread_count)
    for (std::size_t person_index = 0; person_index < population_size; ++person_index) {
        population[person_index].one_more_day();
    }
}

void update_with_parallel_ranges(std::vector<Person>& population, int thread_count) {
    #pragma omp parallel num_threads(thread_count)
    {
        std::size_t thread_index = omp_get_thread_num();
        std::size_t team_size = omp_get_num_threads();
        std::size_t first_index = population.size() * thread_index / team_size;
        std::size_t past_last_index = population.size() * (thread_index + 1) / team_size;
        std::for_each(population.begin() + first_index,
                      population.begin() + past_last_index, [](Person& person) {
            person.one_more_day();
        });
    }
}

bool same_health_statuses(std::vector<Person>& tested_population,
                          std::vector<Person>& serial_population) {
    for (std::size_t person_index = 0; person_index < tested_population.size(); ++person_index) {
        Person& tested_person = tested_population[person_index];
        Person& serial_person = serial_population[person_index];
        if (tested_person.is_infected() != serial_person.is_infected() ||
            tested_person.is_recovered() != serial_person.is_recovered() ||
            tested_person.is_vaccinated() != serial_person.is_vaccinated()) {
            return false;
        }
    }
    return true;
}

using DailyUpdate = void (*)(std::vector<Person>&, int);

double measure_median_seconds(DailyUpdate update_day, int thread_count, int trial_count,
                              int days_to_update, const std::vector<Person>& starting_population,
                              const std::vector<Person>& serial_result) {
    std::vector<double> trial_times;
    for (int trial = 0; trial < trial_count; ++trial) {
        std::vector<Person> tested_population = starting_population;
        double start_seconds = omp_get_wtime();
        for (int day = 0; day < days_to_update; ++day) {
            update_day(tested_population, thread_count);
        }
        trial_times.push_back(omp_get_wtime() - start_seconds);

        // Also compare the remaining recovery timeline after the timed work.
        std::vector<Person> serial_population = serial_result;
        for (int recovery_day = 0; recovery_day <= 12; ++recovery_day) {
            if (!same_health_statuses(tested_population, serial_population)) {
                return -1.0;
            }
            update_one_at_a_time(tested_population, 1);
            update_one_at_a_time(serial_population, 1);
        }
    }
    std::sort(trial_times.begin(), trial_times.end());
    return trial_times[trial_times.size() / 2];
}

int main() {
    int requested_threads = std::min(4, omp_get_max_threads());
    omp_set_dynamic(0);

    int actual_threads = 0;
    #pragma omp parallel num_threads(requested_threads)
    {
        #pragma omp single
        actual_threads = omp_get_num_threads();
    }

    int days_to_update = 6;
    int trial_count = 5;
    std::vector<Person> starting_population(500000);
    Disease short_illness, long_illness;
    if (!short_illness.set_duration(2) || !long_illness.set_duration(12)) {
        return 1;
    }
    for (std::size_t person_index = 0; person_index < starting_population.size(); ++person_index) {
        Person& person = starting_population[person_index];
        if (person_index % 4 == 0) {
            person.start_illness(short_illness);
        } else if (person_index % 4 == 1) {
            person.start_illness(long_illness);
        } else if (person_index % 4 == 2) {
            person.vaccinate();
        }
    }

    std::vector<Person> serial_result = starting_population;
    for (int day = 0; day < days_to_update; ++day) {
        update_one_at_a_time(serial_result, 1);
    }
    double serial_seconds = measure_median_seconds(update_one_at_a_time, 1, trial_count,
                                                   days_to_update, starting_population, serial_result);
    double parallel_loop_seconds = measure_median_seconds(update_with_parallel_loop, actual_threads,
        trial_count, days_to_update, starting_population, serial_result);
    double parallel_range_seconds = measure_median_seconds(update_with_parallel_ranges, actual_threads,
        trial_count, days_to_update, starting_population, serial_result);
    if (serial_seconds <= 0.0 || parallel_loop_seconds <= 0.0 || parallel_range_seconds <= 0.0) {
        std::cout << "CHECK FAILED: Countdown results disagree or timings are invalid.\n";
        return 1;
    }

    std::cout << "Section 49.7, recovery countdowns without contacts\n";
    std::cout << starting_population.size() << " people, " << days_to_update << " updates, " << trial_count
              << " trials, " << actual_threads << " OpenMP threads\n";
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "serial," << serial_seconds << ",1.000000\n";
    std::cout << "omp_loop," << parallel_loop_seconds << ','
              << serial_seconds / parallel_loop_seconds << '\n';
    std::cout << "omp_ranges," << parallel_range_seconds << ','
              << serial_seconds / parallel_range_seconds << '\n';
    std::cout << "All three countdown methods produced the same states and recovery timeline.\n";
}
