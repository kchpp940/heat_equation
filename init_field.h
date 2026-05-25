#ifndef INIT_FIELD_H
#define INIT_FIELD_H

#include <string>
#include <vector>
#include <cmath>
#include <stdexcept>
#include <sstream>

enum InitFieldMode {
    INIT_POINT = 0,
    INIT_GAUSS = 1,
    INIT_RECT = 2,
    INIT_SIN = 3,
    INIT_UNKNOWN = -1
};

struct InitFieldConfig {
    InitFieldMode mode = INIT_GAUSS;
    double amplitude = 100.0;
    double center_x = -1.0;
    double center_y = -1.0;
    double center_z = -1.0;
    double width = 10.0;
    double frequency = 1.0;
    double background = 0.0;

    bool center_x_set = false;
    bool center_y_set = false;
    bool center_z_set = false;
    bool width_set = false;
    bool frequency_set = false;
    bool amplitude_set = false;
    bool background_set = false;

    std::string mode_to_string() const {
        switch (mode) {
            case INIT_POINT: return "point";
            case INIT_GAUSS: return "gauss";
            case INIT_RECT: return "rect";
            case INIT_SIN: return "sin";
            default: return "unknown";
        }
    }

    static InitFieldMode string_to_mode(const std::string& s) {
        if (s == "point") return INIT_POINT;
        if (s == "gauss") return INIT_GAUSS;
        if (s == "rect") return INIT_RECT;
        if (s == "sin") return INIT_SIN;
        return INIT_UNKNOWN;
    }

    std::string mode_display(int dim) const {
        if (mode == INIT_RECT) {
            switch (dim) {
                case 1: return "rect (1D interval)";
                case 2: return "rect (2D rectangle)";
                case 3: return "rect (3D box)";
            }
        }
        return mode_to_string();
    }
};

inline void validate_config(const InitFieldConfig& cfg, int dim) {
    std::stringstream errors;

    if (dim == 1) {
        if (cfg.center_y_set) {
            errors << "Error: --init-center-y is not valid for 1D solver.\n";
        }
        if (cfg.center_z_set) {
            errors << "Error: --init-center-z is not valid for 1D solver.\n";
        }
    }

    if (dim == 2) {
        if (cfg.center_z_set) {
            errors << "Error: --init-center-z is not valid for 2D solver.\n";
        }
    }

    if (cfg.mode == INIT_RECT && dim == 3 && cfg.width_set) {
        if (cfg.width <= 0) {
            errors << "Error: --init-width must be positive for rect mode.\n";
        }
    }

    if (cfg.mode == INIT_GAUSS && cfg.width_set) {
        if (cfg.width <= 0) {
            errors << "Error: --init-width must be positive for gauss mode.\n";
        }
    }

    if (cfg.mode == INIT_SIN && cfg.frequency_set) {
        if (cfg.frequency <= 0) {
            errors << "Error: --init-freq must be positive for sin mode.\n";
        }
    }

    if (cfg.center_x_set && cfg.center_x < 0) {
        errors << "Error: --init-center-x must be non-negative when explicitly set.\n";
    }
    if (cfg.center_y_set && cfg.center_y < 0) {
        errors << "Error: --init-center-y must be non-negative when explicitly set.\n";
    }
    if (cfg.center_z_set && cfg.center_z < 0) {
        errors << "Error: --init-center-z must be non-negative when explicitly set.\n";
    }

    std::string err_str = errors.str();
    if (!err_str.empty()) {
        throw std::invalid_argument(err_str);
    }
}

inline std::string build_metadata_line(const InitFieldConfig& cfg, int dim) {
    std::string meta = "#INIT_FIELD=" + cfg.mode_to_string();
    meta += " amplitude=" + std::to_string(cfg.amplitude);
    meta += " center_x=" + std::to_string(cfg.center_x);
    if (dim >= 2) meta += " center_y=" + std::to_string(cfg.center_y);
    if (dim >= 3) meta += " center_z=" + std::to_string(cfg.center_z);
    meta += " width=" + std::to_string(cfg.width);
    meta += " frequency=" + std::to_string(cfg.frequency);
    meta += " background=" + std::to_string(cfg.background);
    return meta;
}

inline void apply_init_field_1d(std::vector<std::vector<double>>& u, size_t nb_x, const InitFieldConfig& cfg) {
    double cx = (cfg.center_x < 0) ? (nb_x + 1) / 2.0 : cfg.center_x;

    switch (cfg.mode) {
        case INIT_POINT: {
            int cxi = static_cast<int>(cx);
            if (cxi >= 0 && cxi < static_cast<int>(nb_x + 2)) {
                u[0][cxi] = cfg.amplitude + cfg.background;
            }
            break;
        }
        case INIT_GAUSS: {
            double sigma = cfg.width;
            double two_sigma2 = 2.0 * sigma * sigma;
            for (size_t i = 0; i < nb_x + 2; ++i) {
                double dx = i - cx;
                u[0][i] = cfg.background + cfg.amplitude * std::exp(-dx * dx / two_sigma2);
            }
            break;
        }
        case INIT_RECT: {
            double half_w = cfg.width / 2.0;
            for (size_t i = 0; i < nb_x + 2; ++i) {
                if (std::abs(i - cx) <= half_w) {
                    u[0][i] = cfg.background + cfg.amplitude;
                } else {
                    u[0][i] = cfg.background;
                }
            }
            break;
        }
        case INIT_SIN: {
            for (size_t i = 0; i < nb_x + 2; ++i) {
                double x = i / static_cast<double>(nb_x + 1);
                u[0][i] = cfg.background + cfg.amplitude * std::sin(M_PI * cfg.frequency * x);
            }
            break;
        }
        default:
            break;
    }
}

inline void apply_init_field_2d(std::vector<std::vector<double>>& u, size_t nb_x, size_t nb_y, const InitFieldConfig& cfg) {
    double cx = (cfg.center_x < 0) ? (nb_x + 1) / 2.0 : cfg.center_x;
    double cy = (cfg.center_y < 0) ? (nb_y + 1) / 2.0 : cfg.center_y;

    switch (cfg.mode) {
        case INIT_POINT: {
            int cxi = static_cast<int>(cx);
            int cyi = static_cast<int>(cy);
            if (cxi >= 0 && cxi < static_cast<int>(nb_x + 2) &&
                cyi >= 0 && cyi < static_cast<int>(nb_y + 2)) {
                u[cxi][cyi] = cfg.amplitude + cfg.background;
            }
            break;
        }
        case INIT_GAUSS: {
            double sigma = cfg.width;
            double two_sigma2 = 2.0 * sigma * sigma;
            for (size_t i = 0; i < nb_x + 2; ++i) {
                for (size_t j = 0; j < nb_y + 2; ++j) {
                    double dx = i - cx;
                    double dy = j - cy;
                    u[i][j] = cfg.background + cfg.amplitude * std::exp(-(dx * dx + dy * dy) / two_sigma2);
                }
            }
            break;
        }
        case INIT_RECT: {
            double half_w = cfg.width / 2.0;
            double half_h = cfg.width / 2.0;
            for (size_t i = 0; i < nb_x + 2; ++i) {
                for (size_t j = 0; j < nb_y + 2; ++j) {
                    if (std::abs(i - cx) <= half_w && std::abs(j - cy) <= half_h) {
                        u[i][j] = cfg.background + cfg.amplitude;
                    } else {
                        u[i][j] = cfg.background;
                    }
                }
            }
            break;
        }
        case INIT_SIN: {
            for (size_t i = 0; i < nb_x + 2; ++i) {
                for (size_t j = 0; j < nb_y + 2; ++j) {
                    double x = i / static_cast<double>(nb_x + 1);
                    double y = j / static_cast<double>(nb_y + 1);
                    u[i][j] = cfg.background + cfg.amplitude * std::sin(M_PI * cfg.frequency * x) *
                                                        std::sin(M_PI * cfg.frequency * y);
                }
            }
            break;
        }
        default:
            break;
    }
}

inline void apply_init_field_3d(std::vector<std::vector<std::vector<double>>>& u, size_t nb_x, size_t nb_y, size_t nb_z, const InitFieldConfig& cfg) {
    double cx = (cfg.center_x < 0) ? (nb_x + 1) / 2.0 : cfg.center_x;
    double cy = (cfg.center_y < 0) ? (nb_y + 1) / 2.0 : cfg.center_y;
    double cz = (cfg.center_z < 0) ? (nb_z + 1) / 2.0 : cfg.center_z;

    switch (cfg.mode) {
        case INIT_POINT: {
            int cxi = static_cast<int>(cx);
            int cyi = static_cast<int>(cy);
            int czi = static_cast<int>(cz);
            if (cxi >= 0 && cxi < static_cast<int>(nb_x + 2) &&
                cyi >= 0 && cyi < static_cast<int>(nb_y + 2) &&
                czi >= 0 && czi < static_cast<int>(nb_z + 2)) {
                u[cxi][cyi][czi] = cfg.amplitude + cfg.background;
            }
            break;
        }
        case INIT_GAUSS: {
            double sigma = cfg.width;
            double two_sigma2 = 2.0 * sigma * sigma;
            for (size_t i = 0; i < nb_x + 2; ++i) {
                for (size_t j = 0; j < nb_y + 2; ++j) {
                    for (size_t k = 0; k < nb_z + 2; ++k) {
                        double dx = i - cx;
                        double dy = j - cy;
                        double dz = k - cz;
                        u[i][j][k] = cfg.background + cfg.amplitude * std::exp(-(dx * dx + dy * dy + dz * dz) / two_sigma2);
                    }
                }
            }
            break;
        }
        case INIT_RECT: {
            double half_w = cfg.width / 2.0;
            double half_h = cfg.width / 2.0;
            double half_d = cfg.width / 2.0;
            for (size_t i = 0; i < nb_x + 2; ++i) {
                for (size_t j = 0; j < nb_y + 2; ++j) {
                    for (size_t k = 0; k < nb_z + 2; ++k) {
                        if (std::abs(i - cx) <= half_w &&
                            std::abs(j - cy) <= half_h &&
                            std::abs(k - cz) <= half_d) {
                            u[i][j][k] = cfg.background + cfg.amplitude;
                        } else {
                            u[i][j][k] = cfg.background;
                        }
                    }
                }
            }
            break;
        }
        case INIT_SIN: {
            for (size_t i = 0; i < nb_x + 2; ++i) {
                for (size_t j = 0; j < nb_y + 2; ++j) {
                    for (size_t k = 0; k < nb_z + 2; ++k) {
                        double x = i / static_cast<double>(nb_x + 1);
                        double y = j / static_cast<double>(nb_y + 1);
                        double z = k / static_cast<double>(nb_z + 1);
                        u[i][j][k] = cfg.background + cfg.amplitude *
                            std::sin(M_PI * cfg.frequency * x) *
                            std::sin(M_PI * cfg.frequency * y) *
                            std::sin(M_PI * cfg.frequency * z);
                    }
                }
            }
            break;
        }
        default:
            break;
    }
}

#endif // INIT_FIELD_H
