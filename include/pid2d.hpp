#pragma once

#include <algorithm>
#include <cmath>

/**
 * 2D PID Controller for robot navigation
 * Handles both linear and angular velocity control
 */
class PID2D {
public:
    struct PIDGains {
        double Kp{1.0};
        double Ki{0.0};
        double Kd{0.0};
    };

    struct PIDLimits {
        double out_min{-1.0};
        double out_max{1.0};
        double int_min{-1.0};
        double int_max{1.0};
    };

    PIDGains linear_gains;
    PIDGains angular_gains;
    PIDLimits linear_limits;
    PIDLimits angular_limits;

    PID2D() = default;

    PID2D(const PIDGains& lin_gains, const PIDGains& ang_gains)
        : linear_gains(lin_gains), angular_gains(ang_gains) {}

    void setLinearGains(double Kp, double Ki, double Kd) {
        linear_gains.Kp = Kp;
        linear_gains.Ki = Ki;
        linear_gains.Kd = Kd;
    }

    void setAngularGains(double Kp, double Ki, double Kd) {
        angular_gains.Kp = Kp;
        angular_gains.Ki = Ki;
        angular_gains.Kd = Kd;
    }

    void setLinearLimits(double out_min, double out_max, double int_min, double int_max) {
        linear_limits.out_min = out_min;
        linear_limits.out_max = out_max;
        linear_limits.int_min = int_min;
        linear_limits.int_max = int_max;
    }

    void setAngularLimits(double out_min, double out_max, double int_min, double int_max) {
        angular_limits.out_min = out_min;
        angular_limits.out_max = out_max;
        angular_limits.int_min = int_min;
        angular_limits.int_max = int_max;
    }

    void reset() {
        linear_i_term_ = 0.0;
        angular_i_term_ = 0.0;
        prev_linear_error_ = 0.0;
        prev_angular_error_ = 0.0;
        first_linear_ = true;
        first_angular_ = true;
    }

    double stepLinear(double distance_error, double dt) {
        return computePID(distance_error, dt, linear_gains, linear_limits,
                         linear_i_term_, prev_linear_error_, first_linear_);
    }

    double stepAngular(double angle_error, double dt) {
        // Normalize angle error to [-pi, pi]
        while (angle_error > M_PI) angle_error -= 2 * M_PI;
        while (angle_error < -M_PI) angle_error += 2 * M_PI;
        
        return computePID(angle_error, dt, angular_gains, angular_limits,
                         angular_i_term_, prev_angular_error_, first_angular_);
    }

private:
    double linear_i_term_{0.0};
    double angular_i_term_{0.0};
    double prev_linear_error_{0.0};
    double prev_angular_error_{0.0};
    bool first_linear_{true};
    bool first_angular_{true};

    double computePID(double error, double dt, const PIDGains& gains, const PIDLimits& limits,
                      double& i_term, double& prev_error, bool& first) {
        if (dt <= 0.0) dt = 1e-3;

        if (first) { 
            prev_error = error; 
            first = false; 
        }

        // Integrator update with clamp
        i_term += error * dt;
        i_term = std::clamp(i_term, limits.int_min, limits.int_max);

        // Derivative term
        const double d_error = (error - prev_error) / dt;
        prev_error = error;

        // Unsaturated output
        double u_unsat = gains.Kp * error + gains.Ki * i_term + gains.Kd * d_error;

        // Saturate
        double u = std::clamp(u_unsat, limits.out_min, limits.out_max);

        // Basic anti-windup: if saturated and error would push further into saturation,
        // undo the last integrator step
        if ((u == limits.out_max && error > 0.0) || (u == limits.out_min && error < 0.0)) {
            i_term -= error * dt;
            i_term = std::clamp(i_term, limits.int_min, limits.int_max);
            // Recompute with corrected integrator
            u_unsat = gains.Kp * error + gains.Ki * i_term + gains.Kd * d_error;
            u = std::clamp(u_unsat, limits.out_min, limits.out_max);
        }

        return u;
    }
};
