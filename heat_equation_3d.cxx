#include <cmath>
#include <fstream>
#include <getopt.h>
#include <iomanip>
#include <iostream>
#include <vector>

double NB_X = 100;
double NB_Y = 100;
double NB_Z = 100;
double NB_T = 100;

double D = 2.3e-5;
double DT = 0.01;

double DX2;
double DY2;

bool USE_FINITE_VOLUME_METHOD = false;

int write_interval = 0;
std::string out_filename = "output.txt";

using std::cout, std::cerr;
using std::min, std::sqrt;
using std::setprecision;
using std::stod;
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

/* Helper function : print usage */
int print_usage(char *exec)
{
    printf("Heat Equation 2D\n");
    printf("Usage : %s [-xyztdowh]\n", exec);
    printf("\n");
    printf("Options : \n"
           " -v Use Finite Volume Method. Default : Finite Element Method.\n"
           " -x Set the number of spatial grid points in the X axis. Default : %.0f\n"
           " -y Set the number of spatial grid points in the Y axis. Default : %.0f\n"
           " -z Set the number of spatial grid points in the Z axis. Default : %.0e\n"
           " -t Set the number of temporal grid points. Default : %.0f\n"
           " -d Set the thermal diffusivity coefficient. Default : %.2f\n"
           " -o Set the output filename. Default : %s\n"
           " -w Set the interval between each data write. Default : only write final result"
           "\n"
           " -h, --help Show this message and exit\n",
           NB_X, NB_Y, NB_Z, NB_T, D, out_filename.c_str());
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

// ============================================================================
// Boundary Topology Reference (3D)
// ============================================================================
//
// Grid layout:
//   Interior: i ∈ [1, NB_X],  j ∈ [1, NB_Y],  k ∈ [1, NB_Z]
//   Ghost:    i = 0, i = NB_X+1,  j = 0, j = NB_Y+1,  k = 0, k = NB_Z+1
//
// Faces (written first, interior ranges only, corners and edge endpoints excluded):
//   X face (i=0):      u[0][j][k]       j,k ∈ [1, NB_*]   source: ux0 / u[NB_X][j][k]
//   X face (i=NB_X+1): u[NB_X+1][j][k]  j,k ∈ [1, NB_*]   source: uxa / u[1][j][k]
//   Y face (j=0):      u[i][0][k]       i,k ∈ [1, NB_*]   source: uy0 / u[i][NB_Y][k]
//   Y face (j=NB_Y+1): u[i][NB_Y+1][k]  i,k ∈ [1, NB_*]   source: uya / u[i][1][k]
//   Z face (k=0):      u[i][j][0]       i,j ∈ [1, NB_*]   source: uz0 / u[i][j][NB_Z]
//   Z face (k=NB_Z+1): u[i][j][NB_Z+1]  i,j ∈ [1, NB_*]   source: uza / u[i][j][1]
//
// 12 Edges (written second, corner endpoints excluded; grouped by face plane):
//   X-Y plane (k ∈ [1, NB_Z]):   A(0,0,k),  B(0,NB_Y+1,k),  C(NB_X+1,0,k),  D(NB_X+1,NB_Y+1,k)
//   X-Z plane (i ∈ [1, NB_X]):   E(i,0,0),  F(i,0,NB_Z+1),  G(i,NB_Y+1,0),  H(i,NB_Y+1,NB_Z+1)
//   Y-Z plane (j ∈ [1, NB_Y]):   I(0,j,0),  J(0,j,NB_Z+1),  K(NB_X+1,j,0),  L(NB_X+1,j,NB_Z+1)
//
//   Static edge values:  X-Y edges use Y-face values (uy0/uya);  X-Z and Y-Z edges use Z-face values (uz0/uza)
//   Periodic edge sources:
//     A ← u[NB_X][NB_Y][k]   B ← u[NB_X][1][k]   C ← u[1][NB_Y][k]   D ← u[1][1][k]
//     E ← u[i][NB_Y][NB_Z]   F ← u[i][NB_Y][1]   G ← u[i][1][NB_Z]   H ← u[i][1][1]
//     I ← u[NB_X][j][NB_Z]   J ← u[NB_X][j][1]   K ← u[1][j][NB_Z]   L ← u[1][j][1]
//
// 8 Corners (written last):
//   (0,0,0),           (0,0,NB_Z+1),           (0,NB_Y+1,0),           (0,NB_Y+1,NB_Z+1),
//   (NB_X+1,0,0),      (NB_X+1,0,NB_Z+1),      (NB_X+1,NB_Y+1,0),      (NB_X+1,NB_Y+1,NB_Z+1)
//
//   Static corner values:  all use Z-face values (uz0 on k=0, uza on k=NB_Z+1)
//   Periodic corner sources: each copies from the opposite interior boundary cell
//     (0,0,0)           ← u[NB_X][NB_Y][NB_Z]
//     (0,0,NB_Z+1)      ← u[NB_X][NB_Y][1]
//     (0,NB_Y+1,0)      ← u[NB_X][1][NB_Z]
//     (0,NB_Y+1,NB_Z+1) ← u[NB_X][1][1]
//     (NB_X+1,0,0)      ← u[1][NB_Y][NB_Z]
//     (NB_X+1,0,NB_Z+1) ← u[1][NB_Y][1]
//     (NB_X+1,NB_Y+1,0) ← u[1][1][NB_Z]
//     (NB_X+1,NB_Y+1,NB_Z+1) ← u[1][1][1]
//
// Rule: face loops use [1, NB_*] to exclude corners and edge endpoints;
//       edge loops use [1, NB_*] to exclude corner endpoints; corners set last.
// ============================================================================

// ---- 3D boundary helpers: face interiors ----

static inline void bc_face_x_interior(vector<vector<vector<double>>> &u, double val_x0, double val_xa)
{
    for (size_t j = 1; j < NB_Y + 1; ++j) {
        for (size_t k = 1; k < NB_Z + 1; ++k) {
            u[0][j][k] = val_x0;
            u[NB_X + 1][j][k] = val_xa;
        }
    }
}

static inline void bc_face_x_interior_periodic(vector<vector<vector<double>>> &u)
{
    for (size_t j = 1; j < NB_Y + 1; ++j) {
        for (size_t k = 1; k < NB_Z + 1; ++k) {
            u[0][j][k] = u[NB_X][j][k];
            u[NB_X + 1][j][k] = u[1][j][k];
        }
    }
}

static inline void bc_face_y_interior(vector<vector<vector<double>>> &u, double val_y0, double val_ya)
{
    for (size_t i = 1; i < NB_X + 1; ++i) {
        for (size_t k = 1; k < NB_Z + 1; ++k) {
            u[i][0][k] = val_y0;
            u[i][NB_Y + 1][k] = val_ya;
        }
    }
}

static inline void bc_face_y_interior_periodic(vector<vector<vector<double>>> &u)
{
    for (size_t i = 1; i < NB_X + 1; ++i) {
        for (size_t k = 1; k < NB_Z + 1; ++k) {
            u[i][0][k] = u[i][NB_Y][k];
            u[i][NB_Y + 1][k] = u[i][1][k];
        }
    }
}

static inline void bc_face_z_interior(vector<vector<vector<double>>> &u, double val_z0, double val_za)
{
    for (size_t i = 1; i < NB_X + 1; ++i) {
        for (size_t j = 1; j < NB_Y + 1; ++j) {
            u[i][j][0] = val_z0;
            u[i][j][NB_Z + 1] = val_za;
        }
    }
}

static inline void bc_face_z_interior_periodic(vector<vector<vector<double>>> &u)
{
    for (size_t i = 1; i < NB_X + 1; ++i) {
        for (size_t j = 1; j < NB_Y + 1; ++j) {
            u[i][j][0] = u[i][j][NB_Z];
            u[i][j][NB_Z + 1] = u[i][j][1];
        }
    }
}

// ---- 3D boundary helpers: 12 edges ----

// X-Y plane edges: j=0,NB_Y+1; k∈[1,NB_Z]  (A,B,C,D)
static inline void bc_edges_xy(vector<vector<vector<double>>> &u, double val_y0, double val_ya)
{
    for (size_t k = 1; k < NB_Z + 1; ++k) {
        u[0][0][k]          = val_y0;   // A
        u[0][NB_Y + 1][k]   = val_ya;   // B
        u[NB_X + 1][0][k]   = val_y0;   // C
        u[NB_X + 1][NB_Y + 1][k] = val_ya; // D
    }
}

static inline void bc_edges_xy_periodic(vector<vector<vector<double>>> &u)
{
    for (size_t k = 1; k < NB_Z + 1; ++k) {
        u[0][0][k]          = u[NB_X][NB_Y][k];   // A
        u[0][NB_Y + 1][k]   = u[NB_X][1][k];      // B
        u[NB_X + 1][0][k]   = u[1][NB_Y][k];      // C
        u[NB_X + 1][NB_Y + 1][k] = u[1][1][k];    // D
    }
}

// X-Z plane edges: k=0,NB_Z+1; i∈[1,NB_X]  (E,F,G,H)
static inline void bc_edges_xz(vector<vector<vector<double>>> &u, double val_z0, double val_za)
{
    for (size_t i = 1; i < NB_X + 1; ++i) {
        u[i][0][0]           = val_z0;  // E
        u[i][0][NB_Z + 1]    = val_za;  // F
        u[i][NB_Y + 1][0]    = val_z0;  // G
        u[i][NB_Y + 1][NB_Z + 1] = val_za; // H
    }
}

static inline void bc_edges_xz_periodic(vector<vector<vector<double>>> &u)
{
    for (size_t i = 1; i < NB_X + 1; ++i) {
        u[i][0][0]           = u[i][NB_Y][NB_Z];  // E
        u[i][0][NB_Z + 1]    = u[i][NB_Y][1];     // F
        u[i][NB_Y + 1][0]    = u[i][1][NB_Z];     // G
        u[i][NB_Y + 1][NB_Z + 1] = u[i][1][1];    // H
    }
}

// Y-Z plane edges: i=0,NB_X+1; j∈[1,NB_Y]  (I,J,K,L)
static inline void bc_edges_yz(vector<vector<vector<double>>> &u, double val_z0, double val_za)
{
    for (size_t j = 1; j < NB_Y + 1; ++j) {
        u[0][j][0]           = val_z0;  // I
        u[0][j][NB_Z + 1]    = val_za;  // J
        u[NB_X + 1][j][0]    = val_z0;  // K
        u[NB_X + 1][j][NB_Z + 1] = val_za; // L
    }
}

static inline void bc_edges_yz_periodic(vector<vector<vector<double>>> &u)
{
    for (size_t j = 1; j < NB_Y + 1; ++j) {
        u[0][j][0]           = u[NB_X][j][NB_Z];  // I
        u[0][j][NB_Z + 1]    = u[NB_X][j][1];     // J
        u[NB_X + 1][j][0]    = u[1][j][NB_Z];     // K
        u[NB_X + 1][j][NB_Z + 1] = u[1][j][1];    // L
    }
}

// ---- 3D boundary helpers: 8 corners ----

static inline void bc_corners(vector<vector<vector<double>>> &u, double val_z0, double val_za)
{
    u[0][0][0]                       = val_z0;
    u[0][0][NB_Z + 1]                = val_za;
    u[0][NB_Y + 1][0]                = val_z0;
    u[0][NB_Y + 1][NB_Z + 1]         = val_za;
    u[NB_X + 1][0][0]                = val_z0;
    u[NB_X + 1][0][NB_Z + 1]         = val_za;
    u[NB_X + 1][NB_Y + 1][0]         = val_z0;
    u[NB_X + 1][NB_Y + 1][NB_Z + 1]  = val_za;
}

static inline void bc_corners_periodic(vector<vector<vector<double>>> &u)
{
    u[0][0][0]                       = u[NB_X][NB_Y][NB_Z];
    u[0][0][NB_Z + 1]                = u[NB_X][NB_Y][1];
    u[0][NB_Y + 1][0]                = u[NB_X][1][NB_Z];
    u[0][NB_Y + 1][NB_Z + 1]         = u[NB_X][1][1];
    u[NB_X + 1][0][0]                = u[1][NB_Y][NB_Z];
    u[NB_X + 1][0][NB_Z + 1]         = u[1][NB_Y][1];
    u[NB_X + 1][NB_Y + 1][0]         = u[1][1][NB_Z];
    u[NB_X + 1][NB_Y + 1][NB_Z + 1]  = u[1][1][1];
}

/* Set initial boundary conditions
 *
 * u : the current state of the heatmap
 */
void set_boundary_conditions(vector<vector<vector<double>>> &u)
{
    double ux0 = 40, uxa = 0;
    double uy0 = 40, uya = 0;
    double uz0 = 40, uza = 0;

    // 6 face interiors
    bc_face_x_interior(u, ux0, uxa);
    bc_face_y_interior(u, uy0, uya);
    bc_face_z_interior(u, uz0, uza);
    // 12 edges (3 groups of 4)
    bc_edges_xy(u, uy0, uya);
    bc_edges_xz(u, uz0, uza);
    bc_edges_yz(u, uz0, uza);
    // 8 corners
    bc_corners(u, uz0, uza);
}

/* Update the boundaries to ensure the periodicity of the simulation
 *
 * u : the current state of the heatmap
 */
void update_periodic_boundaries(vector<vector<vector<double>>> &u)
{
    // 6 face interiors
    bc_face_x_interior_periodic(u);
    bc_face_y_interior_periodic(u);
    bc_face_z_interior_periodic(u);
    // 12 edges (3 groups of 4)
    bc_edges_xy_periodic(u);
    bc_edges_xz_periodic(u);
    bc_edges_yz_periodic(u);
    // 8 corners
    bc_corners_periodic(u);
}

/* Update the boundaries to ensure the periodicity of the simulation
 * u : the current state of the heatmap
 * i : indice in the x axis of the cell to be computed
 * j : indice in the y axis of the cell to be computed
 * orient_x : direction in the x axis of the flux to be computed
 * orient_y : direction in the y axis of the flux to be computed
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

    // Clear output
    std::ofstream out_file(out_filename);
    if (!out_file.is_open()) {
        cerr << "Error opening output file\n";
        exit(1);
    }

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

    cerr << "  Stability indicator           : " << stability << "\n\n";

    vector<vector<vector<double>>> u(NB_X + 2,
                                     vector<vector<double>>(NB_Y + 2, vector<double>(NB_Z + 2, 0)));

    // Init condition : a 100 °C sphere 2/3 the size of the simulation at its center
    set_init_conditions(u);
    // set_boundary_conditions(u); // Disable boundary conditions as we use periodic ones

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
        update_periodic_boundaries(u);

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
