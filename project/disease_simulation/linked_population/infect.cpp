#include "infect.hpp"

bool Disease::set_transfer_probability(float probability) {
    if (!(probability >= 0.0f && probability <= 1.0f)) {
        return false;
    }
    probability_ = probability;
    return true;
}

bool Disease::set_duration(int days) {
    if (days <= 0) {
        return false;
    }
    days_ = days;
    return true;
}

float Disease::transfer_probability() {
    return probability_;
}

int Disease::duration() {
    return days_;
}

void Person::contact(Disease& disease, std::default_random_engine& generator) {
    if (!is_susceptible()) {
        return;
    }

    std::uniform_real_distribution<float> distribution(0.0f, 1.0f);
    float draw = distribution(generator);
    if (draw < disease.transfer_probability()) {
        start_illness(disease);
    }
}

void Person::contact(Person& other, std::default_random_engine& generator) {
    if (other.is_infected()) {
        contact(other.illness_, generator);
    }
}

void Person::start_illness(Disease& disease) {
    if (is_susceptible()) {
        illness_ = disease;
        days_left_ = disease.duration();
    }
}

void Person::one_more_day(int days) {
    if (is_infected() && days > 0) {
        days_left_ -= days;
        if (days_left_ <= 0) {
            days_left_ = 0;
            recovered_ = true;
        }
    }
}

void Person::vaccinate() {
    if (is_susceptible()) {
        vaccinated_ = true;
    }
}

bool Person::is_infected() {
    return days_left_ > 0;
}

bool Person::is_recovered() {
    return recovered_;
}

bool Person::is_vaccinated() {
    return vaccinated_;
}

bool Person::is_susceptible() {
    return !is_infected() && !recovered_ && !vaccinated_;
}
