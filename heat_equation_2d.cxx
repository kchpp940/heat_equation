#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

#include "heat_config.h"

using std::cout, std::cerr;
using std::min, std::sqrt;
using std::setprecision;
using std::stod;
using std::vector;

HeatConfig cfg;
HeatConfig defaults;

void write_results(vector<vector<double>> u, size_t step)
{
    std::ofstream out_file;
    out_file.open(cfg.out_filename, std::ios::app);

    if (!out_file.is_open()) {
        cerr << "Error opening output file\n";
        exit(1);
    }

    size_t len_x = u.size() - 2;
    size_t len_y = u[0].size() - 2;

    out_file << len_x << " " << len_y << " ";

    for (size_t i = 1; i < len_x + 1; ++i) {
        for (size_t j = 1; j < len_y + 1; ++j) {
            out_file << " " << setprecision(3) << u[i][j];
        }
    }
    out_file << "\n";

    printf("t=%ld written to %s\n", step, cfg.out_filename.c_str());
}

double compute_total_temp(vector<vector<double>> u)
{
    double sum = 0.0;
    for (size_t i = 1; i < cfg.nb_x + 1; ++i) {
        for (size_t j = 1; j < cfg.nb_y + 1; ++j) {
            sum += u[i][j];
        }
    }
    return sum;
}

void ensure_mass_conservation(double initial_temp, vector<vector<double>> const &u, size_t t)
{
    double total_temp = compute_total_temp(u);
    double mass_change = fabs(initial_temp - total_temp);
    printf("t=%ld Total temperature : %.7e, change in mass: %.1e (should be close to 0)\n", t,
           total_temp, mass_change);
}

void set_init_conditions(vector<vector<double>> &u)
{
    double center_x = (cfg.nb_x + 1) / 2.0;
    double center_y = (cfg.nb_y + 1) / 2.0;
    double radius = min(center_x, center_y) / 4;

    for (size_t i = 0; i < cfg.nb_x + 2; ++i) {
        for (size_t j = 0; j < cfg.nb_y + 2; ++j) {
            double distance =
                sqrt((i - center_x) * (i - center_x) + (j - center_y) * (j - center_y));
            if (distance <= radius) {
                u[i][j] = 100.0;
            }
        }
    }
}

void update_periodic_boundaries(vector<vector<double>> &u)
{
    for (size_t i = 0; i < cfg.nb_x + 2; ++i) {
        u[i][0] = u[i][cfg.nb_y];
        u[i][cfg.nb_y + 1] = u[i][1];
    }
    for (size_t j = 0; j < cfg.nb_y + 2; ++j) {
        u[0][j] = u[cfg.nb_x][j];
        u[cfg.nb_x + 1][j] = u[1][j];
    }
}

double F(vector<vector<double>> const &u, int i, int j, int orient_x, int orient_y)
{
    return (u[i + orient_x][j + orient_y] - u[i][j]);
}

int main(int argc, char *argv[])
{
    defaults = { .nb_x = 200,
                 .nb_y = 200,
                 .nb_t = 2000,
                 .D = 2.3e-5,
                 .dt = 0.001,
                 .out_filename = "output.txt" };
    cfg = defaults;

    if (!parse_args(argc, argv, cfg, CONFIG_2D, defaults))
        return 1;

    if (!check_stability(cfg))
        return 1;

    print_config(cfg, CONFIG_2D);

    if (!init_output_file(cfg.out_filename))
        return 1;

    double DX = cfg.dx;
    double DY = cfg.dy;
    double DX2 = DX * DX;
    double DY2 = DY * DY;

    vector<vector<double>> u(cfg.nb_x + 2, vector<double>(cfg.nb_y + 2, 0));

    set_init_conditions(u);

    vector<vector<double>> u_next(u);

    double initial_temp = compute_total_temp(u);
    printf("Initial total temperature       : %.7e\n", initial_temp);

    if (cfg.write_interval)
        write_results(u, 0);

    double a = cfg.D * cfg.dt / DX2;
    double b = cfg.D * cfg.dt / DY2;
    double c = (1 - 2 * a - 2 * b);

    for (size_t t = 0; t < cfg.nb_t; ++t) {
        update_periodic_boundaries(u);

        if (cfg.use_finite_volume) {
            for (size_t j = 1; j < cfg.nb_y + 1; ++j) {
                for (size_t i = 1; i < cfg.nb_x + 1; ++i) {
                    u_next[i][j] = u[i][j] + a * (F(u, i, j, 1, 0) - F(u, i - 1, j, 1, 0)) +
                                   b * (F(u, i, j, 0, 1) - F(u, i, j - 1, 0, 1));
                }
            }
        } else {
            for (size_t i = 1; i < cfg.nb_x + 1; ++i) {
                for (size_t j = 1; j < cfg.nb_y + 1; ++j) {
                    u_next[i][j] = a * (u[i + 1][j] + u[i - 1][j]) +
                                   b * (u[i][j + 1] + u[i][j - 1]) + c * u[i][j];
                }
            }
        }
        u.swap(u_next);

        if (cfg.write_interval && t % cfg.write_interval == 0 && t != 0) {
            ensure_mass_conservation(initial_temp, u, t);
            write_results(u, t);
        }
    }

    ensure_mass_conservation(initial_temp, u, (size_t)cfg.nb_t);
    write_results(u, cfg.nb_t);

    return 0;
}
