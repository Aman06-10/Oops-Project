#include "reliefops/persistence/BinaryRecords.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <istream>
#include <ostream>

namespace ReliefOps {
namespace Persistence {

namespace {

template <typename T>
void writePrimitive(std::ostream& os, const T& value) {
    os.write(reinterpret_cast<const char*>(&value), sizeof(T));
}

template <typename T>
void readPrimitive(std::istream& is, T& value) {
    is.read(reinterpret_cast<char*>(&value), sizeof(T));
}

template <typename T>
std::uint32_t hashPrimitive(std::uint32_t hash, const T& value) noexcept {
    return fnv1a32Update(hash, &value, sizeof(T));
}

}  // namespace

void copyFixedString(char* dst, std::size_t dstSize, const std::string& src) noexcept {
    if (dst == nullptr || dstSize == 0) {
        return;
    }
    std::memset(dst, 0, dstSize);
    const std::size_t copyLen = std::min(src.size(), dstSize - 1);
    std::memcpy(dst, src.data(), copyLen);
}

std::string readFixedString(const char* src, std::size_t srcSize) {
    if (src == nullptr || srcSize == 0) {
        return std::string();
    }
    std::size_t len = 0;
    while (len < srcSize && src[len] != '\0') {
        ++len;
    }
    return std::string(src, len);
}

TransitRecord makeTransitRecord(const std::string& vehicleId,
                                const std::string& corridorId,
                                double km,
                                double tonnes,
                                std::uint32_t timestamp) noexcept {
    TransitRecord rec;
    std::memset(&rec, 0, sizeof(rec));
    copyFixedString(rec.vehicleId, sizeof(rec.vehicleId), vehicleId);
    copyFixedString(rec.corridorId, sizeof(rec.corridorId), corridorId);
    rec.km = km;
    rec.tonnes = tonnes;
    rec.timestamp = timestamp;
    return rec;
}

AuditRecord makeAuditRecord(const std::string& manifestId,
                            std::uint32_t batchNo,
                            std::uint32_t supplyType,
                            std::uint32_t qty,
                            std::uint32_t triage) noexcept {
    AuditRecord rec;
    std::memset(&rec, 0, sizeof(rec));
    copyFixedString(rec.manifestId, sizeof(rec.manifestId), manifestId);
    rec.batchNo = batchNo;
    rec.supplyType = supplyType;
    rec.qty = qty;
    rec.triage = triage;
    return rec;
}

bool operator==(const TransitRecord& a, const TransitRecord& b) noexcept {
    return readFixedString(a.vehicleId, sizeof(a.vehicleId)) ==
               readFixedString(b.vehicleId, sizeof(b.vehicleId)) &&
           readFixedString(a.corridorId, sizeof(a.corridorId)) ==
               readFixedString(b.corridorId, sizeof(b.corridorId)) &&
           std::fabs(a.km - b.km) < 1e-9 && std::fabs(a.tonnes - b.tonnes) < 1e-9 &&
           a.timestamp == b.timestamp;
}

bool operator==(const AuditRecord& a, const AuditRecord& b) noexcept {
    return readFixedString(a.manifestId, sizeof(a.manifestId)) ==
               readFixedString(b.manifestId, sizeof(b.manifestId)) &&
           a.batchNo == b.batchNo && a.supplyType == b.supplyType && a.qty == b.qty &&
           a.triage == b.triage;
}

std::uint32_t fnv1a32Init() noexcept {
    return 2166136261u;
}

std::uint32_t fnv1a32Update(std::uint32_t hash, const void* data, std::size_t len) noexcept {
    const unsigned char* bytes = static_cast<const unsigned char*>(data);
    for (std::size_t i = 0; i < len; ++i) {
        hash ^= static_cast<std::uint32_t>(bytes[i]);
        hash *= 16777619u;
    }
    return hash;
}

std::uint32_t computeChecksum(const std::vector<TransitRecord>& records) noexcept {
    std::uint32_t hash = fnv1a32Init();
    for (std::size_t i = 0; i < records.size(); ++i) {
        const TransitRecord& r = records[i];
        hash = fnv1a32Update(hash, r.vehicleId, sizeof(r.vehicleId));
        hash = fnv1a32Update(hash, r.corridorId, sizeof(r.corridorId));
        hash = hashPrimitive(hash, r.km);
        hash = hashPrimitive(hash, r.tonnes);
        hash = hashPrimitive(hash, r.timestamp);
    }
    return hash;
}

std::uint32_t computeChecksum(const std::vector<AuditRecord>& records) noexcept {
    std::uint32_t hash = fnv1a32Init();
    for (std::size_t i = 0; i < records.size(); ++i) {
        const AuditRecord& r = records[i];
        hash = fnv1a32Update(hash, r.manifestId, sizeof(r.manifestId));
        hash = hashPrimitive(hash, r.batchNo);
        hash = hashPrimitive(hash, r.supplyType);
        hash = hashPrimitive(hash, r.qty);
        hash = hashPrimitive(hash, r.triage);
    }
    return hash;
}

void writeHeader(std::ostream& os, const FileHeader& header) {
    os.write(header.magic, sizeof(header.magic));
    writePrimitive(os, header.version);
    writePrimitive(os, header.count);
    writePrimitive(os, header.checksum);
}

void readHeader(std::istream& is, FileHeader& header) {
    is.read(header.magic, sizeof(header.magic));
    readPrimitive(is, header.version);
    readPrimitive(is, header.count);
    readPrimitive(is, header.checksum);
}

void writeRecord(std::ostream& os, const TransitRecord& record) {
    os.write(record.vehicleId, sizeof(record.vehicleId));
    os.write(record.corridorId, sizeof(record.corridorId));
    writePrimitive(os, record.km);
    writePrimitive(os, record.tonnes);
    writePrimitive(os, record.timestamp);
}

void readRecord(std::istream& is, TransitRecord& record) {
    std::memset(&record, 0, sizeof(record));
    is.read(record.vehicleId, sizeof(record.vehicleId));
    is.read(record.corridorId, sizeof(record.corridorId));
    readPrimitive(is, record.km);
    readPrimitive(is, record.tonnes);
    readPrimitive(is, record.timestamp);
}

void writeRecord(std::ostream& os, const AuditRecord& record) {
    os.write(record.manifestId, sizeof(record.manifestId));
    writePrimitive(os, record.batchNo);
    writePrimitive(os, record.supplyType);
    writePrimitive(os, record.qty);
    writePrimitive(os, record.triage);
}

void readRecord(std::istream& is, AuditRecord& record) {
    std::memset(&record, 0, sizeof(record));
    is.read(record.manifestId, sizeof(record.manifestId));
    readPrimitive(is, record.batchNo);
    readPrimitive(is, record.supplyType);
    readPrimitive(is, record.qty);
    readPrimitive(is, record.triage);
}

}  // namespace Persistence
}  // namespace ReliefOps
