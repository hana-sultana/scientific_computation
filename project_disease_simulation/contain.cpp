#include <iostream>
#include <random>
#include <string>

class Disease {
public:
    bool set_transfer_probability(float probability) {
        if (!(probability >= 0.0f && probability <= 1.0f)) {
            return false;
        }
        probability_ = probability;
        return true;
    }

    bool set_duration(int days) {
        if (days <= 0) {
            return false;
        }
        days_ = days;
        return true;
    }

    float transfer_probability() const {
        return probability_;
    }

    int duration() const {
        return days_;
    }

private:
    float probability_ = 0.0f;
    int days_ = 1;
};

class Person {
public:
    void contact(const Disease& disease) {
        if (state_ != "susceptible") {
            return;
        }

        // Keep one engine so each contact uses the next draw in the sequence.
        static std::default_random_engine generator;
        std::uniform_real_distribution<float> distribution(0.0f, 1.0f);
        const float draw = distribution(generator);

        if (draw < disease.transfer_probability()) {
            state_ = "sick";
            days_left_ = disease.duration();
        }
    }

    void one_more_day(int days = 1) {
        if (state_ == "sick" && days > 0) {
            days_left_ -= days;

            if (days_left_ <= 0) {
                days_left_ = 0;
                state_ = "recovered";
            }
        }
    }

    void vaccinate() {
        if (state_ == "susceptible") {
            state_ = "vaccinated";
        }
    }

    bool is_infected() const {
        return state_ == "sick";
    }

    bool is_recovered() const {
        return state_ == "recovered";
    }

    bool is_vaccinated() const {
        return state_ == "vaccinated";
    }

private:
    std::string state_ = "susceptible";
    int days_left_ = 0;
};

int main() {
    const int duration = 5;
    Disease disease;

    if (!disease.set_duration(duration) || !disease.set_transfer_probability(1.0f)) {
        std::cout << "Invalid settings for the recovery and vaccination checks.\n";
        return 1;
    }

    // With a 100% probability, Joe should get sick and recover after five days.
    Person joe;
    if (joe.is_infected()) {
        std::cout << "CHECK FAILED: Joe should start healthy.\n";
        return 1;
    }

    for (int day = 0; day < duration; ++day) {
        joe.contact(disease);
        if (!joe.is_infected()) {
            std::cout << "CHECK FAILED: Joe should be sick on day " << day << ".\n";
            return 1;
        }
        std::cout << "Day " << day << ": sick\n";
        joe.one_more_day(1);
    }

    // An extra contact checks that Joe stays recovered.
    joe.contact(disease);
    if (!joe.is_recovered()) {
        std::cout << "CHECK FAILED: Joe should recover on day " << duration << ".\n";
        return 1;
    }
    std::cout << "Day " << duration << ": recovered\n";

    Person vaccinated;
    vaccinated.vaccinate();
    vaccinated.contact(disease);
    if (!vaccinated.is_vaccinated()) {
        std::cout << "CHECK FAILED: The vaccinated person should stay vaccinated.\n";
        return 1;
    }
    std::cout << "Vaccination check passed.\n";

    if (!disease.set_transfer_probability(0.5f)) {
        std::cout << "Invalid contact probability for the random test.\n";
        return 1;
    }

    const int trials = 1000;
    int sick_count = 0;

    for (int trial = 0; trial < trials; ++trial) {
        // Start with a fresh person on every trial.
        Person person;
        person.contact(disease);
        if (person.is_infected()) {
            ++sick_count;
        }
    }

    std::cout << "p = 0.5: " << sick_count << " of " << trials << " got sick\n";
    if (sick_count <= 400 || sick_count >= 600) {
        std::cout << "CHECK FAILED: The number sick should be close to half.\n";
        return 1;
    }

    std::cout << "All checks passed.\n";
}
