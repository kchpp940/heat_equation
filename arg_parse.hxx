#ifndef HEAT_ARG_PARSE_HXX
#define HEAT_ARG_PARSE_HXX

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

namespace heat_arg {

/*
 * Strictly parse an unsigned integer count (used for grid sizes,
 * time-step counts, and write-interval). Rejects:
 *   - empty strings
 *   - anything that is not a well-formed positive integer (e.g. "3.14",
 *     "-5", "abc", "nan", "inf", "0x10")
 *   - leading / trailing whitespace
 *   - value of 0 (zero would allocate empty storage, skip the loop, or
 *     disable intermediate output via a back-door semantic)
 *   - value exceeding size_t (would wrap or overflow)
 *
 * On success the parsed value is written to *out and the function returns
 * true.  On any failure the function prints a single-line error to stderr
 * and returns false; the caller MUST then abort with a non-zero exit so
 * that no allocation or stability check runs on garbage input.
 */
inline bool parse_grid_count(const char *arg,
                             const char *flag,
                             std::size_t &out)
{
    if (arg == nullptr || *arg == '\0') {
        std::cerr << "Error: option " << flag
                  << " requires a non-empty positive integer argument\n";
        return false;
    }

    const char *p = arg;
    if (*p < '0' || *p > '9') {
        std::cerr << "Error: option " << flag
                  << " requires a positive integer, got '" << arg << "'\n";
        return false;
    }

    while (*p) {
        if (*p < '0' || *p > '9') {
            std::cerr << "Error: option " << flag
                      << " requires an integer (no decimal/exponent), got '"
                      << arg << "'\n";
            return false;
        }
        ++p;
    }

    errno = 0;
    char *end = nullptr;
    unsigned long long v = std::strtoull(arg, &end, 10);
    if (errno == ERANGE || v == 0ULL
        || v > static_cast<unsigned long long>(
                   std::numeric_limits<std::size_t>::max())) {
        std::cerr << "Error: option " << flag
                  << " value is out of range, got '" << arg << "'\n";
        return false;
    }
    if (end == arg || (end != nullptr && *end != '\0')) {
        std::cerr << "Error: option " << flag
                  << " requires a positive integer, got '" << arg << "'\n";
        return false;
    }

    out = static_cast<std::size_t>(v);
    return true;
}

/*
 * Strictly parse a positive, finite floating-point value (used for the
 * thermal diffusivity 'd' and the time step 'dt').  Rejects:
 *   - empty / malformed strings
 *   - NaN, Inf, -Inf
 *   - values <= 0 (negative or zero would break the stability check or
 *     silently produce non-physical results)
 *   - leading whitespace or '+' sign (so that " nan " and "+0" are
 *     rejected explicitly instead of being parsed into a silent NaN/zero)
 */
inline bool parse_positive_double(const char *arg,
                                  const char *flag,
                                  double &out)
{
    if (arg == nullptr || *arg == '\0') {
        std::cerr << "Error: option " << flag
                  << " requires a non-empty numeric argument\n";
        return false;
    }

    if (*arg == ' ' || *arg == '\t' || *arg == '+') {
        std::cerr << "Error: option " << flag
                  << " value must not start with whitespace or '+', got '"
                  << arg << "'\n";
        return false;
    }

    errno = 0;
    char *end = nullptr;
    double v = std::strtod(arg, &end);
    if (end == arg || (end != nullptr && *end != '\0')) {
        std::cerr << "Error: option " << flag
                  << " requires a numeric value, got '" << arg << "'\n";
        return false;
    }
    if (errno == ERANGE || !std::isfinite(v)) {
        std::cerr << "Error: option " << flag
                  << " value must be a finite number, got '" << arg << "'\n";
        return false;
    }
    if (v <= 0.0) {
        std::cerr << "Error: option " << flag
                  << " value must be strictly positive, got '" << arg
                  << "'\n";
        return false;
    }

    out = v;
    return true;
}

} // namespace heat_arg

#endif // HEAT_ARG_PARSE_HXX
