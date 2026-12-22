#pragma once

namespace seyir {

struct PidConfig {
    double kp = 0.0;
    double ki = 0.0;
    double kd = 0.0;
    double output_min = -1.0;
    double output_max = 1.0;
};

class Pid {
public:
    explicit Pid(const PidConfig& config);

    double update(double error, double dt);

    void reset() noexcept;

private:
    PidConfig config_;
    double integral_ = 0.0;
    double previous_error_ = 0.0;
    bool has_previous_ = false;
};

}  // namespace seyir
