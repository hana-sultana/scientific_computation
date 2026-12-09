#include <iostream>

class Disease {

public:
    int& duration() { 
        return illness_days_;
    }

    double& transfer_probability() {
        return contact_probability_;
    }

    bool has_valid_settings() const {
        return illness_days_ > 0 &&
               contact_probability_ >= 0.0 && contact_probability_ <= 1.0;
    }

private:
    int illness_days_ = 1;
    double contact_probability_ = 0.0;
};

int main() {
    Disease classroom_illness;
    classroom_illness.duration() = 20;
    classroom_illness.transfer_probability() = 0.25;

    if (!classroom_illness.has_valid_settings() ||
        classroom_illness.duration() != 20 ||
        classroom_illness.transfer_probability() != 0.25) {
        std::cout << "CHECK FAILED: Assignment through a reference did not work.\n";
        return 1;
    }

    classroom_illness.duration() = 0;
    if (classroom_illness.has_valid_settings()) {
        std::cout << "CHECK FAILED: Validation accepted a zero-day duration.\n";
        return 1;
    }

    std::cout << "Exercise 49.3 passed: assigned through both accessors and checked validation.\n";
    return 0;
}
