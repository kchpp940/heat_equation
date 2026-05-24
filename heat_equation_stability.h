#pragma once
#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

enum class Axis { X, Y, Z };

inline const char *axis_name(Axis a)
{
    switch (a) {
        case Axis::X: return "X";
        case Axis::Y: return "Y";
        case Axis::Z: return "Z";
    }
    return "?";
}

struct StabilityResult {
    std::unordered_map<Axis, double> fourier;
    std::vector<Axis> axis_order;
    double sum;
    bool stable;

    double coeff(Axis axis) const
    {
        auto it = fourier.find(axis);
        if (it == fourier.end())
            throw std::runtime_error(
                std::string("StabilityResult: axis '") + axis_name(axis) + "' not found");
        return it->second;
    }
};

inline StabilityResult check_stability(double D, double DT,
                                        std::initializer_list<std::pair<Axis, double>> axes)
{
    StabilityResult r;
    r.sum = 0.0;
    for (auto &axis : axes) {
        double f = D * DT / axis.second;
        r.fourier[axis.first] = f;
        r.axis_order.push_back(axis.first);
        r.sum += f;
    }
    r.stable = (r.sum <= 0.5);
    return r;
}

inline void print_stability_error(const StabilityResult &r)
{
    std::string formula = "D*DT*(";
    for (size_t i = 0; i < r.axis_order.size(); ++i) {
        if (i > 0) formula += " + ";
        formula += "1/D" + std::string(axis_name(r.axis_order[i])) + "2";
    }
    formula += ")";
    std::cerr << "Stability condition is not met : " << formula
              << " = " << r.sum << " (must be <= 1/2)\n";
}
