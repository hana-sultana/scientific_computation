#include <iostream>
#include <random>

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

    float transfer_probability() {
        return probability_;
    }

    int duration() {
        return days_;
    }

private:
    float probability_ = 0.0f;
    int days_ = 1;
};

class Person {
public:
    void contact(Disease& disease, std::default_random_engine& generator) {
        if (!is_susceptible()) {
            return;
        }

        std::uniform_real_distribution<float> distribution(0.0f, 1.0f);
        float draw = distribution(generator);
        if (draw < disease.transfer_probability()) {
            illness_ = disease;
            days_left_ = disease.duration();
        }
    }

    void contact(Person& other, std::default_random_engine& generator) {
        if (other.is_infected()) {
            contact(other.illness_, generator);
        }
    }

    void one_more_day(int days = 1) {
        if (is_infected() && days > 0) {
            days_left_ -= days;
            if (days_left_ <= 0) {
                days_left_ = 0;
                recovered_ = true;
            }
        }
    }

    void vaccinate() {
        if (is_susceptible()) {
            vaccinated_ = true;
        }
    }

    bool is_infected() {
        return days_left_ > 0;
    }

    bool is_recovered() {
        return recovered_;
    }

    bool is_vaccinated() {
        return vaccinated_;
    }

private:
    bool is_susceptible() {
        return !is_infected() && !recovered_ && !vaccinated_;
    }

    Disease illness_;
    int days_left_ = 0;
    bool recovered_ = false;
    bool vaccinated_ = false;
};

int main() {
    std::default_random_engine generator;
    int duration = 5;
    Disease disease;

    if (!disease.set_duration(duration) || !disease.set_transfer_probability(1.0f)) {
        std::cout << "Invalid disease settings.\n";
        return 1;
    }

    Person sick_person;
    sick_person.contact(disease, generator);

    Person joe;
    for (int day = 0; day < duration; ++day) {
        joe.contact(sick_person, generator);
        if (!joe.is_infected()) {
            std::cout << "CHECK FAILED: Joe should be sick on day " << day << ".\n";
            return 1;
        }
        joe.one_more_day(1);
    }

    joe.contact(sick_person, generator);
    if (!joe.is_recovered()) {
        std::cout << "CHECK FAILED: Joe should recover on day " << duration << ".\n";
        return 1;
    }
    std::cout << "Joe recovered on day " << duration << " and stayed recovered.\n";

    Person vaccinated;
    vaccinated.vaccinate();
    vaccinated.contact(sick_person, generator);
    if (!vaccinated.is_vaccinated()) {
        std::cout << "CHECK FAILED: The vaccinated person should stay vaccinated.\n";
        return 1;
    }
    std::cout << "The vaccinated person stayed vaccinated.\n";

    Person healthy;
    healthy.contact(joe, generator);
    if (healthy.is_infected()) {
        std::cout << "CHECK FAILED: Contact with a recovered person made someone sick.\n";
        return 1;
    }
    std::cout << "Contact with recovered Joe left the other person healthy.\n";

    if (!disease.set_transfer_probability(0.5f)) {
        std::cout << "Invalid contact probability.\n";
        return 1;
    }

    Person random_source;
    for (int attempt = 0; attempt < 1000 && !random_source.is_infected(); ++attempt) {
        random_source.contact(disease, generator);
    }
    if (!random_source.is_infected()) {
        std::cout << "CHECK FAILED: Could not set up the sick person.\n";
        return 1;
    }

    int trials = 1000;
    int sick_count = 0;
    for (int trial = 0; trial < trials; ++trial) {
        Person person;
        person.contact(random_source, generator);
        if (person.is_infected()) {
            ++sick_count;
        }
    }

    std::cout << "p = 0.5: " << sick_count << " of " << trials << " got sick.\n";
    if (sick_count <= 400 || sick_count >= 600) {
        std::cout << "CHECK FAILED: The number sick should be close to half.\n";
        return 1;
    }

    std::cout << "All interaction checks passed.\n";
}
