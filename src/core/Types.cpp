#include "reliefops/core/Types.hpp"

namespace ReliefOps {

const char* toString(SupplyType type) noexcept {
    switch (type) {
        case SupplyType::RationKit:
            return "RationKit";
        case SupplyType::TraumaMedicine:
            return "TraumaMedicine";
        case SupplyType::WaterTank:
            return "WaterTank";
        case SupplyType::ThermalBlanket:
            return "ThermalBlanket";
    }
    return "UnknownSupply";
}

const char* toString(TriageLevel level) noexcept {
    switch (level) {
        case TriageLevel::Routine:
            return "Routine";
        case TriageLevel::Urgent:
            return "Urgent";
        case TriageLevel::Critical:
            return "Critical";
    }
    return "UnknownTriage";
}

const char* toString(Terrain terrain) noexcept {
    switch (terrain) {
        case Terrain::Road:
            return "Road";
        case Terrain::Rubble:
            return "Rubble";
        case Terrain::Water:
            return "Water";
        case Terrain::Air:
            return "Air";
    }
    return "UnknownTerrain";
}

bool isValidSupplyType(int value) noexcept {
    return value >= static_cast<int>(SupplyType::RationKit) &&
           value <= static_cast<int>(SupplyType::ThermalBlanket);
}

bool isValidTriageLevel(int value) noexcept {
    return value >= static_cast<int>(TriageLevel::Routine) &&
           value <= static_cast<int>(TriageLevel::Critical);
}

bool isValidTerrain(int value) noexcept {
    return value >= static_cast<int>(Terrain::Road) &&
           value <= static_cast<int>(Terrain::Air);
}

}  // namespace ReliefOps
