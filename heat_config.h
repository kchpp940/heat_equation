#ifndef HEAT_CONFIG_H
#define HEAT_CONFIG_H

#include <climits>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <getopt.h>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

struct HeatConfig {
    int nb_x = 80;
    int nb_y = 0;
    int nb_z = 0;
    int nb_t = 5000;
    double D = 2.3e-5;
    double dt = 0.1;
    bool use_finite_volume = false;
    int write_interval = 0;
    std::string out_filename = "output.txt";

    double dx = 0.0;
    double dy = 0.0;
    double dz = 0.0;
    double stability = 0.0;
};

enum ConfigDimension {
    CONFIG_1D = 1,
    CONFIG_2D = 2,
    CONFIG_3D = 3
};

inline void compute_derived_values(HeatConfig& cfg, int dim)
{
    cfg.dx = 1.0 / (cfg.nb_x + 1);
    double dx2 = cfg.dx * cfg.dx;

    if (dim >= 2) {
        cfg.dy = 1.0 / (cfg.nb_y + 1);
        double dy2 = cfg.dy * cfg.dy;
        if (dim == 2) {
            cfg.stability = cfg.D * cfg.dt * (dx2 + dy2) / (dx2 * dy2);
        } else {
            cfg.dz = 1.0 / (cfg.nb_z + 1);
            cfg.stability = cfg.D * cfg.dt * (dx2 + dy2) / (dx2 * dy2);
        }
    } else {
        cfg.stability = cfg.D * cfg.dt / dx2;
    }
}

inline int print_usage(const char* exec, int dim, const HeatConfig& defaults)
{
    const char* dim_str = (dim == 1) ? "1D" : (dim == 2) ? "2D" : "3D";
    printf("Heat Equation %s\n", dim_str);

    std::string usage_opts = "hv";
    if (dim >= 1) usage_opts += "x:";
    if (dim >= 2) usage_opts += "y:";
    if (dim >= 3) usage_opts += "z:";
    usage_opts += "t:d:o:";
    if (dim >= 2) usage_opts += "w:";

    printf("Usage : %s [-%s]\n", exec, usage_opts.c_str());
    printf("\n");
    printf("Options : \n"
           " -v Use Finite Volume Method. Default : Finite Element Method.\n");

    if (dim >= 1)
        printf(" -x Set the number of spatial grid points in the X axis. Default : %d\n",
               defaults.nb_x);
    if (dim >= 2)
        printf(" -y Set the number of spatial grid points in the Y axis. Default : %d\n",
               defaults.nb_y);
    if (dim >= 3)
        printf(" -z Set the number of spatial grid points in the Z axis. Default : %d\n",
               defaults.nb_z);

    printf(" -t Set the number of temporal grid points. Default : %d\n"
           " -d Set the thermal diffusivity coefficient. Default : %.2e\n"
           " -o Set the output filename. Default : %s\n",
           defaults.nb_t, defaults.D, defaults.out_filename.c_str());

    if (dim >= 2)
        printf(" -w Set the interval between each data write. Default : only write final result\n");

    printf(" -h, --help Show this message and exit\n");
    return 0;
}

inline bool parse_positive_int(const char* s, int& result)
{
    char* end = nullptr;
    long val = std::strtol(s, &end, 10);
    if (end == s || *end != '\0' || val <= 0 || val > INT_MAX)
        return false;
    result = static_cast<int>(val);
    return true;
}

inline bool parse_non_negative_int(const char* s, int& result)
{
    char* end = nullptr;
    long val = std::strtol(s, &end, 10);
    if (end == s || *end != '\0' || val < 0 || val > INT_MAX)
        return false;
    result = static_cast<int>(val);
    return true;
}

inline bool parse_positive_double(const char* s, double& result)
{
    char* end = nullptr;
    double val = std::strtod(s, &end);
    if (end == s || *end != '\0' || !std::isfinite(val) || val <= 0.0)
        return false;
    result = val;
    return true;
}

inline bool parse_error(const char* msg)
{
    std::cerr << "error: " << msg << "\n";
    return false;
}

inline bool parse_args(int argc, char* argv[], HeatConfig& cfg, int dim,
                      const HeatConfig& defaults)
{
    std::string short_options = "hv";
    if (dim >= 1) short_options += "x:";
    if (dim >= 2) short_options += "y:";
    if (dim >= 3) short_options += "z:";
    short_options += "t:d:o:";
    if (dim >= 2) short_options += "w:";

    std::vector<option> long_options;
    long_options.push_back({ "use_finite_volume_method", no_argument, nullptr, 'v' });
    if (dim >= 1)
        long_options.push_back({ "spatial_x_points", required_argument, 0, 'x' });
    if (dim >= 2)
        long_options.push_back({ "spatial_y_points", required_argument, 0, 'y' });
    if (dim >= 3)
        long_options.push_back({ "spatial_z_points", required_argument, 0, 'z' });
    long_options.push_back({ "temporal_points", required_argument, 0, 't' });
    long_options.push_back({ "thermal_diffusivity_coefficient", required_argument, 0, 'd' });
    long_options.push_back({ "output_filename", required_argument, nullptr, 'o' });
    if (dim >= 2)
        long_options.push_back({ "write_interval", required_argument, nullptr, 'w' });
    long_options.push_back({ "help", no_argument, nullptr, 'h' });
    long_options.push_back({ nullptr, 0, nullptr, 0 });

    int option;
    while ((option = getopt_long_only(argc, argv, short_options.c_str(),
                                      long_options.data(), nullptr)) != -1) {
        switch (option) {
            case 'h':
                print_usage(argv[0], dim, defaults);
                exit(0);
            case 'x':
                if (!parse_positive_int(optarg, cfg.nb_x))
                    return parse_error("nb_x must be a positive integer");
                break;
            case 'y':
                if (dim >= 2) {
                    if (!parse_positive_int(optarg, cfg.nb_y))
                        return parse_error("nb_y must be a positive integer");
                }
                break;
            case 'z':
                if (dim >= 3) {
                    if (!parse_positive_int(optarg, cfg.nb_z))
                        return parse_error("nb_z must be a positive integer");
                }
                break;
            case 't':
                if (!parse_positive_int(optarg, cfg.nb_t))
                    return parse_error("nb_t must be a positive integer");
                break;
            case 'd':
                if (!parse_positive_double(optarg, cfg.D))
                    return parse_error("D must be a positive finite number");
                break;
            case 'o':
                cfg.out_filename = optarg;
                break;
            case 'w':
                if (dim >= 2) {
                    if (!parse_non_negative_int(optarg, cfg.write_interval))
                        return parse_error("write_interval must be a non-negative integer");
                } else {
                    return parse_error("unknown option");
                }
                break;
            case 'v':
                cfg.use_finite_volume = true;
                break;
            default:
                return parse_error("unknown option");
        }
    }

    compute_derived_values(cfg, dim);
    return true;
}

inline void print_config(const HeatConfig& cfg, int dim)
{
    std::cerr << "Configuration : \n";
    std::cerr << "  Using Finite " << (cfg.use_finite_volume ? "Volume" : "Element")
              << " method\n";
    std::cerr << "  Spatial Points X axis (nb_x)  : " << cfg.nb_x << "\n";
    if (dim >= 2)
        std::cerr << "  Spatial Points Y axis (nb_y)  : " << cfg.nb_y << "\n";
    if (dim >= 3)
        std::cerr << "  Spatial Points Z axis (nb_z)  : " << cfg.nb_z << "\n";
    std::cerr << "  Temporal Points (nb_t)        : " << cfg.nb_t << "\n";
    std::cerr << "  Thermal diffusivity (d)       : " << cfg.D << "\n";
    std::cerr << "  Step in x (dx)                : " << cfg.dx << "\n";
    if (dim >= 2)
        std::cerr << "  Step in y (dy)                : " << cfg.dy << "\n";
    if (dim >= 3)
        std::cerr << "  Step in z (dz)                : " << cfg.dz << "\n";
    std::cerr << "  Step in t (dt)                : " << cfg.dt << "\n";

    if (cfg.write_interval)
        std::cerr << "  Write interval                : " << cfg.write_interval << "\n";

    std::cerr << "  Stability indicator           : " << cfg.stability << "\n\n";
}

inline bool check_stability(const HeatConfig& cfg)
{
    double max_stability = (cfg.use_finite_volume) ? 0.5 : 0.5;
    if (cfg.stability > max_stability) {
        std::cerr << "error: stability condition not met : " << cfg.stability << "\n";
        return false;
    }
    return true;
}

inline bool init_output_file(const std::string& filename)
{
    std::ofstream out_file(filename);
    if (!out_file.is_open()) {
        std::cerr << "error: cannot open output file\n";
        return false;
    }
    return true;
}

#endif
