#ifndef RELIEFOPS_PERSISTENCE_BINARYRECORDS_HPP
#define RELIEFOPS_PERSISTENCE_BINARYRECORDS_HPP

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace ReliefOps {
namespace Persistence {

// [Unit IV] Fixed-layout binary record types serialized field-by-field (no struct-padding I/O)

/// Binary archive header with magic tag, schema version, record count, and FNV-1a checksum.
struct FileHeader {
    char magic[4];
    std::uint32_t version;
    std::uint32_t count;
    std::uint32_t checksum;
};

/// Fixed-layout record representing one completed vehicle transit across a corridor.
struct TransitRecord {
    char vehicleId[16];
    char corridorId[16];
    double km;
    double tonnes;
    std::uint32_t timestamp;
};

/// Fixed-layout record representing an audited supply manifest entry.
struct AuditRecord {
    char manifestId[16];
    std::uint32_t batchNo;
    std::uint32_t supplyType;
    std::uint32_t qty;
    std::uint32_t triage;
};

/// Current binary format version number.
static const std::uint32_t kBinaryFormatVersion = 1u;

/// Safely copies up to dstSize - 1 characters into a zero-padded fixed char buffer.
void copyFixedString(char* dst, std::size_t dstSize, const std::string& src) noexcept;

/// Reads a null-terminated string from a fixed-size char buffer.
std::string readFixedString(const char* src, std::size_t srcSize);

/// Constructs a TransitRecord safely from strings and numeric fields.
TransitRecord makeTransitRecord(const std::string& vehicleId,
                                const std::string& corridorId,
                                double km,
                                double tonnes,
                                std::uint32_t timestamp) noexcept;

/// Constructs an AuditRecord safely from a manifest ID and numeric metadata.
AuditRecord makeAuditRecord(const std::string& manifestId,
                            std::uint32_t batchNo,
                            std::uint32_t supplyType,
                            std::uint32_t qty,
                            std::uint32_t triage) noexcept;

/// Compares two TransitRecord instances across all fields.
bool operator==(const TransitRecord& a, const TransitRecord& b) noexcept;

/// Compares two AuditRecord instances across all fields.
bool operator==(const AuditRecord& a, const AuditRecord& b) noexcept;

/// Returns the FNV-1a 32-bit initial offset basis.
std::uint32_t fnv1a32Init() noexcept;

/// Updates a running FNV-1a 32-bit hash over len raw bytes.
std::uint32_t fnv1a32Update(std::uint32_t hash, const void* data, std::size_t len) noexcept;

/// Computes FNV-1a checksum over the serialized field bytes of TransitRecord entries.
std::uint32_t computeChecksum(const std::vector<TransitRecord>& records) noexcept;

/// Computes FNV-1a checksum over the serialized field bytes of AuditRecord entries.
std::uint32_t computeChecksum(const std::vector<AuditRecord>& records) noexcept;

/// Writes FileHeader field-by-field to a binary output stream.
void writeHeader(std::ostream& os, const FileHeader& header);

/// Reads FileHeader field-by-field from a binary input stream.
void readHeader(std::istream& is, FileHeader& header);

/// Writes TransitRecord field-by-field to a binary output stream.
void writeRecord(std::ostream& os, const TransitRecord& record);

/// Reads TransitRecord field-by-field from a binary input stream.
void readRecord(std::istream& is, TransitRecord& record);

/// Writes AuditRecord field-by-field to a binary output stream.
void writeRecord(std::ostream& os, const AuditRecord& record);

/// Reads AuditRecord field-by-field from a binary input stream.
void readRecord(std::istream& is, AuditRecord& record);

}  // namespace Persistence
}  // namespace ReliefOps

#endif  // RELIEFOPS_PERSISTENCE_BINARYRECORDS_HPP
