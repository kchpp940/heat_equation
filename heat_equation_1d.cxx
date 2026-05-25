#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

#include "heat_config.h"

using std::cout, std::cerr;
using std::setprecision;
using std::stod;
using std::vector;

HeatConfig cfg;
HeatConfig defaults;

double compute_total_temp(vector<vector<double>> u, size_t t)
{
    double sum = 0.0;
    for (size_t i = 1; i < cfg.nb_x + 1; ++i) {
        sum += u[t][i];
    }
    return sum;
}

void update_periodic_boundaries(vector<vector<double>> &u, size_t t)
{
    u[t][0] = u[t][cfg.nb_x];
    u[t][cfg.nb_x + 1] = u[t][1];
}

double F(vector<vector<double>> const &u, size_t t, int i, int orient_x)
{
    return (u[t][i + orient_x] - u[t][i]);
}

int main(int argc, char *argv[])
{
    defaults = { .nb_x = 80, .nb_t = 5000, .D = 2.3e-5, .dt = 0.1, .out_filename = "output.txt" };
    cfg = defaults;

    if (!parse_args(argc, argv, cfg, CONFIG_1D, defaults))
        return 1;

    if (!check_stability(cfg))
        return 1;

    print_config(cfg, CONFIG_1D);

    double DX = cfg.dx;
    double DT = cfg.dt;
    double D = cfg.D;
    double r = D * DT / (DX * DX);

    vector<vector<double>> u(cfg.nb_t, vector<double>(cfg.nb_x + 2, 0));

    for (size_t i = 0; i < cfg.nb_x + 1; ++i)
        u[0][i] = (cfg.nb_x * i - (i * i)) / 10;

    double initial_temp = compute_total_temp(u, 0);
    printf("Initial total temperature   : %.7e\n", initial_temp);

    for (size_t t = 0; t < cfg.nb_t - 1; ++t) {
        update_periodic_boundaries(u, t);

        if (cfg.use_finite_volume) {
            for (size_t i = 1; i < cfg.nb_x + 1; ++i) {
                u[t + 1][i] = u[t][i] + r * (F(u, t, i, 1) - F(u, t, i - 1, 1));
            }
        } else {
            for (size_t i = 1; i < cfg.nb_x + 1; ++i) {
                u[t + 1][i] = u[t][i] + r * (u[t][i - 1] + -2.0 * u[t][i] + u[t][i + 1]);
            }
        }
    }

    double total_temp = compute_total_temp(u, cfg.nb_t - 1);
    double mass_change = fabs(initial_temp - total_temp);
    printf("Total temperature at t=%d : %.7e, change in mass: %.1e (should be close to 0)\n",
           cfg.nb_t, total_temp, mass_change);

    std::ofstream out_file(cfg.out_filename);
    if (!out_file.is_open()) {
        cerr << "Error opening output file\n";
        return 1;
    }

    for (size_t j = 0; j < cfg.nb_t; ++j) {
        for (size_t i = 0; i < cfg.nb_x + 2; ++i) {
            out_file << setprecision(3) << u[j][i] << " ";
        }
        out_file << "\n";
    }

    cout << "Results written to " << cfg.out_filename << "\n";

    return 0;
}
