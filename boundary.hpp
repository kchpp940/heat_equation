#pragma once

#include <cstddef>
#include <vector>

namespace heat {

enum class BoundaryType {
    Static,
    Periodic
};

struct BoundaryValues2D {
    double left   = 0.0;
    double right  = 0.0;
    double bottom = 0.0;
    double top    = 0.0;
};

struct BoundaryConfig2D {
    BoundaryType    type   = BoundaryType::Periodic;
    BoundaryValues2D values = BoundaryValues2D{};
};

struct BoundaryValues3D {
    double x_low  = 0.0;
    double x_high = 0.0;
    double y_low  = 0.0;
    double y_high = 0.0;
    double z_low  = 0.0;
    double z_high = 0.0;
};

struct BoundaryConfig3D {
    BoundaryType    type   = BoundaryType::Periodic;
    BoundaryValues3D values = BoundaryValues3D{};
};

namespace detail {

/* -------------------------------------------------------------------------- */
/*  2D boundary implementation details                                         */
/* -------------------------------------------------------------------------- */

inline void apply_static_boundaries(std::vector<std::vector<double>> &u,
                                    std::size_t nx,
                                    std::size_t ny,
                                    const BoundaryValues2D &bv)
{
    for (std::size_t j = 0; j < ny + 2; ++j) {
        u[0][j]      = bv.left;
        u[nx + 1][j] = bv.right;
    }
    for (std::size_t i = 0; i < nx + 2; ++i) {
        u[i][0]      = bv.bottom;
        u[i][ny + 1] = bv.top;
    }
}

inline void apply_periodic_boundaries(std::vector<std::vector<double>> &u,
                                      std::size_t nx,
                                      std::size_t ny)
{
    for (std::size_t i = 0; i < nx + 2; ++i) {
        u[i][0]      = u[i][ny];
        u[i][ny + 1] = u[i][1];
    }
    for (std::size_t j = 0; j < ny + 2; ++j) {
        u[0][j]      = u[nx][j];
        u[nx + 1][j] = u[1][j];
    }
}

/* -------------------------------------------------------------------------- */
/*  3D boundary implementation details                                         */
/* -------------------------------------------------------------------------- */

inline void apply_static_boundaries(
    std::vector<std::vector<std::vector<double>>> &u,
    std::size_t nx,
    std::size_t ny,
    std::size_t nz,
    const BoundaryValues3D &bv)
{
    for (std::size_t j = 0; j < ny + 2; ++j) {
        for (std::size_t k = 0; k < nz + 2; ++k) {
            u[0][j][k]      = bv.x_low;
            u[nx + 1][j][k] = bv.x_high;
        }
    }
    for (std::size_t i = 0; i < nx + 2; ++i) {
        for (std::size_t k = 0; k < nz + 2; ++k) {
            u[i][0][k]      = bv.y_low;
            u[i][ny + 1][k] = bv.y_high;
        }
    }
    for (std::size_t i = 0; i < nx + 2; ++i) {
        for (std::size_t j = 0; j < ny + 2; ++j) {
            u[i][j][0]      = bv.z_low;
            u[i][j][nz + 1] = bv.z_high;
        }
    }
}

inline void apply_periodic_boundaries(
    std::vector<std::vector<std::vector<double>>> &u,
    std::size_t nx,
    std::size_t ny,
    std::size_t nz)
{
    for (std::size_t j = 0; j < ny + 2; ++j) {
        for (std::size_t k = 0; k < nz + 2; ++k) {
            u[0][j][k]      = u[nx][j][k];
            u[nx + 1][j][k] = u[1][j][k];
        }
    }
    for (std::size_t i = 0; i < nx + 2; ++i) {
        for (std::size_t k = 0; k < nz + 2; ++k) {
            u[i][0][k]      = u[i][ny][k];
            u[i][ny + 1][k] = u[i][1][k];
        }
    }
    for (std::size_t i = 0; i < nx + 2; ++i) {
        for (std::size_t j = 0; j < ny + 2; ++j) {
            u[i][j][0]      = u[i][j][nz];
            u[i][j][nz + 1] = u[i][j][1];
        }
    }
}

} // namespace detail

/* -------------------------------------------------------------------------- */
/*  Factory functions                                                          */
/* -------------------------------------------------------------------------- */

inline BoundaryConfig2D periodic_2d()
{
    return BoundaryConfig2D{ BoundaryType::Periodic, BoundaryValues2D{} };
}

inline BoundaryConfig2D static_2d(const BoundaryValues2D &values)
{
    return BoundaryConfig2D{ BoundaryType::Static, values };
}

inline BoundaryConfig3D periodic_3d()
{
    return BoundaryConfig3D{ BoundaryType::Periodic, BoundaryValues3D{} };
}

inline BoundaryConfig3D static_3d(const BoundaryValues3D &values)
{
    return BoundaryConfig3D{ BoundaryType::Static, values };
}

/* -------------------------------------------------------------------------- */
/*  Public boundary API                                                        */
/* -------------------------------------------------------------------------- */

inline void update_boundaries(std::vector<std::vector<double>> &u,
                              std::size_t nx,
                              std::size_t ny,
                              const BoundaryConfig2D &config)
{
    if (config.type == BoundaryType::Periodic) {
        detail::apply_periodic_boundaries(u, nx, ny);
    } else {
        detail::apply_static_boundaries(u, nx, ny, config.values);
    }
}

inline void update_boundaries(
    std::vector<std::vector<std::vector<double>>> &u,
    std::size_t nx,
    std::size_t ny,
    std::size_t nz,
    const BoundaryConfig3D &config)
{
    if (config.type == BoundaryType::Periodic) {
        detail::apply_periodic_boundaries(u, nx, ny, nz);
    } else {
        detail::apply_static_boundaries(u, nx, ny, nz, config.values);
    }
}

} // namespace heat
