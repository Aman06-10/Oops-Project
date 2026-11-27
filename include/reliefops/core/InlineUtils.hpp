#ifndef RELIEFOPS_CORE_INLINEUTILS_HPP
#define RELIEFOPS_CORE_INLINEUTILS_HPP

#include "reliefops/core/Types.hpp"

#include <cmath>

namespace ReliefOps {

// [Unit I] Inline utility functions for fast geospatial and payload math

/// Computes great-circle distance in kilometres between two GeoPoints via the Haversine formula.
inline double haversineKm(GeoPoint a, GeoPoint b) noexcept {
    const double kPi = 3.14159265358979323846;
    const double kEarthRadiusKm = 6371.0;
    const double kDegToRad = kPi / 180.0;

    const double lat1 = a.lat * kDegToRad;
    const double lat2 = b.lat * kDegToRad;
    const double dLat = (b.lat - a.lat) * kDegToRad;
    const double dLon = (b.lon - a.lon) * kDegToRad;

    const double sinHalfLat = std::sin(dLat * 0.5);
    const double sinHalfLon = std::sin(dLon * 0.5);
    double h = sinHalfLat * sinHalfLat +
               std::cos(lat1) * std::cos(lat2) * sinHalfLon * sinHalfLon;
    if (h < 0.0) {
        h = 0.0;
    } else if (h > 1.0) {
        h = 1.0;
    }
    const double c = 2.0 * std::asin(std::sqrt(h));
    return kEarthRadiusKm * c;
}

/// Computes payload utilisation percentage (0.0..100.0+) given loaded mass and capacity in kg.
inline double payloadUtilisation(double loaded, double cap) noexcept {
    if (cap <= 0.0 || loaded <= 0.0) {
        return 0.0;
    }
    return (loaded / cap) * 100.0;
}

/// Computes fuel required in litres for a distance in km at a given burn rate (L/km).
inline double fuelRequired(double km, double burnPerKm) noexcept {
    if (km <= 0.0 || burnPerKm <= 0.0) {
        return 0.0;
    }
    return km * burnPerKm;
}

}  // namespace ReliefOps

#endif  // RELIEFOPS_CORE_INLINEUTILS_HPP
