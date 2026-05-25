#include <cmath>
#include <fstream>
#include <getopt.h>
#include <iomanip>
#include <iostream>
#include <vector>

#include "boundary.h"

double NB_X = 100;
double NB_Y = 100;
double NB_Z = 100;
double NB_T = 100;

double D = 2.3e-5;
double DT = 0.01;

bool USE_FINITE_VOLUME_METHOD = false;

BoundaryMode BC_X = BOUNDARY_PERIODIC;
BoundaryMode BC_Y = BOUNDARY_PERIODIC;
BoundaryMode BC_Z = BOUNDARY_PERIODIC;

double STATIC_U_X0 = 40.0;
double STATIC_U_XA = 40.0;
double STATIC_U_Y0 = 40.0;
double STATIC_U_YA = 40.0;
double STATIC_U_Z0 = 40.0;
double STATIC_U_ZA = 40.0;

int write_interval = 0;
std::string out_filename = "output.txt";

using std::cout, std::cerr;
using std::min, std::sqrt;
using std::setprecision;
using std::stod;
using std::string;
using std::vector;

/* Write results
 * u : the state of the heatmap at step step
 * step : time step of simulation
 */
void write_results(vector<vector<vector<double>>> u, size_t step)
{
    // Output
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

/* Write metadata header to the output file.
 * The header line starts with "#META" so old readers that only look at
 * the first numeric fields of each data line remain compatible.
 * Tools aware of this format can parse bc-* / static-* key=value pairs.
 *
 * Must be called exactly once, right after clearing / opening the output
 * file and before any write_results() call.
 */
void write_metadata_3d()
{
    std::ofstream m(out_filename, std::ios::app);
    if (!m.is_open()) {
        cerr << "Error opening output file for metadata\n";
        exit(1);
    }
    m << "#META dim=3"
      << " nb_x=" << NB_X
      << " nb_y=" << NB_Y
      << " nb_z=" << NB_Z
      << " nb_t=" << NB_T
      << " D=" << D
      << " dt=" << DT
      << " method=" << (USE_FINITE_VOLUME_METHOD ? "fvm" : "fem")
      << " bc_x=" << boundary_mode_name(BC_X)
      << " bc_y=" << boundary_mode_name(BC_Y)
      << " bc_z=" << boundary_mode_name(BC_Z);
    if (BC_X == BOUNDARY_STATIC)
        m << " static_ux0=" << STATIC_U_X0
          << " static_uxa=" << STATIC_U_XA;
    if (BC_Y == BOUNDARY_STATIC)
        m << " static_uy0=" << STATIC_U_Y0
          << " static_uya=" << STATIC_U_YA;
    if (BC_Z == BOUNDARY_STATIC)
        m << " static_uz0=" << STATIC_U_Z0
          << " static_uza=" << STATIC_U_ZA;
    m << "\n";
    m.close();
}

/* Helper function : print usage */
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
           " -d Set the thermal diffusivity coefficient. Default : %.2e\n"
           " -o Set the output filename. Default : %s\n"
           " -w Set the interval between each data write. Default : only write final result"
           "\n"
           " --bc-x Boundary mode in the X axis (static|periodic|adiabatic). Default : periodic\n"
           " --bc-y Boundary mode in the Y axis (static|periodic|adiabatic). Default : periodic\n"
           " --bc-z Boundary mode in the Z axis (static|periodic|adiabatic). Default : periodic\n"
           " --static-ux0 Static boundary value at x=0. Default : %.1f\n"
           " --static-uxa Static boundary value at x=X. Default : %.1f\n"
           " --static-uy0 Static boundary value at y=0. Default : %.1f\n"
           " --static-uya Static boundary value at y=Y. Default : %.1f\n"
           " --static-uz0 Static boundary value at z=0. Default : %.1f\n"
           " --static-uza Static boundary value at z=Z. Default : %.1f\n"
           " -h, --help Show this message and exit\n",
           NB_X, NB_Y, NB_Z, NB_T, D, out_filename.c_str(),
           STATIC_U_X0, STATIC_U_XA, STATIC_U_Y0, STATIC_U_YA,
           STATIC_U_Z0, STATIC_U_ZA);
    return 0;
}

/* compute the total temperature in the simulation
 * u : the current state of the heatmap
 * sum : total heat of simulation
 */
double compute_total_temp(vector<vector<vector<double>>> u)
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

/* Ensure mass conservation : ensure that the total temperature stays the same during simulation
 * initial_temp : total temperature of simulation at step 0
 * u : the current state of the heatmap
 * t : time step of simulation
 */
void ensure_mass_conservation(double initial_temp, vector<vector<vector<double>>> const &u,
                              size_t t)
{
    double total_temp = compute_total_temp(u);
    double mass_change = fabs(initial_temp - total_temp);
    printf("t=%ld Total temperature : %.7e, change in mass: %.1e (should be close to 0)\n", t,
           total_temp, mass_change);
}

/* Set initial conditions of simulation
 * u : the current state of the heatmap
 */
void set_init_conditions(vector<vector<vector<double>>> &u)
{
    // Init condition : a 100 °C sphere 2/3 the size of the simulation at its center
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

/* Update the boundaries according to the configured modes.
 * Ghost cells are updated in three phases to avoid ambiguity when axes
 * use different boundary strategies:
 *   Phase 1 - faces (excluding edges and corners)
 *   Phase 2 - edges (12 edges, excluding corners)
 *   Phase 3 - corners (8 corners)
 *
 * Priority for edge/corner combination: STATIC > PERIODIC > ADIABATIC.
 */
void update_boundaries(vector<vector<vector<double>>> &u)
{
    // --- Phase 1: faces (excluding edges and corners) ---

    // X faces: i=0 and i=NB_X+1, j in [1,NB_Y], k in [1,NB_Z]
    switch (BC_X) {
        case BOUNDARY_STATIC:
            for (size_t j = 1; j < NB_Y + 1; ++j)
                for (size_t k = 1; k < NB_Z + 1; ++k) {
                    u[0][j][k] = STATIC_U_X0;
                    u[NB_X + 1][j][k] = STATIC_U_XA;
                }
            break;
        case BOUNDARY_PERIODIC:
            for (size_t j = 1; j < NB_Y + 1; ++j)
                for (size_t k = 1; k < NB_Z + 1; ++k) {
                    u[0][j][k] = u[NB_X][j][k];
                    u[NB_X + 1][j][k] = u[1][j][k];
                }
            break;
        case BOUNDARY_ADIABATIC:
            for (size_t j = 1; j < NB_Y + 1; ++j)
                for (size_t k = 1; k < NB_Z + 1; ++k) {
                    u[0][j][k] = u[1][j][k];
                    u[NB_X + 1][j][k] = u[NB_X][j][k];
                }
            break;
    }

    // Y faces: j=0 and j=NB_Y+1, i in [1,NB_X], k in [1,NB_Z]
    switch (BC_Y) {
        case BOUNDARY_STATIC:
            for (size_t i = 1; i < NB_X + 1; ++i)
                for (size_t k = 1; k < NB_Z + 1; ++k) {
                    u[i][0][k] = STATIC_U_Y0;
                    u[i][NB_Y + 1][k] = STATIC_U_YA;
                }
            break;
        case BOUNDARY_PERIODIC:
            for (size_t i = 1; i < NB_X + 1; ++i)
                for (size_t k = 1; k < NB_Z + 1; ++k) {
                    u[i][0][k] = u[i][NB_Y][k];
                    u[i][NB_Y + 1][k] = u[i][1][k];
                }
            break;
        case BOUNDARY_ADIABATIC:
            for (size_t i = 1; i < NB_X + 1; ++i)
                for (size_t k = 1; k < NB_Z + 1; ++k) {
                    u[i][0][k] = u[i][1][k];
                    u[i][NB_Y + 1][k] = u[i][NB_Y][k];
                }
            break;
    }

    // Z faces: k=0 and k=NB_Z+1, i in [1,NB_X], j in [1,NB_Y]
    switch (BC_Z) {
        case BOUNDARY_STATIC:
            for (size_t i = 1; i < NB_X + 1; ++i)
                for (size_t j = 1; j < NB_Y + 1; ++j) {
                    u[i][j][0] = STATIC_U_Z0;
                    u[i][j][NB_Z + 1] = STATIC_U_ZA;
                }
            break;
        case BOUNDARY_PERIODIC:
            for (size_t i = 1; i < NB_X + 1; ++i)
                for (size_t j = 1; j < NB_Y + 1; ++j) {
                    u[i][j][0] = u[i][j][NB_Z];
                    u[i][j][NB_Z + 1] = u[i][j][1];
                }
            break;
        case BOUNDARY_ADIABATIC:
            for (size_t i = 1; i < NB_X + 1; ++i)
                for (size_t j = 1; j < NB_Y + 1; ++j) {
                    u[i][j][0] = u[i][j][1];
                    u[i][j][NB_Z + 1] = u[i][j][NB_Z];
                }
            break;
    }

    // --- Phase 2: edges (excluding corners) ---
    // Edges parallel to X: Y and Z fixed, i in [1,NB_X]
    // Y=0,Z=0  |  Y=0,Z=NB_Z+1  |  Y=NB_Y+1,Z=0  |  Y=NB_Y+1,Z=NB_Z+1
    for (size_t i = 1; i < NB_X + 1; ++i) {
        u[i][0][0] = edge_val_3d(
            BC_Y, 0, STATIC_U_Y0, STATIC_U_YA, NB_Y,
            BC_Z, 0, STATIC_U_Z0, STATIC_U_ZA, NB_Z,
            u, i, 0, 0, 1, 2);
        u[i][0][NB_Z + 1] = edge_val_3d(
            BC_Y, 0, STATIC_U_Y0, STATIC_U_YA, NB_Y,
            BC_Z, 1, STATIC_U_Z0, STATIC_U_ZA, NB_Z,
            u, i, 0, NB_Z + 1, 1, 2);
        u[i][NB_Y + 1][0] = edge_val_3d(
            BC_Y, 1, STATIC_U_Y0, STATIC_U_YA, NB_Y,
            BC_Z, 0, STATIC_U_Z0, STATIC_U_ZA, NB_Z,
            u, i, NB_Y + 1, 0, 1, 2);
        u[i][NB_Y + 1][NB_Z + 1] = edge_val_3d(
            BC_Y, 1, STATIC_U_Y0, STATIC_U_YA, NB_Y,
            BC_Z, 1, STATIC_U_Z0, STATIC_U_ZA, NB_Z,
            u, i, NB_Y + 1, NB_Z + 1, 1, 2);
    }

    // Edges parallel to Y: X and Z fixed, j in [1,NB_Y]
    // X=0,Z=0  |  X=0,Z=NB_Z+1  |  X=NB_X+1,Z=0  |  X=NB_X+1,Z=NB_Z+1
    for (size_t j = 1; j < NB_Y + 1; ++j) {
        u[0][j][0] = edge_val_3d(
            BC_X, 0, STATIC_U_X0, STATIC_U_XA, NB_X,
            BC_Z, 0, STATIC_U_Z0, STATIC_U_ZA, NB_Z,
            u, 0, j, 0, 0, 2);
        u[0][j][NB_Z + 1] = edge_val_3d(
            BC_X, 0, STATIC_U_X0, STATIC_U_XA, NB_X,
            BC_Z, 1, STATIC_U_Z0, STATIC_U_ZA, NB_Z,
            u, 0, j, NB_Z + 1, 0, 2);
        u[NB_X + 1][j][0] = edge_val_3d(
            BC_X, 1, STATIC_U_X0, STATIC_U_XA, NB_X,
            BC_Z, 0, STATIC_U_Z0, STATIC_U_ZA, NB_Z,
            u, NB_X + 1, j, 0, 0, 2);
        u[NB_X + 1][j][NB_Z + 1] = edge_val_3d(
            BC_X, 1, STATIC_U_X0, STATIC_U_XA, NB_X,
            BC_Z, 1, STATIC_U_Z0, STATIC_U_ZA, NB_Z,
            u, NB_X + 1, j, NB_Z + 1, 0, 2);
    }

    // Edges parallel to Z: X and Y fixed, k in [1,NB_Z]
    // X=0,Y=0  |  X=0,Y=NB_Y+1  |  X=NB_X+1,Y=0  |  X=NB_X+1,Y=NB_Y+1
    for (size_t k = 1; k < NB_Z + 1; ++k) {
        u[0][0][k] = edge_val_3d(
            BC_X, 0, STATIC_U_X0, STATIC_U_XA, NB_X,
            BC_Y, 0, STATIC_U_Y0, STATIC_U_YA, NB_Y,
            u, 0, 0, k, 0, 1);
        u[0][NB_Y + 1][k] = edge_val_3d(
            BC_X, 0, STATIC_U_X0, STATIC_U_XA, NB_X,
            BC_Y, 1, STATIC_U_Y0, STATIC_U_YA, NB_Y,
            u, 0, NB_Y + 1, k, 0, 1);
        u[NB_X + 1][0][k] = edge_val_3d(
            BC_X, 1, STATIC_U_X0, STATIC_U_XA, NB_X,
            BC_Y, 0, STATIC_U_Y0, STATIC_U_YA, NB_Y,
            u, NB_X + 1, 0, k, 0, 1);
        u[NB_X + 1][NB_Y + 1][k] = edge_val_3d(
            BC_X, 1, STATIC_U_X0, STATIC_U_XA, NB_X,
            BC_Y, 1, STATIC_U_Y0, STATIC_U_YA, NB_Y,
            u, NB_X + 1, NB_Y + 1, k, 0, 1);
    }

    // --- Phase 3: corners (8 corners) ---
    u[0][0][0] = corner_val_3d(
        BC_X, 0, STATIC_U_X0, STATIC_U_XA, NB_X,
        BC_Y, 0, STATIC_U_Y0, STATIC_U_YA, NB_Y,
        BC_Z, 0, STATIC_U_Z0, STATIC_U_ZA, NB_Z, u);
    u[0][0][NB_Z + 1] = corner_val_3d(
        BC_X, 0, STATIC_U_X0, STATIC_U_XA, NB_X,
        BC_Y, 0, STATIC_U_Y0, STATIC_U_YA, NB_Y,
        BC_Z, 1, STATIC_U_Z0, STATIC_U_ZA, NB_Z, u);
    u[0][NB_Y + 1][0] = corner_val_3d(
        BC_X, 0, STATIC_U_X0, STATIC_U_XA, NB_X,
        BC_Y, 1, STATIC_U_Y0, STATIC_U_YA, NB_Y,
        BC_Z, 0, STATIC_U_Z0, STATIC_U_ZA, NB_Z, u);
    u[0][NB_Y + 1][NB_Z + 1] = corner_val_3d(
        BC_X, 0, STATIC_U_X0, STATIC_U_XA, NB_X,
        BC_Y, 1, STATIC_U_Y0, STATIC_U_YA, NB_Y,
        BC_Z, 1, STATIC_U_Z0, STATIC_U_ZA, NB_Z, u);
    u[NB_X + 1][0][0] = corner_val_3d(
        BC_X, 1, STATIC_U_X0, STATIC_U_XA, NB_X,
        BC_Y, 0, STATIC_U_Y0, STATIC_U_YA, NB_Y,
        BC_Z, 0, STATIC_U_Z0, STATIC_U_ZA, NB_Z, u);
    u[NB_X + 1][0][NB_Z + 1] = corner_val_3d(
        BC_X, 1, STATIC_U_X0, STATIC_U_XA, NB_X,
        BC_Y, 0, STATIC_U_Y0, STATIC_U_YA, NB_Y,
        BC_Z, 1, STATIC_U_Z0, STATIC_U_ZA, NB_Z, u);
    u[NB_X + 1][NB_Y + 1][0] = corner_val_3d(
        BC_X, 1, STATIC_U_X0, STATIC_U_XA, NB_X,
        BC_Y, 1, STATIC_U_Y0, STATIC_U_YA, NB_Y,
        BC_Z, 0, STATIC_U_Z0, STATIC_U_ZA, NB_Z, u);
    u[NB_X + 1][NB_Y + 1][NB_Z + 1] = corner_val_3d(
        BC_X, 1, STATIC_U_X0, STATIC_U_XA, NB_X,
        BC_Y, 1, STATIC_U_Y0, STATIC_U_YA, NB_Y,
        BC_Z, 1, STATIC_U_Z0, STATIC_U_ZA, NB_Z, u);
}

/* Compute a flux between two neighbouring cells
 * u : the current state of the heatmap
 * i : indice in the x axis of the cell to be computed
 * j : indice in the y axis of the cell to be computed
 * k : indice in the z axis of the cell to be computed
 * orient_x : direction in the x axis of the flux to be computed
 * orient_y : direction in the y axis of the flux to be computed
 * orient_z : direction in the z axis of the flux to be computed
 */
double F(vector<vector<vector<double>>> const &u, int i, int j, int k, int orient_x, int orient_y,
         int orient_z)
{
    /*** Naïve flux compution */
    // if (orient_x > 0)
    //     return (u[i + 1][j][k] - u[i][j][k]);
    // else if (orient_x < 0)
    //     return (u[i][j][k] - u[i - 1][j][k]);
    // else if (orient_y > 0)
    //     return (u[i][j + 1][k] - u[i][j][k]);
    // else if (orient_y < 0)
    //     return (u[i][j][k] - u[i][j - 1][k]);
    // else if (orient_z > 0)
    //     return (u[i][j][k + 1] - u[i][j][k]);
    // else if (orient_z < 0)
    //     return (u[i][j][k] - u[i][j][k - 1]);

    // // case should never happend
    // exit(0);

    /*** Removing if statements, function computes 1.25 times faster. */
    // Instead of doing u[i][j][k] - u[i-1][j][k], let's specify i as (i-1) and orient_x as 1
    // instead of -1. This will give us u[(i-1)+1][j][k] - u[(i-1)][j][k], which is what we
    // expected.
    return (u[i + orient_x][j + orient_y][k + orient_z] - u[i][j][k]);
}

int main(int argc, char *argv[])
{
    /* Argument parsing */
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
        { "bc-x", required_argument, nullptr, 301 },
        { "bc-y", required_argument, nullptr, 302 },
        { "bc-z", required_argument, nullptr, 303 },
        { "static-ux0", required_argument, nullptr, 304 },
        { "static-uxa", required_argument, nullptr, 305 },
        { "static-uy0", required_argument, nullptr, 306 },
        { "static-uya", required_argument, nullptr, 307 },
        { "static-uz0", required_argument, nullptr, 308 },
        { "static-uza", required_argument, nullptr, 309 },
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
            case 301:
                BC_X = parse_boundary_mode(optarg);
                break;
            case 302:
                BC_Y = parse_boundary_mode(optarg);
                break;
            case 303:
                BC_Z = parse_boundary_mode(optarg);
                break;
            case 304:
                STATIC_U_X0 = stod(optarg);
                break;
            case 305:
                STATIC_U_XA = stod(optarg);
                break;
            case 306:
                STATIC_U_Y0 = stod(optarg);
                break;
            case 307:
                STATIC_U_YA = stod(optarg);
                break;
            case 308:
                STATIC_U_Z0 = stod(optarg);
                break;
            case 309:
                STATIC_U_ZA = stod(optarg);
                break;
            default:
                cerr << "Unknown option\n";
                return 1;
        }
    }

    // Clear output
    std::ofstream out_file(out_filename);
    if (!out_file.is_open()) {
        cerr << "Error opening output file\n";
        exit(1);
    }
    out_file.close();
    write_metadata_3d();

    /* Code */
    double DX = 1 / (NB_X + 1);
    double DY = 1 / (NB_Y + 1);
    double DZ = 1 / (NB_Z + 1);
    double DX2 = DX * DX;
    double DY2 = DY * DY;
    double DZ2 = DZ * DZ;

    // Ensure stability
    // double DT = (DX2 * DY2) / (2 * D * (DX2 + DY2)) * 0.5;

    // Verify stability
    // α = D △t/△x^2, β = D △t/△y^2, α + β < 1/2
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
    cerr << "  Spatial Points Z axis (nb_z)  : " << NB_Z << "\n";
    cerr << "  Temporal Points (nb_t)        : " << NB_T << "\n";
    cerr << "  Thermal diffusivity (d)       : " << D << "\n";
    cerr << "  Step in x (dx)                : " << DX << "\n";
    cerr << "  Step in y (dy)                : " << DY << "\n";
    cerr << "  Step in z (dz)                : " << DZ << "\n";
    cerr << "  Step in t (dt)                : " << DT << "\n";

    if (write_interval)
        cerr << "  Write interval                : " << write_interval << "\n";

    cerr << "  Boundary X                    : " << boundary_mode_name(BC_X) << "\n";
    cerr << "  Boundary Y                    : " << boundary_mode_name(BC_Y) << "\n";
    cerr << "  Boundary Z                    : " << boundary_mode_name(BC_Z) << "\n";
    if (BC_X == BOUNDARY_STATIC) {
        cerr << "    Static X values             : u(x=0)=" << STATIC_U_X0
             << ", u(x=X)=" << STATIC_U_XA << "\n";
    }
    if (BC_Y == BOUNDARY_STATIC) {
        cerr << "    Static Y values             : u(y=0)=" << STATIC_U_Y0
             << ", u(y=Y)=" << STATIC_U_YA << "\n";
    }
    if (BC_Z == BOUNDARY_STATIC) {
        cerr << "    Static Z values             : u(z=0)=" << STATIC_U_Z0
             << ", u(z=Z)=" << STATIC_U_ZA << "\n";
    }

    cerr << "  Stability indicator           : " << stability << "\n\n";

    vector<vector<vector<double>>> u(NB_X + 2,
                                     vector<vector<double>>(NB_Y + 2, vector<double>(NB_Z + 2, 0)));

    // Init condition : a 100 °C sphere 2/3 the size of the simulation at its center
    set_init_conditions(u);
    update_boundaries(u);

    vector<vector<vector<double>>> u_next(u);

    double initial_temp = compute_total_temp(u);
    printf("Initial total temperature       : %.7e\n", initial_temp);

    // Output
    if (write_interval)
        write_results(u, 0);

    // Iterate
    double a = D * DT / DX2;
    double b = D * DT / DY2;
    double c = D * DT / DZ2;
    double d = (1 - 2 * a - 2 * b - 2 * c);

    for (size_t t = 0; t < NB_T; ++t) {
        update_boundaries(u);

        if (USE_FINITE_VOLUME_METHOD) {
            for (size_t i = 1; i < NB_X + 1; ++i) {
                for (size_t j = 1; j < NB_Y + 1; ++j) {
                    for (size_t k = 1; k < NB_Z + 1; ++k) {
                        // u_next[i][j][k] = u[i][j][k] +
                        //                   a * (F(u, i, j, k, 1, 0, 0) - F(u, i, j, k, -1, 0, 0)) +
                        //                   b * (F(u, i, j, k, 0, 1, 0) - F(u, i, j, k, 0, -1, 0)) +
                        //                   c * (F(u, i, j, k, 0, 0, 1) - F(u, i, j, k, 0, 0, -1));
                        // C++ trick to make code faster using fluxes
                        u_next[i][j][k] =
                            u[i][j][k] + a * (F(u, i, j, k, 1, 0, 0) - F(u, i - 1, j, k, 1, 0, 0)) +
                            b * (F(u, i, j, k, 0, 1, 0) - F(u, i, j - 1, k, 0, 1, 0)) +
                            c * (F(u, i, j, k, 0, 0, 1) - F(u, i, j, k - 1, 0, 0, 1));
                    }
                }
            }
        }
        else { // Finite Element Method
            for (size_t i = 1; i < NB_X + 1; ++i) {
                for (size_t j = 1; j < NB_Y + 1; ++j) {
                    for (size_t k = 1; k < NB_Z + 1; ++k) {
                        u_next[i][j][k] = a * (u[i + 1][j][k] + u[i - 1][j][k]) +
                                          b * (u[i][j + 1][k] + u[i][j - 1][k]) +
                                          c * (u[i][j][k + 1] + u[i][j][k - 1]) + d * u[i][j][k];
                    }
                }
            }
        }
        u.swap(u_next);

        // Output
        if (write_interval && t % write_interval == 0 && t != 0) {
            ensure_mass_conservation(initial_temp, u, t);
            write_results(u, t);
        }
    }

    ensure_mass_conservation(initial_temp, u, (size_t)NB_T);
    write_results(u, NB_T);

    return 0;
}
