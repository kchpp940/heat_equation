#include "heat_equation_common.h"
#include <getopt.h>

double NB_X = 100;
double NB_Y = 100;
double NB_Z = 100;
double NB_T = 100;

double D = 2.3e-5;
double DT = 0.01;

bool USE_FINITE_VOLUME_METHOD = false;

int write_interval = 0;
std::string out_filename = "output.txt";

using std::cout;
using std::min, std::sqrt;
using std::stod;

using Grid3D = vector<vector<vector<double>>>;

template <>
void write_results<Grid3D>(Grid3D u, size_t step)
{
    std::ofstream out_file;
    out_file.open(out_filename, std::ios::app);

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

    printf("t=%ld written to %s\n", step, out_filename.c_str());
}

template <>
double compute_total_temp<Grid3D>(Grid3D u)
{
    double sum = 0.0;
    for (size_t i = 1; i < NB_X + 1; ++i) {
        for (size_t j = 1; j < NB_Y + 1; ++j) {
            for (size_t k = 1; k < NB_Z + 1; ++k) {
                sum += u[i][j][k];
            }
        }
    }
    return sum;
}

template <>
void ensure_mass_conservation<Grid3D>(double initial_temp, Grid3D const &u, size_t t)
{
    double total_temp = compute_total_temp(u);
    double mass_change = fabs(initial_temp - total_temp);
    printf("t=%ld Total temperature : %.7e, change in mass: %.1e (should be close to 0)\n", t,
           total_temp, mass_change);
}

int print_usage(char *exec)
{
    printf("Heat Equation 3D\n");
    printf("Usage : %s [-xyztdowh]\n", exec);
    printf("\n");
    printf("Options : \n"
           " -v Use Finite Volume Method. Default : Finite Element Method.\n"
           " -x Set the number of spatial grid points in the X axis. Default : %.0f\n"
           " -y Set the number of spatial grid points in the Y axis. Default : %.0f\n"
           " -z Set the number of spatial grid points in the Z axis. Default : %.0f\n"
           " -t Set the number of temporal grid points. Default : %.0f\n"
           " -d Set the thermal diffusivity coefficient. Default : %.2f\n"
           " -o Set the output filename. Default : %s\n"
           " -w Set the interval between each data write. Default : only write final result"
           "\n"
           " -h, --help Show this message and exit\n",
           NB_X, NB_Y, NB_Z, NB_T, D, out_filename.c_str());
    return 0;
}

void set_init_conditions(vector<vector<vector<double>>> &u)
{
    double center_x = (NB_X + 1) / 2.0;
    double center_y = (NB_Y + 1) / 2.0;
    double center_z = (NB_Z + 1) / 2.0;
    double radius = min(center_x, min(center_y, center_z)) / 1.5;

    for (size_t i = 0; i < NB_X + 2; ++i) {
        for (size_t j = 0; j < NB_Y + 2; ++j) {
            for (size_t k = 0; k < NB_Z + 2; ++k) {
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

void set_boundary_conditions(vector<vector<vector<double>>> &u)
{
    double ux0 = 40;
    double uxa = 0;
    double uy0 = 40;
    double uya = 0;
    double uz0 = 40;
    double uza = 0;

    for (size_t j = 0; j < NB_Y + 2; ++j) {
        for (size_t k = 0; k < NB_Y + 2; ++k) {
            u[0][j][k] = ux0;
            u[NB_X + 1][j][k] = uxa;
        }
    }

    for (size_t i = 0; i < NB_X + 2; ++i) {
        for (size_t k = 0; k < NB_Z + 2; ++k) {
            u[i][0][k] = uy0;
            u[i][NB_Y + 1][k] = uya;
        }
    }

    for (size_t i = 0; i < NB_X + 2; ++i) {
        for (size_t j = 0; j < NB_Y + 2; ++j) {
            u[i][j][0] = uz0;
            u[i][j][NB_Z + 1] = uza;
        }
    }
}

void update_periodic_boundaries(vector<vector<vector<double>>> &u)
{
    for (size_t j = 0; j < NB_Y + 2; ++j) {
        for (size_t k = 0; k < NB_Z + 2; ++k) {
            u[0][j][k] = u[NB_X][j][k];
            u[NB_X + 1][j][k] = u[1][j][k];
        }
    }
    for (size_t i = 0; i < NB_X + 2; ++i) {
        for (size_t k = 0; k < NB_Z + 2; ++k) {
            u[i][0][k] = u[i][NB_Y][k];
            u[i][NB_Y + 1][k] = u[i][1][k];
        }
    }
    for (size_t i = 0; i < NB_X + 2; ++i) {
        for (size_t j = 0; j < NB_Y + 2; ++j) {
            u[i][j][0] = u[i][j][NB_Z];
            u[i][j][NB_Z + 1] = u[i][j][1];
        }
    }
}

double F(vector<vector<vector<double>>> const &u, int i, int j, int k, int orient_x, int orient_y,
         int orient_z)
{
    return (u[i + orient_x][j + orient_y][k + orient_z] - u[i][j][k]);
}

struct StabilityCoeffs {
    double a, b, c, d;
    double stability;
    double DX, DY, DZ;
    double DX2, DY2, DZ2;
};

StabilityCoeffs compute_stability_coefficients()
{
    StabilityCoeffs coeffs;
    coeffs.DX = 1 / (NB_X + 1);
    coeffs.DY = 1 / (NB_Y + 1);
    coeffs.DZ = 1 / (NB_Z + 1);
    coeffs.DX2 = coeffs.DX * coeffs.DX;
    coeffs.DY2 = coeffs.DY * coeffs.DY;
    coeffs.DZ2 = coeffs.DZ * coeffs.DZ;

    coeffs.a = D * DT / coeffs.DX2;
    coeffs.b = D * DT / coeffs.DY2;
    coeffs.c = D * DT / coeffs.DZ2;
    coeffs.d = (1 - 2 * coeffs.a - 2 * coeffs.b - 2 * coeffs.c);

    coeffs.stability = coeffs.a + coeffs.b + coeffs.c;

    return coeffs;
}

bool check_stability(StabilityCoeffs const &coeffs)
{
    if (coeffs.stability > 0.5) {
        cerr << "Stability condition is not met (a + b + c = " << coeffs.stability << " > 0.5)\n";
        return false;
    }
    return true;
}

void print_configuration(StabilityCoeffs const &coeffs)
{
    print_configuration_base(coeffs);
    cerr << "  Spatial Points Z axis (nb_z)  : " << NB_Z << "\n";
    cerr << "  Step in z (dz)                : " << coeffs.DZ << "\n";
    cerr << "  Stability indicator           : " << coeffs.stability << "\n\n";
}

void update_interior_finite_element(vector<vector<vector<double>>> const &u,
                                     vector<vector<vector<double>>> &u_next,
                                     StabilityCoeffs const &coeffs)
{
    for (size_t i = 1; i < NB_X + 1; ++i) {
        for (size_t j = 1; j < NB_Y + 1; ++j) {
            for (size_t k = 1; k < NB_Z + 1; ++k) {
                u_next[i][j][k] = coeffs.a * (u[i + 1][j][k] + u[i - 1][j][k]) +
                                  coeffs.b * (u[i][j + 1][k] + u[i][j - 1][k]) +
                                  coeffs.c * (u[i][j][k + 1] + u[i][j][k - 1]) +
                                  coeffs.d * u[i][j][k];
            }
        }
    }
}

void update_interior_finite_volume(vector<vector<vector<double>>> const &u,
                                    vector<vector<vector<double>>> &u_next,
                                    StabilityCoeffs const &coeffs)
{
    for (size_t i = 1; i < NB_X + 1; ++i) {
        for (size_t j = 1; j < NB_Y + 1; ++j) {
            for (size_t k = 1; k < NB_Z + 1; ++k) {
                u_next[i][j][k] =
                    u[i][j][k] + coeffs.a * (F(u, i, j, k, 1, 0, 0) - F(u, i - 1, j, k, 1, 0, 0)) +
                    coeffs.b * (F(u, i, j, k, 0, 1, 0) - F(u, i, j - 1, k, 0, 1, 0)) +
                    coeffs.c * (F(u, i, j, k, 0, 0, 1) - F(u, i, j, k - 1, 0, 0, 1));
            }
        }
    }
}

void update_interior_cells(vector<vector<vector<double>>> const &u,
                            vector<vector<vector<double>>> &u_next,
                            StabilityCoeffs const &coeffs)
{
    if (USE_FINITE_VOLUME_METHOD) {
        update_interior_finite_volume(u, u_next, coeffs);
    } else {
        update_interior_finite_element(u, u_next, coeffs);
    }
}

void refresh_boundaries(vector<vector<vector<double>>> &u)
{
    update_periodic_boundaries(u);
}

int main(int argc, char *argv[])
{
    const char *short_options = "hvx:y:z:t:d:o:w:";
    const struct option long_options[] = {
        { "use_finite_volume_method", no_argument, nullptr, 'v' },
        { "spatial_x_points", required_argument, 0, 'x' },
        { "spatial_y_points", required_argument, 0, 'y' },
        { "spatial_z_points", required_argument, 0, 'z' },
        { "temporal_points", required_argument, 0, 't' },
        { "thermal_diffusivity_coefficient", required_argument, 0, 'd' },
        { "output_filename", required_argument, nullptr, 'o' },
        { "write_interval", required_argument, nullptr, 'w' },
        { "help", no_argument, nullptr, 'h' },
        { nullptr, 0, nullptr, 0 }
    };

    int option;
    while ((option = getopt_long_only(argc, argv, short_options, long_options, nullptr)) != -1) {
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
            case 'z':
                NB_Z = stod(optarg);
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
            default:
                cerr << "Unknown option\n";
                return 1;
        }
    }

    std::ofstream out_file(out_filename);
    if (!out_file.is_open()) {
        cerr << "Error opening output file\n";
        exit(1);
    }

    StabilityCoeffs coeffs = compute_stability_coefficients();
    if (!check_stability(coeffs)) {
        return 1;
    }

    print_configuration(coeffs);

    vector<vector<vector<double>>> u(NB_X + 2,
                                     vector<vector<double>>(NB_Y + 2, vector<double>(NB_Z + 2, 0)));
    set_init_conditions(u);

    vector<vector<vector<double>>> u_next(u);

    double initial_temp = compute_total_temp(u);
    printf("Initial total temperature       : %.7e\n", initial_temp);

    trigger_write_frame(u, 0, initial_temp);

    for (size_t t = 0; t < NB_T; ++t) {
        refresh_boundaries(u);
        update_interior_cells(u, u_next, coeffs);
        u.swap(u_next);
        trigger_write_frame(u, t + 1, initial_temp);
    }

    trigger_final_write(u, initial_temp);

    return 0;
}
