#ifndef RELIEFOPS_PERSISTENCE_AUDITSTORE_HPP
#define RELIEFOPS_PERSISTENCE_AUDITSTORE_HPP

#include "reliefops/persistence/BinaryRecords.hpp"

#include <string>
#include <vector>

namespace ReliefOps {
namespace Persistence {

// [Unit IV] Atomic binary persistence using temp file + flush + std::rename + FNV-1a checksum
/// Persists and verifies manifest AuditRecord collections atomically on disk.
class AuditStore {
public:
    /// Constructs an AuditStore bound to the specified binary file path.
    explicit AuditStore(std::string path);

    /// Returns the target binary file path.
    const std::string& path() const noexcept;

    /// Atomically writes all audit records via "<path>.tmp", flush, close, and std::rename().
    void saveAtomic(const std::vector<AuditRecord>& records) const;

    /// Loads audit records, verifying magic, format version, and FNV-1a checksum.
    std::vector<AuditRecord> load() const;

private:
    std::string path_;
};

/// Persists and verifies TransitRecord log entries atomically on disk.
class TransitStore {
public:
    /// Constructs a TransitStore bound to the specified binary file path.
    explicit TransitStore(std::string path);

    /// Returns the target binary file path.
    const std::string& path() const noexcept;

    /// Atomically writes all transit records via "<path>.tmp", flush, close, and std::rename().
    void saveAtomic(const std::vector<TransitRecord>& records) const;

    /// Loads transit records, verifying magic, format version, and FNV-1a checksum.
    std::vector<TransitRecord> load() const;

private:
    std::string path_;
};

}  // namespace Persistence
}  // namespace ReliefOps

#endif  // RELIEFOPS_PERSISTENCE_AUDITSTORE_HPP
