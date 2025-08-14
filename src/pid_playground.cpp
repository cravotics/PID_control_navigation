#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include "pid.hpp"

/*
  Toy plant:
    First order system: x_dot = -x + u
    Integrate with forward Euler for simplicity.

  We command a step setpoint from 0 to 1 at t = 0,
  and log (t, setpoint, x, u) to CSV.
*/

struct FirstOrderPlant {
  double x{0.0};  // state

  // Update plant for dt seconds with control u
  void step(double u, double dt) {
    double xdot = -x + u;
    x += xdot * dt;
  }
};

int main(int argc, char** argv) {
  // Gains from CLI for quick tuning: ./pid_playground Kp Ki Kd
  double Kp = 1.2, Ki = 0.5, Kd = 0.1;
  if (argc >= 2) Kp = std::atof(argv[1]);
  if (argc >= 3) Ki = std::atof(argv[2]);
  if (argc >= 4) Kd = std::atof(argv[3]);

  PID pid(Kp, Ki, Kd);
  pid.setLimits(/*u_lo*/ -10.0, /*u_hi*/ 10.0, /*i_lo*/ -2.0, /*i_hi*/ 2.0);
  pid.reset(/*meas_now=*/0.0);

  FirstOrderPlant plant;

  const double dt = 0.01;
  const double sim_time = 10.0;
  const double setpoint = 1.0;

  std::ofstream csv("first_order.csv");
  csv << "t,setpoint,x,u\n";

  double t = 0.0;
  while (t <= sim_time) {
    double meas = plant.x;
    double u = pid.step(setpoint, meas, dt);
    plant.step(u, dt);

    if (static_cast<int>(t * 100) % 50 == 0) {
      std::cout << "t=" << t << "  x=" << plant.x << "  u=" << u << std::endl;
    }

    csv << t << "," << setpoint << "," << plant.x << "," << u << "\n";
    t += dt;
  }
  csv.close();

  std::cout << "Final x=" << plant.x << "  (target ~1.0). "
            << "CSV written to first_order.csv" << std::endl;
  return 0;
}
