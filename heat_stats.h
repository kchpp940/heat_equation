#ifndef HEAT_STATS_H
#define HEAT_STATS_H

// Common statistics for 1D/2D/3D heat equation solvers
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

class SimulationStats {
public:
    double max_temp;
    double min_temp;
    double initial_heat;
    double final_heat;
    size_t frames_written;
    std::string output_file;
    int dimension;
    double cell_volume;

    SimulationStats(int dim, const std::string& filename, double dx, double dy = 0.0, double dz = 0.0)
        : max_temp(std::numeric_limits<double>::lowest())
        , min_temp(std::numeric_limits<double>::max())
        , initial_heat(0.0)
        , final_heat(0.0)
        , frames_written(0)
        , output_file(filename)
        , dimension(dim)
        , cell_volume(1.0)
    {
        if (dim == 1) {
            cell_volume = dx;
        } else if (dim == 2) {
            cell_volume = dx * dy;
        } else if (dim == 3) {
            cell_volume = dx * dy * dz;
        }
    }

    double heat_change() const {
        return std::fabs(final_heat - initial_heat);
    }

    void set_initial_heat(double grid_sum) {
        initial_heat = grid_sum * cell_volume;
    }

    void update_temperature_range(double t_min, double t_max) {
        min_temp = std::min(min_temp, t_min);
        max_temp = std::max(max_temp, t_max);
    }

    void increment_frame_count() {
        frames_written++;
    }

    void check_mass_conservation(double grid_sum, size_t t) const {
        double physical_heat = grid_sum * cell_volume;
        double change = std::fabs(initial_heat - physical_heat);
        printf("t=%zu Total heat (physical) : %.7e, change in heat: %.1e (should be close to 0)\n",
               t, physical_heat, change);
    }

    void record_frame_on_write(double /*grid_sum*/, double t_min, double t_max, size_t t) {
        update_temperature_range(t_min, t_max);
        increment_frame_count();
        printf("t=%zu written to %s\n", t, output_file.c_str());
    }

    void record_frame_with_conservation_check(double grid_sum, double t_min, double t_max, size_t t) {
        update_temperature_range(t_min, t_max);
        increment_frame_count();
        check_mass_conservation(grid_sum, t);
        printf("t=%zu written to %s\n", t, output_file.c_str());
    }

    void finalize(double final_grid_sum, double final_t_min, double final_t_max) {
        final_heat = final_grid_sum * cell_volume;
        update_temperature_range(final_t_min, final_t_max);
    }

    void print_summary() const {
        const char* dim_str = dimension == 1 ? "1D" : dimension == 2 ? "2D" : "3D";
        std::cout << "\n";
        std::cout << "========================================\n";
        std::cout << "  Simulation Summary (" << dim_str << ")\n";
        std::cout << "========================================\n";
        std::cout << "  Maximum Temperature   : " << std::setprecision(7) << std::scientific << max_temp << "\n";
        std::cout << "  Minimum Temperature   : " << std::setprecision(7) << std::scientific << min_temp << "\n";
        std::cout << "  Initial Total Heat    : " << std::setprecision(7) << std::scientific << initial_heat << "\n";
        std::cout << "  Final Total Heat      : " << std::setprecision(7) << std::scientific << final_heat << "\n";
        std::cout << "  Total Heat Change     : " << std::setprecision(1) << std::scientific << heat_change() << "\n";
        std::cout << "  Frames Written        : " << frames_written << "\n";
        std::cout << "  Output File           : " << output_file << "\n";
        std::cout << "========================================\n";
        std::cout << std::defaultfloat;
    }
};

inline double compute_total_heat_1d(const std::vector<double>& u, size_t nb_x)
{
    double sum = 0.0;
    for (size_t i = 1; i < nb_x + 1; ++i) {
        sum += u[i];
    }
    return sum;
}

inline double compute_total_heat_2d(const std::vector<std::vector<double>>& u, size_t nb_x, size_t nb_y)
{
    double sum = 0.0;
    for (size_t i = 1; i < nb_x + 1; ++i) {
        for (size_t j = 1; j < nb_y + 1; ++j) {
            sum += u[i][j];
        }
    }
    return sum;
}

inline double compute_total_heat_3d(const std::vector<std::vector<std::vector<double>>>& u,
                                    size_t nb_x, size_t nb_y, size_t nb_z)
{
    double sum = 0.0;
    for (size_t i = 1; i < nb_x + 1; ++i) {
        for (size_t j = 1; j < nb_y + 1; ++j) {
            for (size_t k = 1; k < nb_z + 1; ++k) {
                sum += u[i][j][k];
            }
        }
    }
    return sum;
}

inline void compute_min_max_temp_1d(const std::vector<double>& u, size_t nb_x,
                                    double& min_temp, double& max_temp)
{
    min_temp = std::numeric_limits<double>::max();
    max_temp = std::numeric_limits<double>::lowest();
    for (size_t i = 1; i < nb_x + 1; ++i) {
        min_temp = std::min(min_temp, u[i]);
        max_temp = std::max(max_temp, u[i]);
    }
}

inline void compute_min_max_temp_2d(const std::vector<std::vector<double>>& u,
                                    size_t nb_x, size_t nb_y,
                                    double& min_temp, double& max_temp)
{
    min_temp = std::numeric_limits<double>::max();
    max_temp = std::numeric_limits<double>::lowest();
    for (size_t i = 1; i < nb_x + 1; ++i) {
        for (size_t j = 1; j < nb_y + 1; ++j) {
            min_temp = std::min(min_temp, u[i][j]);
            max_temp = std::max(max_temp, u[i][j]);
        }
    }
}

inline void compute_min_max_temp_3d(const std::vector<std::vector<std::vector<double>>>& u,
                                    size_t nb_x, size_t nb_y, size_t nb_z,
                                    double& min_temp, double& max_temp)
{
    min_temp = std::numeric_limits<double>::max();
    max_temp = std::numeric_limits<double>::lowest();
    for (size_t i = 1; i < nb_x + 1; ++i) {
        for (size_t j = 1; j < nb_y + 1; ++j) {
            for (size_t k = 1; k < nb_z + 1; ++k) {
                min_temp = std::min(min_temp, u[i][j][k]);
                max_temp = std::max(max_temp, u[i][j][k]);
            }
        }
    }
}

#endif
