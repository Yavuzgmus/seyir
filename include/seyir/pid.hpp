#pragma once

namespace seyir {

struct PidConfig {
    double kp = 0.0;
    double ki = 0.0;
    double kd = 0.0;
    double output_min = -1.0;
    double output_max = 1.0;
};

// Çıkışı sınırlı PID denetleyici. Çıkış sınırdayken integral, sınırı daha da
// zorlayacak yönde birikmez (anti-windup).
class Pid {
public:
    // Değerler sonlu değilse veya output_min >= output_max ise
    // std::invalid_argument fırlatır.
    explicit Pid(const PidConfig& config);

    // error: hedef - ölçüm. dt: saniye; pozitif değilse std::invalid_argument
    // fırlatır. İlk çağrıda önceki hata olmadığı için türev terimi sıfırdır.
    double update(double error, double dt);

    void reset() noexcept;

private:
    PidConfig config_;
    double integral_ = 0.0;  // ki ile çarpılmış, çıkış biriminde
    double previous_error_ = 0.0;
    bool has_previous_ = false;
};

}  // namespace seyir
