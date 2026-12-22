#include "seyir/pid.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace seyir {

Pid::Pid(const PidConfig& config) : config_(config) {
    for (const double value :
         {config.kp, config.ki, config.kd, config.output_min, config.output_max}) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("PID ayarları sonlu sayı olmalı");
        }
    }
    if (config.output_min >= config.output_max) {
        throw std::invalid_argument("PID alt sınırı üst sınırdan küçük olmalı");
    }
}

double Pid::update(double error, double dt) {
    if (!std::isfinite(error)) {
        throw std::invalid_argument("PID hatası sonlu sayı olmalı");
    }
    if (!std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("PID zaman adımı pozitif olmalı");
    }

    const double derivative = has_previous_ ? (error - previous_error_) / dt : 0.0;
    const double increment = config_.ki * error * dt;
    const double output =
        config_.kp * error + integral_ + increment + config_.kd * derivative;

    const bool pushes_past_limit = (output > config_.output_max && increment > 0.0) ||
                                   (output < config_.output_min && increment < 0.0);
    if (!pushes_past_limit) {
        integral_ += increment;
    }
    previous_error_ = error;
    has_previous_ = true;
    return std::clamp(output, config_.output_min, config_.output_max);
}

void Pid::reset() noexcept {
    integral_ = 0.0;
    previous_error_ = 0.0;
    has_previous_ = false;
}

}  // namespace seyir
