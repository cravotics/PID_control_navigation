#pragma once

#include <algorithm>
#include <cmath>


class PID{
public:
    double Kp{1.0};
    double Ki{0.0};
    double Kd{0.0};


    //limits for controller out and integrator

    double out_min{-1.0};
    double out_max{1.0};
    double int_min{-1.0};
    double int_max{1.0};

    PID() = default;

    PID(double Kp, double Ki, double Kd)
        : Kp(Kp), Ki(Ki), Kd(Kd) {}


    void setGains(double Kp, double Ki, double Kd) {
        this->Kp = Kp;
        this->Ki = Ki;
        this->Kd = Kd;
    }
    void setLimits(double out_min, double out_max, double int_min, double int_max) {
        this->out_min = out_min;
        this->out_max = out_max;
        this->int_min = int_min;
        this->int_max = int_max;
    }

    void reset(double meas_now = 0.0) {
        i_term_ = 0.0;
        prev_meas_ = meas_now;
        first_ = true;
    }

    double step(double setpoint, double meas, double dt) {
    if (dt <= 0.0) dt = 1e-3;

    const double e = setpoint - meas;

    if (first_) { prev_meas_ = meas; first_ = false; }

    // Integrator update with clamp
    i_term_ += e * dt;
    i_term_ = std::clamp(i_term_, int_min, int_max);

    // Derivative on measurement (more robust)
    const double d_meas = (meas - prev_meas_) / dt;
    prev_meas_ = meas;

    // Unsaturated output
    double u_unsat = Kp * e + Ki * i_term_ - Kd * d_meas;

    // Saturate
    double u = std::clamp(u_unsat, out_min, out_max);

    // Basic anti-windup: if saturated and error would push further into saturation,
    // undo the last integrator step
    if ((u == out_max && e > 0.0) || (u == out_min && e < 0.0)) {
    i_term_ -= e * dt;
    i_term_ = std::clamp(i_term_, int_min, int_max);
    // Recompute with corrected integrator
    u_unsat = Kp * e + Ki * i_term_ - Kd * d_meas;
    u = std::clamp(u_unsat, out_min, out_max);
    }

    return u;
}

private:
double i_term_{0.0};
double prev_meas_{0.0};
bool first_{true};
};