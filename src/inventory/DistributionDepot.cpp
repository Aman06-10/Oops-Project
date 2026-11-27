#include "reliefops/inventory/DistributionDepot.hpp"

#include "reliefops/exceptions/ReliefExceptions.hpp"

#include <istream>
#include <ostream>
#include <stdexcept>

namespace ReliefOps {
namespace Inventory {

DistributionDepot::DistributionDepot(std::string name, GeoPoint location)
    : name_(name), location_(location), stock_() {
    if (name_.empty()) {
        throw std::invalid_argument("DistributionDepot name must not be empty");
    }
}

const std::string& DistributionDepot::name() const noexcept {
    return name_;
}

GeoPoint DistributionDepot::location() const noexcept {
    return location_;
}

bool DistributionDepot::hasStock(SupplyType type) const noexcept {
    return stock_.find(type) != stock_.end();
}

int DistributionDepot::availableUnits(SupplyType type) const noexcept {
    const std::unordered_map<SupplyType, ReliefCargo, EnumHash>::const_iterator it =
        stock_.find(type);
    if (it == stock_.end()) {
        return 0;
    }
    return it->second.quantity();
}

double DistributionDepot::totalMassKg() const noexcept {
    double sum = 0.0;
    for (std::unordered_map<SupplyType, ReliefCargo, EnumHash>::const_iterator it = stock_.begin();
         it != stock_.end(); ++it) {
        sum += it->second.totalMassKg();
    }
    return sum;
}

ReliefCargo& DistributionDepot::stockOf(SupplyType type) {
    const std::unordered_map<SupplyType, ReliefCargo, EnumHash>::iterator it = stock_.find(type);
    if (it == stock_.end()) {
        throw Exceptions::InventoryShortageException(type, 1, 0);
    }
    return it->second;
}

const ReliefCargo& DistributionDepot::stockOf(SupplyType type) const {
    const std::unordered_map<SupplyType, ReliefCargo, EnumHash>::const_iterator it =
        stock_.find(type);
    if (it == stock_.end()) {
        throw Exceptions::InventoryShortageException(type, 1, 0);
    }
    return it->second;
}

const std::unordered_map<SupplyType, ReliefCargo, EnumHash>&
DistributionDepot::stockMap() const noexcept {
    return stock_;
}

DistributionDepot& DistributionDepot::operator+=(const ReliefCargo& cargo) {
    // [Unit IV] Strong exception guarantee: validate before mutating stock_
    const std::unordered_map<SupplyType, ReliefCargo, EnumHash>::iterator it =
        stock_.find(cargo.type());
    if (it == stock_.end()) {
        stock_.insert(std::make_pair(cargo.type(), cargo));
    } else {
        const int newQty = it->second.quantity() + cargo.quantity();
        it->second.setQuantity(newQty);
        if (cargo.triage() > it->second.triage()) {
            it->second.setTriage(cargo.triage());
        }
        if (it->second.unitMassKg() <= 0.0 && cargo.unitMassKg() > 0.0) {
            it->second.setUnitMassKg(cargo.unitMassKg());
        }
    }
    return *this;
}

DistributionDepot& DistributionDepot::operator-=(const ReliefCargo& cargo) {
    // [Unit IV] Strong exception guarantee: throw before mutating stock_ on shortage
    const int available = availableUnits(cargo.type());
    const int requested = cargo.quantity();
    if (requested > available) {
        throw Exceptions::InventoryShortageException(cargo.type(), requested, available);
    }
    if (requested == 0) {
        return *this;
    }
    ReliefCargo& current = stock_.at(cargo.type());
    current.setQuantity(available - requested);
    return *this;
}

std::ostream& operator<<(std::ostream& os, const DistributionDepot& depot) {
    os << "Depot[" << depot.name_ << " @ (" << depot.location_.lat << ", " << depot.location_.lon
       << ")] totalMass=" << depot.totalMassKg() << " kg\n";
    for (std::unordered_map<SupplyType, ReliefCargo, EnumHash>::const_iterator it =
             depot.stock_.begin();
         it != depot.stock_.end(); ++it) {
        os << "  - " << toString(it->first) << ": " << it->second.quantity() << " units ("
           << it->second.totalMassKg() << " kg, triage=" << toString(it->second.triage()) << ")\n";
    }
    return os;
}

std::istream& operator>>(std::istream& is, DistributionDepot& depot) {
    ReliefCargo cargo;
    while (is >> cargo) {
        depot += cargo;
    }
    if (is.eof()) {
        is.clear(std::ios::eofbit);
    }
    return is;
}

}  // namespace Inventory
}  // namespace ReliefOps
