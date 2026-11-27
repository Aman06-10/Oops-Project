#include "reliefops/inventory/ReliefCargo.hpp"

#include <istream>
#include <ostream>
#include <stdexcept>

namespace ReliefOps {
namespace Inventory {

ReliefCargo::ReliefCargo()
    : manifestId_("UNASSIGNED"),
      batchNo_(0),
      type_(SupplyType::RationKit),
      quantity_(0),
      unitMassKg_(0.0),
      triage_(TriageLevel::Routine) {}

ReliefCargo::ReliefCargo(std::string manifestId,
                         int batchNo,
                         SupplyType type,
                         int quantity,
                         double unitMassKg,
                         TriageLevel triage)
    : manifestId_(manifestId),
      batchNo_(batchNo),
      type_(type),
      quantity_(quantity),
      unitMassKg_(unitMassKg),
      triage_(triage) {
    if (manifestId_.empty()) {
        throw std::invalid_argument("ReliefCargo manifestId must not be empty");
    }
    if (batchNo_ < 0) {
        throw std::invalid_argument("ReliefCargo batchNo must be non-negative");
    }
    if (quantity_ < 0) {
        throw std::invalid_argument("ReliefCargo quantity must be non-negative");
    }
    if (unitMassKg_ < 0.0) {
        throw std::invalid_argument("ReliefCargo unitMassKg must be non-negative");
    }
}

const std::string& ReliefCargo::manifestId() const noexcept {
    return manifestId_;
}

int ReliefCargo::batchNo() const noexcept {
    return batchNo_;
}

SupplyType ReliefCargo::type() const noexcept {
    return type_;
}

int& ReliefCargo::quantity() noexcept {
    return quantity_;
}

int ReliefCargo::quantity() const noexcept {
    return quantity_;
}

double ReliefCargo::unitMassKg() const noexcept {
    return unitMassKg_;
}

TriageLevel ReliefCargo::triage() const noexcept {
    return triage_;
}

double ReliefCargo::totalMassKg() const noexcept {
    return static_cast<double>(quantity_) * unitMassKg_;
}

void ReliefCargo::setManifestId(const std::string& id) {
    if (id.empty()) {
        throw std::invalid_argument("ReliefCargo manifestId must not be empty");
    }
    manifestId_ = id;
}

void ReliefCargo::setBatchNo(int batchNo) {
    if (batchNo < 0) {
        throw std::invalid_argument("ReliefCargo batchNo must be non-negative");
    }
    batchNo_ = batchNo;
}

void ReliefCargo::setType(SupplyType type) noexcept {
    type_ = type;
}

void ReliefCargo::setQuantity(int qty) {
    if (qty < 0) {
        throw std::invalid_argument("ReliefCargo quantity must be non-negative");
    }
    quantity_ = qty;
}

void ReliefCargo::setUnitMassKg(double massKg) {
    if (massKg < 0.0) {
        throw std::invalid_argument("ReliefCargo unitMassKg must be non-negative");
    }
    unitMassKg_ = massKg;
}

void ReliefCargo::setTriage(TriageLevel triage) noexcept {
    triage_ = triage;
}

bool ReliefCargo::operator==(const ReliefCargo& other) const noexcept {
    return manifestId_ == other.manifestId_ && batchNo_ == other.batchNo_;
}

bool ReliefCargo::operator!=(const ReliefCargo& other) const noexcept {
    return !(*this == other);
}

std::ostream& operator<<(std::ostream& os, const ReliefCargo& cargo) {
    os << cargo.manifestId_ << ' ' << cargo.batchNo_ << ' ' << static_cast<int>(cargo.type_) << ' '
       << cargo.quantity_ << ' ' << cargo.unitMassKg_ << ' ' << static_cast<int>(cargo.triage_);
    return os;
}

std::istream& operator>>(std::istream& is, ReliefCargo& cargo) {
    std::string id;
    int batch = 0;
    int typeInt = 0;
    int qty = 0;
    double mass = 0.0;
    int triageInt = 0;

    if (!(is >> id >> batch >> typeInt >> qty >> mass >> triageInt)) {
        return is;
    }

    if (id.empty() || batch < 0 || !isValidSupplyType(typeInt) || qty < 0 || mass < 0.0 ||
        !isValidTriageLevel(triageInt)) {
        // [Unit IV] Strong guarantee: leave target cargo untouched and signal stream error
        is.setstate(std::ios::failbit);
        return is;
    }

    cargo = ReliefCargo(id, batch, static_cast<SupplyType>(typeInt), qty, mass,
                        static_cast<TriageLevel>(triageInt));
    return is;
}

}  // namespace Inventory
}  // namespace ReliefOps
