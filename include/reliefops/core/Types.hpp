#ifndef RELIEFOPS_CORE_TYPES_HPP
#define RELIEFOPS_CORE_TYPES_HPP

#include <cstddef>
#include <memory>
#include <utility>

// [Unit I] Top-level namespace organisation and forward declaration
namespace ReliefOps {

class IncidentCommander;

/// Categories of emergency relief supplies tracked by depots and vehicles.
enum class SupplyType {
    RationKit = 0,
    TraumaMedicine = 1,
    WaterTank = 2,
    ThermalBlanket = 3
};

/// Medical and operational urgency levels for cargo and dispatch requests.
enum class TriageLevel {
    Routine = 0,
    Urgent = 1,
    Critical = 2
};

/// Physical terrain categories for disaster transport corridors.
enum class Terrain {
    Road = 0,
    Rubble = 1,
    Water = 2,
    Air = 3
};

/// Geographic coordinate pair in decimal degrees.
struct GeoPoint {
    double lat;
    double lon;
};

/// Custom hash functor for scoped enums (required for std::unordered_map in C++11).
struct EnumHash {
    /// Returns a hash value for any scoped or unscoped enum.
    template <typename EnumT>
    std::size_t operator()(EnumT value) const noexcept {
        return static_cast<std::size_t>(value);
    }
};

/// C++11-compatible replacement for std::make_unique (single-object construction).
template <typename T, typename... Args>
std::unique_ptr<T> make_unique_compat(Args&&... args) {
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}

/// Returns a human-readable label for a SupplyType enumerator.
const char* toString(SupplyType type) noexcept;

/// Returns a human-readable label for a TriageLevel enumerator.
const char* toString(TriageLevel level) noexcept;

/// Returns a human-readable label for a Terrain enumerator.
const char* toString(Terrain terrain) noexcept;

/// Returns true if an integer maps to a valid SupplyType enumerator.
bool isValidSupplyType(int value) noexcept;

/// Returns true if an integer maps to a valid TriageLevel enumerator.
bool isValidTriageLevel(int value) noexcept;

/// Returns true if an integer maps to a valid Terrain enumerator.
bool isValidTerrain(int value) noexcept;

}  // namespace ReliefOps

#endif  // RELIEFOPS_CORE_TYPES_HPP
