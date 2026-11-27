#include "reliefops/logistics/TransportVehicle.hpp"

#include "reliefops/exceptions/ReliefExceptions.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace ReliefOps {
namespace Logistics {

// [Unit II] Static data members defined in .cpp file
int TransportVehicle::s_operational = 0;
double TransportVehicle::s_dispatchedTonnes = 0.0;

TransportVehicle::TransportVehicle(std::string id, std::size_t slots, double maxKg)
    : id_(std::move(id)),
      manifest_(nullptr),
      capacity_(slots),
      count_(0),
      maxPayloadKg_(maxKg),
      loadedKg_(0.0) {
    if (id_.empty()) {
        throw std::invalid_argument("TransportVehicle id must not be empty");
    }
    if (maxPayloadKg_ < 0.0) {
        throw std::invalid_argument("TransportVehicle maxPayloadKg must be non-negative");
    }
    if (capacity_ > 0) {
        manifest_ = new Inventory::ReliefCargo[capacity_];
    }
    ++s_operational;
}

// [Unit II] Copy constructor (deep copy)
TransportVehicle::TransportVehicle(const TransportVehicle& other)
    : id_(other.id_),
      manifest_(nullptr),
      capacity_(other.capacity_),
      count_(other.count_),
      maxPayloadKg_(other.maxPayloadKg_),
      loadedKg_(other.loadedKg_) {
    if (capacity_ > 0) {
        manifest_ = new Inventory::ReliefCargo[capacity_];
        for (std::size_t i = 0; i < count_; ++i) {
            manifest_[i] = other.manifest_[i];
        }
    }
    ++s_operational;
}

// [Unit II] Move constructor (noexcept)
TransportVehicle::TransportVehicle(TransportVehicle&& other) noexcept
    : id_(std::move(other.id_)),
      manifest_(other.manifest_),
      capacity_(other.capacity_),
      count_(other.count_),
      maxPayloadKg_(other.maxPayloadKg_),
      loadedKg_(other.loadedKg_) {
    other.manifest_ = nullptr;
    other.capacity_ = 0;
    other.count_ = 0;
    other.loadedKg_ = 0.0;
    ++s_operational;
}

// [Unit II] Copy-and-swap assignment operator (strong exception guarantee)
TransportVehicle& TransportVehicle::operator=(TransportVehicle other) {
    swap(other);
    return *this;
}

TransportVehicle::~TransportVehicle() {
    delete[] manifest_;
    manifest_ = nullptr;
    --s_operational;
}

void TransportVehicle::swap(TransportVehicle& other) noexcept {
    using std::swap;
    swap(id_, other.id_);
    swap(manifest_, other.manifest_);
    swap(capacity_, other.capacity_);
    swap(count_, other.count_);
    swap(maxPayloadKg_, other.maxPayloadKg_);
    swap(loadedKg_, other.loadedKg_);
}

const std::string& TransportVehicle::id() const noexcept {
    return id_;
}

std::size_t TransportVehicle::count() const noexcept {
    return count_;
}

std::size_t TransportVehicle::capacity() const noexcept {
    return capacity_;
}

double TransportVehicle::maxPayloadKg() const noexcept {
    return maxPayloadKg_;
}

double TransportVehicle::loadedKg() const noexcept {
    return loadedKg_;
}

const Inventory::ReliefCargo& TransportVehicle::at(std::size_t index) const {
    if (index >= count_) {
        throw std::out_of_range("TransportVehicle manifest index out of range");
    }
    return manifest_[index];
}

Inventory::ReliefCargo& TransportVehicle::at(std::size_t index) {
    if (index >= count_) {
        throw std::out_of_range("TransportVehicle manifest index out of range");
    }
    return manifest_[index];
}

TransportVehicle& TransportVehicle::operator+=(const Inventory::ReliefCargo& cargo) {
    // [Unit IV] Strong exception guarantee: check weight limit and allocate before mutating
    const double attemptedKg = loadedKg_ + cargo.totalMassKg();
    if (attemptedKg > maxPayloadKg_) {
        throw Exceptions::CargoOverweightException(attemptedKg, maxPayloadKg_);
    }

    if (count_ == capacity_) {
        const std::size_t newCapacity = capacity_ == 0 ? 4 : capacity_ * 2;
        Inventory::ReliefCargo* newBuf = new Inventory::ReliefCargo[newCapacity];
        try {
            for (std::size_t i = 0; i < count_; ++i) {
                newBuf[i] = manifest_[i];
            }
        } catch (...) {
            delete[] newBuf;
            throw;
        }
        delete[] manifest_;
        manifest_ = newBuf;
        capacity_ = newCapacity;
    }

    manifest_[count_] = cargo;
    ++count_;
    loadedKg_ = attemptedKg;
    return *this;
}

TransportVehicle& TransportVehicle::operator-=(const Inventory::ReliefCargo& cargo) {
    for (std::size_t i = 0; i < count_; ++i) {
        if (manifest_[i] == cargo) {
            const double removedMass = manifest_[i].totalMassKg();
            for (std::size_t j = i + 1; j < count_; ++j) {
                manifest_[j - 1] = manifest_[j];
            }
            --count_;
            manifest_[count_] = Inventory::ReliefCargo();
            loadedKg_ = std::max(0.0, loadedKg_ - removedMass);
            return *this;
        }
    }
    throw Exceptions::ReliefOpsException("Cargo '" + cargo.manifestId() +
                                         "' not present on vehicle '" + id_ + "'");
}

bool TransportVehicle::operator==(const TransportVehicle& other) const noexcept {
    if (id_ != other.id_ || count_ != other.count_) {
        return false;
    }
    for (std::size_t i = 0; i < count_; ++i) {
        const Inventory::ReliefCargo& a = manifest_[i];
        const Inventory::ReliefCargo& b = other.manifest_[i];
        if (!(a == b) || a.type() != b.type() || a.quantity() != b.quantity() ||
            std::fabs(a.unitMassKg() - b.unitMassKg()) > 1e-6 || a.triage() != b.triage()) {
            return false;
        }
    }
    return true;
}

bool TransportVehicle::operator!=(const TransportVehicle& other) const noexcept {
    return !(*this == other);
}

std::ostream& operator<<(std::ostream& os, const TransportVehicle& vehicle) {
    os << "Vehicle[" << vehicle.id_ << "] items=" << vehicle.count_ << "/" << vehicle.capacity_
       << " payload=" << std::fixed << std::setprecision(1) << vehicle.loadedKg_ << "/"
       << vehicle.maxPayloadKg_ << " kg\n";
    for (std::size_t i = 0; i < vehicle.count_; ++i) {
        const Inventory::ReliefCargo& c = vehicle.manifest_[i];
        os << "  " << std::setw(12) << std::left << c.manifestId() << " batch=" << std::setw(5)
           << c.batchNo() << " type=" << std::setw(15) << toString(c.type())
           << " qty=" << std::setw(5) << c.quantity() << " mass=" << std::setw(7)
           << c.totalMassKg() << " triage=" << toString(c.triage()) << "\n";
    }
    return os;
}

std::istream& operator>>(std::istream& is, TransportVehicle& vehicle) {
    // [Unit IV] Strong exception guarantee: stage incoming cargo before replacing manifest
    std::size_t incomingCount = 0;
    if (!(is >> incomingCount)) {
        return is;
    }

    TransportVehicle staged(vehicle.id_, incomingCount > 0 ? incomingCount : 1,
                            vehicle.maxPayloadKg_);
    for (std::size_t i = 0; i < incomingCount; ++i) {
        Inventory::ReliefCargo item;
        if (!(is >> item)) {
            is.setstate(std::ios::failbit);
            return is;
        }
        staged += item;
    }
    vehicle.swap(staged);
    return is;
}

int TransportVehicle::operationalCount() noexcept {
    return s_operational;
}

double TransportVehicle::totalDispatchedTonnes() noexcept {
    return s_dispatchedTonnes;
}

void TransportVehicle::recordDispatch(double kg) noexcept {
    if (kg > 0.0) {
        s_dispatchedTonnes += kg / 1000.0;
    }
}

}  // namespace Logistics
}  // namespace ReliefOps
