#ifndef BOUNDARY_H
#define BOUNDARY_H

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

enum BoundaryMode {
    BOUNDARY_STATIC = 0,
    BOUNDARY_PERIODIC = 1,
    BOUNDARY_ADIABATIC = 2
};

inline BoundaryMode parse_boundary_mode(const char *arg)
{
    std::string s(arg);
    if (s == "static" || s == "s" || s == "0") return BOUNDARY_STATIC;
    if (s == "periodic" || s == "p" || s == "1") return BOUNDARY_PERIODIC;
    if (s == "adiabatic" || s == "a" || s == "2") return BOUNDARY_ADIABATIC;
    std::cerr << "Unknown boundary mode: " << s
              << " (expected: static|periodic|adiabatic)\n";
    std::exit(1);
}

inline const char *boundary_mode_name(BoundaryMode m)
{
    switch (m) {
        case BOUNDARY_STATIC:    return "static";
        case BOUNDARY_PERIODIC:  return "periodic";
        case BOUNDARY_ADIABATIC: return "adiabatic";
    }
    return "?";
}

inline int bc_priority(BoundaryMode m)
{
    switch (m) {
        case BOUNDARY_STATIC:    return 2;
        case BOUNDARY_PERIODIC:  return 1;
        case BOUNDARY_ADIABATIC: return 0;
    }
    return 0;
}

inline size_t bc_periodic_src(int side, size_t n)
{
    return (side == 0) ? n : 1;
}

inline size_t bc_adiabatic_src(int side, size_t n)
{
    return (side == 0) ? 1 : n;
}

/* ------------------------------------------------------------------ */
/*  2D helpers                                                         */
/* ------------------------------------------------------------------ */

inline double corner_val_2d(
    BoundaryMode mx, int six, double svx0, double svxa, size_t nx,
    BoundaryMode my, int siy, double svy0, double svya, size_t ny,
    std::vector<std::vector<double>> &u)
{
    int n_static = 0;
    double sum_static = 0.0;
    if (mx == BOUNDARY_STATIC) { sum_static += (six == 0) ? svx0 : svxa; n_static++; }
    if (my == BOUNDARY_STATIC) { sum_static += (siy == 0) ? svy0 : svya; n_static++; }
    if (n_static > 0)
        return sum_static / n_static;

    size_t si = (mx == BOUNDARY_PERIODIC) ? bc_periodic_src(six, nx)
                                          : bc_adiabatic_src(six, nx);
    size_t sj = (my == BOUNDARY_PERIODIC) ? bc_periodic_src(siy, ny)
                                          : bc_adiabatic_src(siy, ny);
    return u[si][sj];
}

/* ------------------------------------------------------------------ */
/*  3D helpers                                                         */
/* ------------------------------------------------------------------ */

inline double edge_val_3d(
    BoundaryMode m1, int side1, double sv1_lo, double sv1_hi, size_t n1,
    BoundaryMode m2, int side2, double sv2_lo, double sv2_hi, size_t n2,
    std::vector<std::vector<std::vector<double>>> &u,
    size_t i, size_t j, size_t k,
    int axis1, int axis2)
{
    int n_static = 0;
    double sum_static = 0.0;
    if (m1 == BOUNDARY_STATIC) {
        sum_static += (side1 == 0) ? sv1_lo : sv1_hi;
        n_static++;
    }
    if (m2 == BOUNDARY_STATIC) {
        sum_static += (side2 == 0) ? sv2_lo : sv2_hi;
        n_static++;
    }
    if (n_static > 0)
        return sum_static / n_static;

    size_t src1 = (m1 == BOUNDARY_PERIODIC) ? bc_periodic_src(side1, n1)
                                            : bc_adiabatic_src(side1, n1);
    size_t src2 = (m2 == BOUNDARY_PERIODIC) ? bc_periodic_src(side2, n2)
                                            : bc_adiabatic_src(side2, n2);

    size_t si = i, sj = j, sk = k;
    if (axis1 == 0)      si = src1;
    else if (axis1 == 1) sj = src1;
    else                 sk = src1;
    if (axis2 == 0)      si = src2;
    else if (axis2 == 1) sj = src2;
    else                 sk = src2;
    return u[si][sj][sk];
}

inline double corner_val_3d(
    BoundaryMode mx, int six, double svx0, double svxa, size_t nx,
    BoundaryMode my, int siy, double svy0, double svya, size_t ny,
    BoundaryMode mz, int siz, double svz0, double svza, size_t nz,
    std::vector<std::vector<std::vector<double>>> &u)
{
    int n_static = 0;
    double sum_static = 0.0;
    if (mx == BOUNDARY_STATIC) { sum_static += (six == 0) ? svx0 : svxa; n_static++; }
    if (my == BOUNDARY_STATIC) { sum_static += (siy == 0) ? svy0 : svya; n_static++; }
    if (mz == BOUNDARY_STATIC) { sum_static += (siz == 0) ? svz0 : svza; n_static++; }
    if (n_static > 0)
        return sum_static / n_static;

    size_t si = (mx == BOUNDARY_PERIODIC) ? bc_periodic_src(six, nx)
                                          : bc_adiabatic_src(six, nx);
    size_t sj = (my == BOUNDARY_PERIODIC) ? bc_periodic_src(siy, ny)
                                          : bc_adiabatic_src(siy, ny);
    size_t sk = (mz == BOUNDARY_PERIODIC) ? bc_periodic_src(siz, nz)
                                          : bc_adiabatic_src(siz, nz);
    return u[si][sj][sk];
}

#endif // BOUNDARY_H
