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

void write_results(vector<vector<vector<double>>> u, size_t step)
{
    std::ofstream out_file;
    out_file.open(cfg.out_filename, std::ios::app);

    if (!out_file.is_open()) {
        cerr << "Error opening output file\n";
        exit(1);
    }

    size_t len_x = u.size() - 2;
    size_t len_y = u[0].size() - 2;
    size_t len_z = u[0][0].size() - 2;

    out_file << len_x << " " << len_y << " " << len_z;

    for (size_t i = 1; i < len_x + 1; ++i) {
        for (size_t j = 1; j < len_y + 1; ++j) {
            for (size_t k = 1; k < len_z + 1; ++k) {
                out_file << " " << setprecision(3) << u[i][j][k];
            }
        }
    }
    out_file << "\n";

    printf("t=%ld written to %s\n", step, cfg.out_filename.c_str());
}

double compute_total_temp(vector<vector<vector<double>>> u)
{
    double sum = 0.0;
    for (size_t i = 1; i < cfg.nb_x + 1; ++i) {
        for (size_t j = 1; j < cfg.nb_y + 1; ++j) {
            for (size_t k = 1; k < cfg.nb_z + 1; ++k) {
                sum += u[i][j][k];
            }
        }
    }
    return sum;
}

void ensure_mass_conservation(double initial_temp, vector<vector<vector<double>>> const &u,
                              size_t t)
{
    double total_temp = compute_total_temp(u);
    double mass_change = fabs(initial_temp - total_temp);
    printf("t=%ld Total temperature : %.7e, change in mass: %.1e (should be close to 0)\n", t,
           total_temp, mass_change);
}

void set_init_conditions(vector<vector<vector<double>>> &u)
{
    double center_x = (cfg.nb_x + 1) / 2.0;
    double center_y = (cfg.nb_y + 1) / 2.0;
    double center_z = (cfg.nb_z + 1) / 2.0;
    double radius = min(center_x, min(center_y, center_z)) / 1.5;

    for (size_t i = 0; i < cfg.nb_x + 2; ++i) {
        for (size_t j = 0; j < cfg.nb_y + 2; ++j) {
            for (size_t k = 0; k < cfg.nb_z + 2; ++k) {
                double distance =
                    sqrt((i - center_x) * (i - center_x) + (j - center_y) * (j - center_y) +
                         (k - center_z) * (k - center_z));
                if (distance <= radius) {
                    u[i][j][k] = 100.0;
                }
            }
        }
    }
}

void update_periodic_boundaries(vector<vector<vector<double>>> &u)
{
    for (size_t j = 0; j < cfg.nb_y + 2; ++j) {
        for (size_t k = 0; k < cfg.nb_z + 2; ++k) {
            u[0][j][k] = u[cfg.nb_x][j][k];
            u[cfg.nb_x + 1][j][k] = u[1][j][k];
        }
    }
    for (size_t i = 0; i < cfg.nb_x + 2; ++i) {
        for (size_t k = 0; k < cfg.nb_z + 2; ++k) {
            u[i][0][k] = u[i][cfg.nb_y][k];
            u[i][cfg.nb_y + 1][k] = u[i][1][k];
        }
    }
    for (size_t i = 0; i < cfg.nb_x + 2; ++i) {
        for (size_t j = 0; j < cfg.nb_y + 2; ++j) {
            u[i][j][0] = u[i][j][cfg.nb_z];
            u[i][j][cfg.nb_z + 1] = u[i][j][1];
        }
    }
}

double F(vector<vector<vector<double>>> const &u, int i, int j, int k, int orient_x, int orient_y,
         int orient_z)
{
    return (u[i + orient_x][j + orient_y][k + orient_z] - u[i][j][k]);
}

int main(int argc, char *argv[])
{
    defaults = { .nb_x = 100,
                 .nb_y = 100,
                 .nb_z = 100,
                 .nb_t = 100,
                 .D = 2.3e-5,
                 .dt = 0.01,
                 .out_filename = "output.txt" };
    cfg = defaults;

    if (!parse_args(argc, argv, cfg, CONFIG_3D, defaults))
        return 1;

    if (!check_stability(cfg))
        return 1;

    print_config(cfg, CONFIG_3D);

    if (!init_output_file(cfg.out_filename))
        return 1;

    double DX = cfg.dx;
    double DY = cfg.dy;
    double DZ = cfg.dz;
    double DX2 = DX * DX;
    double DY2 = DY * DY;
    double DZ2 = DZ * DZ;

    vector<vector<vector<double>>> u(cfg.nb_x + 2,
                                     vector<vector<double>>(cfg.nb_y + 2,
                                                            vector<double>(cfg.nb_z + 2, 0)));

    set_init_conditions(u);

    vector<vector<vector<double>>> u_next(u);

    double initial_temp = compute_total_temp(u);
    printf("Initial total temperature       : %.7e\n", initial_temp);

    if (cfg.write_interval)
        write_results(u, 0);

    double a = cfg.D * cfg.dt / DX2;
    double b = cfg.D * cfg.dt / DY2;
    double c = cfg.D * cfg.dt / DZ2;
    double d = (1 - 2 * a - 2 * b - 2 * c);

    for (size_t t = 0; t < cfg.nb_t; ++t) {
        update_periodic_boundaries(u);

        if (cfg.use_finite_volume) {
            for (size_t i = 1; i < cfg.nb_x + 1; ++i) {
                for (size_t j = 1; j < cfg.nb_y + 1; ++j) {
                    for (size_t k = 1; k < cfg.nb_z + 1; ++k) {
                        u_next[i][j][k] =
                            u[i][j][k] + a * (F(u, i, j, k, 1, 0, 0) - F(u, i - 1, j, k, 1, 0, 0)) +
                            b * (F(u, i, j, k, 0, 1, 0) - F(u, i, j - 1, k, 0, 1, 0)) +
                            c * (F(u, i, j, k, 0, 0, 1) - F(u, i, j, k - 1, 0, 0, 1));
                    }
                }
            }
        } else {
            for (size_t i = 1; i < cfg.nb_x + 1; ++i) {
                for (size_t j = 1; j < cfg.nb_y + 1; ++j) {
                    for (size_t k = 1; k < cfg.nb_z + 1; ++k) {
                        u_next[i][j][k] = a * (u[i + 1][j][k] + u[i - 1][j][k]) +
                                          b * (u[i][j + 1][k] + u[i][j - 1][k]) +
                                          c * (u[i][j][k + 1] + u[i][j][k - 1]) +
                                          d * u[i][j][k];
                    }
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
