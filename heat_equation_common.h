#pragma once

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

extern double NB_X;
extern double NB_Y;
extern double NB_Z;
extern double NB_T;
extern double D;
extern double DT;
extern bool USE_FINITE_VOLUME_METHOD;
extern int write_interval;
extern std::string out_filename;

using std::cerr;
using std::setprecision;
using std::vector;

template <typename CoeffsT>
void print_configuration_base(CoeffsT const &coeffs)
{
    cerr << "Configuration : \n";
    cerr << "  Using Finite " << (USE_FINITE_VOLUME_METHOD == true ? "Volume" : "Element")
         << " method\n";
    cerr << "  Spatial Points X axis (nb_x)  : " << NB_X << "\n";
    cerr << "  Spatial Points Y axis (nb_y)  : " << NB_Y << "\n";
    cerr << "  Temporal Points (nb_t)        : " << NB_T << "\n";
    cerr << "  Thermal diffusivity (d)       : " << D << "\n";
    cerr << "  Step in x (dx)                : " << coeffs.DX << "\n";
    cerr << "  Step in y (dy)                : " << coeffs.DY << "\n";
    cerr << "  Step in t (dt)                : " << DT << "\n";

    if (write_interval)
        cerr << "  Write interval                : " << write_interval << "\n";
}

template <typename GridT>
void ensure_mass_conservation(double initial_temp, GridT const &u, size_t t);

template <typename GridT>
double compute_total_temp(GridT u);

template <typename GridT>
void write_results(GridT u, size_t step);

template <typename GridT>
void trigger_write_frame(GridT const &u, size_t t, double initial_temp)
{
    if (write_interval == 0)
        return;
    if (t == 0) {
        write_results(u, t);
        return;
    }
    if (t % write_interval != 0)
        return;

    ensure_mass_conservation(initial_temp, u, t);
    write_results(u, t);
}

template <typename GridT>
void trigger_final_write(GridT const &u, double initial_temp)
{
    if (write_interval == 0 || (size_t)NB_T % write_interval != 0) {
        ensure_mass_conservation(initial_temp, u, (size_t)NB_T);
        write_results(u, NB_T);
    }
}
