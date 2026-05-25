#pragma once

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <string>

namespace arg_parse {

/**
 * Parse a CLI argument as a positive integer (> 0).
 * On success, stores the result in *out and returns true.
 * On failure, prints a unified "Error: ..." message to stderr and returns false.
 * The caller is expected to return 1 (or otherwise abort) on failure.
 */
inline bool parse_positive_int(const char *label, const char *optarg, int *out)
{
    if (!optarg || *optarg == '\0') {
        std::cerr << "Error: " << label << " is empty, must be a positive integer.\n";
        return false;
    }

    char *endp = nullptr;
    errno = 0;
    long parsed = std::strtol(optarg, &endp, 10);

    if (endp == optarg) {
        std::cerr << "Error: " << label << " \"" << optarg
                  << "\" is not a valid integer.\n";
        return false;
    }
    if (endp && *endp != '\0') {
        std::cerr << "Error: " << label << " \"" << optarg
                  << "\" contains trailing non-numeric characters.\n";
        return false;
    }
    if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX) {
        std::cerr << "Error: " << label << " \"" << optarg
                  << "\" is out of range.\n";
        return false;
    }
    if (parsed <= 0) {
        std::cerr << "Error: " << label << " \"" << optarg
                  << "\" must be a positive integer.\n";
        return false;
    }

    *out = static_cast<int>(parsed);
    return true;
}

/**
 * Parse a CLI argument as a positive real number (> 0).
 * Used for grid sizes (x/y/z) and temporal steps (t), which must be > 0.
 * Also used for the thermal diffusivity coefficient (d), which must be > 0.
 */
inline bool parse_positive_double(const char *label, const char *optarg, double *out)
{
    if (!optarg || *optarg == '\0') {
        std::cerr << "Error: " << label << " is empty, must be a positive number.\n";
        return false;
    }

    char *endp = nullptr;
    errno = 0;
    double parsed = std::strtod(optarg, &endp);

    if (endp == optarg) {
        std::cerr << "Error: " << label << " \"" << optarg
                  << "\" is not a valid number.\n";
        return false;
    }
    if (endp && *endp != '\0') {
        std::cerr << "Error: " << label << " \"" << optarg
                  << "\" contains trailing non-numeric characters.\n";
        return false;
    }
    if (errno == ERANGE) {
        std::cerr << "Error: " << label << " \"" << optarg
                  << "\" is out of range.\n";
        return false;
    }
    if (!(parsed > 0.0)) {
        std::cerr << "Error: " << label << " \"" << optarg
                  << "\" must be a positive number.\n";
        return false;
    }

    *out = parsed;
    return true;
}

} // namespace arg_parse
