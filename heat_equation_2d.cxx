#include "heat_equation_common.h"
#include <getopt.h>

double NB_X = 200;
double NB_Y = 200;
double NB_Z = 0;
double NB_T = 2000;
double D = 2.3e-5;
double DT = 0.001;

bool USE_FINITE_VOLUME_METHOD = false;

int write_interval = 0;
std::string out_filename = "output.txt";

using std::cout;
using std::min, std::sqrt;
using std::stod;

using Grid2D = vector<vector<double>>;

template <>
void write_results<Grid2D>(Grid2D u, size_t step)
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

template <>
double compute_total_temp<Grid2D>(Grid2D u)
{
    double sum = 0.0;
    for (size_t i = 1; i < NB_X + 1; ++i) {
        for (size_t j = 1; j < NB_Y + 1; ++j) {
            sum += u[i][j];
        }
    }
    return sum;
}

template <>
void ensure_mass_conservation<Grid2D>(double initial_temp, Grid2D const &u, size_t t)
{
    double total_temp = compute_total_temp(u);
    double mass_change = fabs(initial_temp - total_temp);
    printf("t=%ld Total temperature : %.7e, change in mass: %.1e (should be close to 0)\n", t,
           total_temp, mass_change);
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
           " -h, --help Show this message and exit\n",
           NB_X, NB_Y, NB_T, D, out_filename.c_str());
    return 0;
}

void set_init_conditions(vector<vector<double>> &u)
{
    double center_x = (NB_X + 1) / 2.0;
    double center_y = (NB_Y + 1) / 2.0;
    double radius = min(center_x, center_y) / 4;

    for (size_t i = 0; i < NB_X + 2; ++i) {
        for (size_t j = 0; j < NB_Y + 2; ++j) {
            double distance =
                sqrt((i - center_x) * (i - center_x) + (j - center_y) * (j - center_y));
            if (distance <= radius) {
                u[i][j] = 100.0;
            }
        }
    }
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

struct StabilityCoeffs {
    double a, b, c;
    double stability;
    double DX, DY;
    double DX2, DY2;
};

StabilityCoeffs compute_stability_coefficients()
{
    StabilityCoeffs coeffs;
    coeffs.DX = 1 / (NB_X + 1);
    coeffs.DY = 1 / (NB_Y + 1);
    coeffs.DX2 = coeffs.DX * coeffs.DX;
    coeffs.DY2 = coeffs.DY * coeffs.DY;

    coeffs.a = D * DT / coeffs.DX2;
    coeffs.b = D * DT / coeffs.DY2;
    coeffs.c = (1 - 2 * coeffs.a - 2 * coeffs.b);

    coeffs.stability = coeffs.a + coeffs.b;

    return coeffs;
}

bool check_stability(StabilityCoeffs const &coeffs)
{
    if (coeffs.stability > 0.5) {
        cerr << "Stability condition is not met (a + b = " << coeffs.stability << " > 0.5)\n";
        return false;
    }
    return true;
}

void print_configuration(StabilityCoeffs const &coeffs)
{
    print_configuration_base(coeffs);
    cerr << "  Stability indicator           : " << coeffs.stability << "\n\n";
}

void update_interior_finite_element(vector<vector<double>> const &u,
                                     vector<vector<double>> &u_next,
                                     StabilityCoeffs const &coeffs)
{
    for (size_t i = 1; i < NB_X + 1; ++i) {
        for (size_t j = 1; j < NB_Y + 1; ++j) {
            u_next[i][j] = coeffs.a * (u[i + 1][j] + u[i - 1][j]) +
                           coeffs.b * (u[i][j + 1] + u[i][j - 1]) +
                           coeffs.c * u[i][j];
        }
    }
}

void update_interior_finite_volume(vector<vector<double>> const &u,
                                    vector<vector<double>> &u_next,
                                    StabilityCoeffs const &coeffs)
{
    for (size_t j = 1; j < NB_Y + 1; ++j) {
        for (size_t i = 1; i < NB_X + 1; ++i) {
            u_next[i][j] = u[i][j] + coeffs.a * (F(u, i, j, 1, 0) - F(u, i - 1, j, 1, 0)) +
                           coeffs.b * (F(u, i, j, 0, 1) - F(u, i, j - 1, 0, 1));
        }
    }
}

void update_interior_cells(vector<vector<double>> const &u,
                            vector<vector<double>> &u_next,
                            StabilityCoeffs const &coeffs)
{
    if (USE_FINITE_VOLUME_METHOD) {
        update_interior_finite_volume(u, u_next, coeffs);
    } else {
        update_interior_finite_element(u, u_next, coeffs);
    }
}

void refresh_boundaries(vector<vector<double>> &u)
{
    update_periodic_boundaries(u);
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

    vector<vector<double>> u(NB_X + 2, vector<double>(NB_Y + 2, 0));
    set_init_conditions(u);

    vector<vector<double>> u_next(u);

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
