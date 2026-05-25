#include <cmath>
#include <fstream>
#include <getopt.h>
#include <iomanip>
#include <iostream>
#include <vector>
#include <string>

#include "init_field.h"

double NB_X = 80.0;
double NB_T = 5000.0;
double D = 2.3 * 1e-5;
double DT = 0.1;

bool USE_FINITE_VOLUME_METHOD = false;

std::string out_filename = "output.txt";

InitFieldConfig init_cfg;

using std::cout, std::cerr;
using std::setprecision;
using std::stod;
using std::vector;

int print_usage(char *exec)
{
    printf("Heat Equation 1D\n");
    printf("Usage : %s [-vxtdomacwfh]\n", exec);
    printf("\n");
    printf("Options : \n"
           " -v Use Finite Volume Method. Default : Finite Element Method.\n"
           " -x Set the number of spatial grid points. Default : %.0f\n"
           " -t Set the number of temporal grid points. Default : %.0f\n"
           " -d Set the thermal diffusivity coefficient. Default : %.2e\n"
           " -o Set the output filename. Default : %s\n"
           "\n"
           "Initial field options:\n"
           " --init-mode=<mode>     Initial field mode: point|gauss|rect|sin. Default: gauss\n"
           " --init-amp=<value>     Amplitude/peak temperature. Default: 100\n"
           " --init-center-x=<val>  Center x position. Default: center\n"
           " --init-width=<val>     Width/sigma for gauss/rect. Default: 10\n"
           " --init-freq=<val>      Frequency for sin mode. Default: 1\n"
           " --init-bg=<val>        Background temperature. Default: 0\n"
           "\n"
           " -h, --help Show this message and exit\n",
           NB_X, NB_T, D, out_filename.c_str());
    return 0;
}

double compute_total_temp(vector<vector<double>> u, size_t t)
{
    double sum = 0.0;
    for (size_t i = 1; i < NB_X + 1; ++i) {
        sum += u[t][i];
    }
    return sum;
}

void set_boundary_conditions(vector<vector<double>> &u)
{
    double ux0 = 0;
    double uxa = 0;
    for (size_t j = 0; j < NB_T; ++j) {
        u[j][0] = ux0;
        u[j][NB_X + 1] = uxa;
    }
}

void update_periodic_boundaries(vector<vector<double>> &u, size_t t)
{
    u[t][0] = u[t][NB_X];
    u[t][NB_X + 1] = u[t][1];
}

double F(vector<vector<double>> const &u, size_t t, int i, int orient_x)
{
    return (u[t][i + orient_x] - u[t][i]);
}

int main(int argc, char *argv[])
{
    const char *short_options = "hvx:t:d:o:";
    const struct option long_options[] = {
        { "use_finite_volume_method", no_argument, nullptr, 'v' },
        { "spatial_points", required_argument, 0, 'x' },
        { "temporal_points", required_argument, 0, 't' },
        { "thermal_diffusivity_coefficient", required_argument, 0, 'd' },
        { "output_filename", required_argument, nullptr, 'o' },
        { "init-mode", required_argument, nullptr, 0 },
        { "init-amp", required_argument, nullptr, 0 },
        { "init-center-x", required_argument, nullptr, 0 },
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
            case 't':
                NB_T = stod(optarg);
                break;
            case 'd':
                D = stod(optarg);
                break;
            case 'o':
                out_filename = optarg;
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
        validate_config(init_cfg, 1);
    } catch (const std::invalid_argument& e) {
        cerr << e.what();
        return 1;
    }

    double DX = 1 / (NB_X + 1);

    double r = D * DT / (DX * DX);
    if (r > 0.5) {
        cerr << "Stability condition is not met : " << r << "\n";
        return 1;
    }

    cerr << "Configuration : \n";
    cerr << "  Using Finite " << (USE_FINITE_VOLUME_METHOD == true ? "Volume" : "Element")
         << " method\n";
    cerr << "  Spatial Points (nb_x)     : " << NB_X << "\n";
    cerr << "  Temporal Points (nb_t)    : " << NB_T << "\n";
    cerr << "  Thermal diffusivity (d)   : " << D << "\n";
    cerr << "  Step in x (dx)            : " << DX << "\n";
    cerr << "  Step in t (dt)            : " << DT << "\n";
    cerr << "  Init field mode           : " << init_cfg.mode_display(1) << "\n";
    cerr << "  Init field amplitude      : " << init_cfg.amplitude << "\n";
    cerr << "  Init field background     : " << init_cfg.background << "\n";

    cerr << "  Stability indicator       : " << r << "\n\n";

    vector<vector<double>> u(NB_T, vector<double>(NB_X + 2, 0));

    apply_init_field_1d(u, static_cast<size_t>(NB_X), init_cfg);

    double initial_temp = compute_total_temp(u, 0);
    printf("Initial total temperature   : %.7e\n", initial_temp);

    for (size_t t = 0; t < NB_T - 1; ++t) {
        update_periodic_boundaries(u, t);

        if (USE_FINITE_VOLUME_METHOD) {
            for (size_t i = 1; i < NB_X + 1; ++i) {
                u[t + 1][i] = u[t][i] + r * (F(u, t, i, 1) - F(u, t, i - 1, 1));
            }
        }
        else {
            for (size_t i = 1; i < NB_X + 1; ++i) {
                u[t + 1][i] = u[t][i] + r * (u[t][i - 1] + -2.0 * u[t][i] + u[t][i + 1]);
            }
        }
    }

    double total_temp = compute_total_temp(u, NB_T - 1);
    double mass_change = fabs(initial_temp - total_temp);
    printf("Total temperature at t=%.0f : %.7e, change in mass: %.1e (should be close to 0)\n",
           NB_T, total_temp, mass_change);

    std::ofstream out_file(out_filename);
    if (!out_file.is_open()) {
        cerr << "Error opening output file\n";
        return 1;
    }

    out_file << build_metadata_line(init_cfg, 1) << "\n";

    for (size_t j = 0; j < NB_T; ++j) {
        for (size_t i = 0; i < NB_X + 2; ++i) {
            out_file << setprecision(3) << u[j][i] << " ";
        }
        out_file << "\n";
    }

    cout << "Results written to " << out_filename << "\n";

    return 0;
}
