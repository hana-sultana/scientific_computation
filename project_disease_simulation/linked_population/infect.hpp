#ifndef INFECT_HPP
#define INFECT_HPP

#include <random>

class Disease {
public:
    bool set_transfer_probability(float probability);
    bool set_duration(int days);
    float transfer_probability();
    int duration();

private:
    float probability_ = 0.0f;
    int days_ = 1;
};

class Person {
public:
    void contact(Disease& disease, std::default_random_engine& generator);
    void contact(Person& other, std::default_random_engine& generator);
    void start_illness(Disease& disease);
    void one_more_day(int days = 1);
    void vaccinate();
    bool is_infected();
    bool is_recovered();
    bool is_vaccinated();
    bool is_susceptible();

private:
    Disease illness_;
    int days_left_ = 0;
    bool recovered_ = false;
    bool vaccinated_ = false;
};

#endif
