#include <cmath>
#include <fstream>
#include <getopt.h>
#include <iomanip>
#include <iostream>
#include <vector>
#include <string>

#include "init_field.h"

double NB_X = 200;
double NB_Y = 200;
double NB_T = 2000;
double D = 2.3e-5;
double DT = 0.001;

double DX2;
double DY2;

bool USE_FINITE_VOLUME_METHOD = false;

int write_interval = 0;
std::string out_filename = "output.txt";

InitFieldConfig init_cfg;

using std::cout, std::cerr;
using std::min, std::sqrt;
using std::setprecision;
using std::stod;
using std::vector;

void write_results(vector<vector<double>> u, size_t step)
{
    std::ofstream out_file;
    out_file.open(out_filename, std::ios::app);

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

    printf("t=%ld written to %s\n", step, out_filename.c_str());
}

int print_usage(char *exec)
{
    printf("Heat Equation 2D\n");
    printf("Usage : %s [-vxytdowh]\n", exec);
    printf("\n");
    printf("Options : \n"
           " -v Use Finite Volume Method. Default : Finite Element Method.\n"
           " -x Set the number of spatial grid points in the X axis. Default : %.0f\n"
           " -y Set the number of spatial grid points in the Y axis. Default : %.0f\n"
           " -t Set the number of temporal grid points. Default : %.0f\n"
           " -d Set the thermal diffusivity coefficient. Default : %.2e\n"
           " -o Set the output filename. Default : %s\n"
           " -w Set the interval between each data write. Default : only write final result"
           "\n"
           "Initial field options:\n"
           " --init-mode=<mode>     Initial field mode: point|gauss|rect|sin. Default: gauss\n"
           " --init-amp=<value>     Amplitude/peak temperature. Default: 100\n"
           " --init-center-x=<val>  Center x position. Default: center\n"
           " --init-center-y=<val>  Center y position. Default: center\n"
           " --init-width=<val>     Width/sigma for gauss/rect. Default: 10\n"
           " --init-freq=<val>      Frequency for sin mode. Default: 1\n"
           " --init-bg=<val>        Background temperature. Default: 0\n"
           "\n"
           " -h, --help Show this message and exit\n",
           NB_X, NB_Y, NB_T, D, out_filename.c_str());
    return 0;
}

double compute_total_temp(vector<vector<double>> u)
{
    double sum = 0.0;
    for (size_t i = 1; i < NB_X + 1; ++i) {
        for (size_t j = 1; j < NB_Y + 1; ++j) {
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

void set_boundary_conditions(vector<vector<double>> &u)
{
    double ux0 = 40;
    double uxa = 40;
    double uy0 = 40;
    double uya = 40;

    for (size_t j = 0; j < NB_Y + 2; ++j) {
        u[0][j] = ux0;
        u[NB_X + 1][j] = uxa;
    }
    for (size_t i = 0; i < NB_X + 2; ++i) {
        u[i][0] = uy0;
        u[i][NB_Y + 1] = uya;
    }
}

void update_periodic_boundaries(vector<vector<double>> &u)
{
    for (size_t i = 0; i < NB_X + 2; ++i) {
        u[i][0] = u[i][NB_Y];
        u[i][NB_Y + 1] = u[i][1];
    }
    for (size_t j = 0; j < NB_Y + 2; ++j) {
        u[0][j] = u[NB_X][j];
        u[NB_X + 1][j] = u[1][j];
    }
}

double F(vector<vector<double>> const &u, int i, int j, int orient_x, int orient_y)
{
    return (u[i + orient_x][j + orient_y] - u[i][j]);
}

int main(int argc, char *argv[])
{
    const char *short_options = "hvx:y:t:d:o:w:";
    const struct option long_options[] = {
        { "use_finite_volume_method", no_argument, nullptr, 'v' },
        { "spatial_x_points", required_argument, 0, 'x' },
        { "spatial_y_points", required_argument, 0, 'y' },
        { "temporal_points", required_argument, 0, 't' },
        { "thermal_diffusivity_coefficient", required_argument, 0, 'd' },
        { "output_filename", required_argument, nullptr, 'o' },
        { "write_interval", required_argument, nullptr, 'w' },
        { "init-mode", required_argument, nullptr, 0 },
        { "init-amp", required_argument, nullptr, 0 },
        { "init-center-x", required_argument, nullptr, 0 },
        { "init-center-y", required_argument, nullptr, 0 },
        { "init-width", required_argument, nullptr, 0 },
        { "init-freq", required_argument, nullptr, 0 },
        { "init-bg", required_argument, nullptr, 0 },
        { "help", no_argument, nullptr, 'h' },
        { nullptr, 0, nullptr, 0 }
    };

    int option;
    int option_index = 0;
    while ((option = getopt_long_only(argc, argv, short_options, long_options, &option_index)) != -1) {
        switch (option) {
            case 'h':
                return print_usage(argv[0]);
                break;
            case 'x':
                NB_X = stod(optarg);
                break;
            case 'y':
                NB_Y = stod(optarg);
                break;
            case 't':
                NB_T = stod(optarg);
                break;
            case 'd':
                D = stod(optarg);
                break;
            case 'o':
                out_filename = optarg;
                break;
            case 'w':
                write_interval = stod(optarg);
                break;
            case 'v':
                USE_FINITE_VOLUME_METHOD = true;
                break;
            case 0: {
                std::string opt_name = long_options[option_index].name;
                if (opt_name == "init-mode") {
                    InitFieldMode m = InitFieldConfig::string_to_mode(optarg);
                    if (m == INIT_UNKNOWN) {
                        cerr << "Unknown init mode: " << optarg << "\n";
                        return 1;
                    }
                    init_cfg.mode = m;
                } else if (opt_name == "init-amp") {
                    init_cfg.amplitude = stod(optarg);
                    init_cfg.amplitude_set = true;
                } else if (opt_name == "init-center-x") {
                    init_cfg.center_x = stod(optarg);
                    init_cfg.center_x_set = true;
                } else if (opt_name == "init-center-y") {
                    init_cfg.center_y = stod(optarg);
                    init_cfg.center_y_set = true;
                } else if (opt_name == "init-width") {
                    init_cfg.width = stod(optarg);
                    init_cfg.width_set = true;
                } else if (opt_name == "init-freq") {
                    init_cfg.frequency = stod(optarg);
                    init_cfg.frequency_set = true;
                } else if (opt_name == "init-bg") {
                    init_cfg.background = stod(optarg);
                    init_cfg.background_set = true;
                }
                break;
            }
            default:
                cerr << "Unknown option\n";
                return 1;
        }
    }

    try {
        validate_config(init_cfg, 2);
    } catch (const std::invalid_argument& e) {
        cerr << e.what();
        return 1;
    }

    std::ofstream out_file(out_filename);
    if (!out_file.is_open()) {
        cerr << "Error opening output file\n";
        exit(1);
    }

    out_file << build_metadata_line(init_cfg, 2) << "\n";
    out_file.close();

    double DX = 1 / (NB_X + 1);
    double DY = 1 / (NB_Y + 1);
    DX2 = DX * DX;
    DY2 = DY * DY;

    double stability = D * DT * (DX2 + DY2) / (DX2 * DY2);
    if (stability > 0.5) {
        cerr << "Stability condition is not met : " << stability << "\n";
        return 1;
    }

    cerr << "Configuration : \n";
    cerr << "  Using Finite " << (USE_FINITE_VOLUME_METHOD == true ? "Volume" : "Element")
         << " method\n";
    cerr << "  Spatial Points X axis (nb_x)  : " << NB_X << "\n";
    cerr << "  Spatial Points Y axis (nb_y)  : " << NB_Y << "\n";
    cerr << "  Temporal Points (nb_t)        : " << NB_T << "\n";
    cerr << "  Thermal diffusivity (d)       : " << D << "\n";
    cerr << "  Step in x (dx)                : " << DX << "\n";
    cerr << "  Step in y (dy)                : " << DY << "\n";
    cerr << "  Step in t (dt)                : " << DT << "\n";
    cerr << "  Init field mode               : " << init_cfg.mode_display(2) << "\n";
    cerr << "  Init field amplitude          : " << init_cfg.amplitude << "\n";
    cerr << "  Init field background         : " << init_cfg.background << "\n";

    if (write_interval)
        cerr << "  Write interval                : " << write_interval << "\n";

    cerr << "  Stability indicator           : " << stability << "\n\n";

    vector<vector<double>> u(NB_X + 2, vector<double>(NB_Y + 2, 0));

    apply_init_field_2d(u, static_cast<size_t>(NB_X), static_cast<size_t>(NB_Y), init_cfg);

    vector<vector<double>> u_next(u);

    double initial_temp = compute_total_temp(u);
    printf("Initial total temperature       : %.7e\n", initial_temp);

    if (write_interval)
        write_results(u, 0);

    double a = D * DT / DX2;
    double b = D * DT / DY2;
    double c = (1 - 2 * a - 2 * b);

    for (size_t t = 0; t < NB_T; ++t) {
        update_periodic_boundaries(u);

        if (USE_FINITE_VOLUME_METHOD) {
            for (size_t j = 1; j < NB_Y + 1; ++j) {
                for (size_t i = 1; i < NB_X + 1; ++i) {
                    u_next[i][j] = u[i][j] + a * (F(u, i, j, 1, 0) - F(u, i - 1, j, 1, 0)) +
                                   b * (F(u, i, j, 0, 1) - F(u, i, j - 1, 0, 1));
                }
            }
        }
        else {
            for (size_t i = 1; i < NB_X + 1; ++i) {
                for (size_t j = 1; j < NB_Y + 1; ++j) {
                    u_next[i][j] = a * (u[i + 1][j] + u[i - 1][j]) +
                                   b * (u[i][j + 1] + u[i][j - 1]) + c * u[i][j];
                }
            }
        }
        u.swap(u_next);

        if (write_interval && t % write_interval == 0 && t != 0) {
            ensure_mass_conservation(initial_temp, u, t);
            write_results(u, t);
        }
    }

    ensure_mass_conservation(initial_temp, u, (size_t)NB_T);
    write_results(u, NB_T);

    return 0;
}
