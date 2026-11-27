#include "reliefops/persistence/AuditStore.hpp"

#include "reliefops/exceptions/ReliefExceptions.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace ReliefOps {
namespace Persistence {

namespace {

template <typename RecordT>
void saveRecordsAtomic(const std::string& path, const std::vector<RecordT>& records) {
    const std::string tmpPath = path + ".tmp";
    std::fstream out(tmpPath.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        throw Exceptions::PersistenceException(path, "Unable to open temporary file for writing");
    }

    FileHeader header;
    header.magic[0] = 'E';
    header.magic[1] = 'R';
    header.magic[2] = 'L';
    header.magic[3] = 'H';
    header.version = kBinaryFormatVersion;
    header.count = static_cast<std::uint32_t>(records.size());
    header.checksum = computeChecksum(records);

    writeHeader(out, header);
    for (std::size_t i = 0; i < records.size(); ++i) {
        writeRecord(out, records[i]);
    }
    out.flush();

    if (!out.good()) {
        out.close();
        std::remove(tmpPath.c_str());
        throw Exceptions::PersistenceException(path, "Stream error while writing or flushing");
    }

    out.close();
    if (out.fail()) {
        std::remove(tmpPath.c_str());
        throw Exceptions::PersistenceException(path, "Stream error while closing temporary file");
    }

    if (std::rename(tmpPath.c_str(), path.c_str()) != 0) {
        std::remove(tmpPath.c_str());
        throw Exceptions::PersistenceException(path, "Atomic rename from temp file failed");
    }
}

template <typename RecordT>
std::vector<RecordT> loadRecordsVerified(const std::string& path) {
    std::fstream in(path.c_str(), std::ios::in | std::ios::binary);
    if (!in.is_open()) {
        throw Exceptions::PersistenceException(path, "Unable to open binary archive for reading");
    }

    FileHeader header;
    std::memset(&header, 0, sizeof(header));
    readHeader(in, header);
    if (!in.good()) {
        throw Exceptions::PersistenceException(path, "Failed to read binary file header");
    }

    if (header.magic[0] != 'E' || header.magic[1] != 'R' || header.magic[2] != 'L' ||
        header.magic[3] != 'H') {
        throw Exceptions::PersistenceException(path, "Invalid magic header (expected ERLH)");
    }

    if (header.version != kBinaryFormatVersion) {
        throw Exceptions::PersistenceException(path, "Unsupported binary format version");
    }

    std::vector<RecordT> records;
    for (std::uint32_t i = 0; i < header.count; ++i) {
        RecordT rec;
        readRecord(in, rec);
        if (!in.good()) {
            throw Exceptions::PersistenceException(path, "Truncated or unreadable record payload");
        }
        records.push_back(rec);
    }

    if (in.peek() != std::char_traits<char>::eof()) {
        throw Exceptions::PersistenceException(path, "Unexpected trailing bytes after payload");
    }

    const std::uint32_t actualChecksum = computeChecksum(records);
    if (actualChecksum != header.checksum) {
        throw Exceptions::PersistenceException(path, "Checksum verification failed");
    }

    return records;
}

}  // namespace

AuditStore::AuditStore(std::string path) : path_(std::move(path)) {
    if (path_.empty()) {
        throw std::invalid_argument("AuditStore path must not be empty");
    }
}

const std::string& AuditStore::path() const noexcept {
    return path_;
}

void AuditStore::saveAtomic(const std::vector<AuditRecord>& records) const {
    saveRecordsAtomic(path_, records);
}

std::vector<AuditRecord> AuditStore::load() const {
    return loadRecordsVerified<AuditRecord>(path_);
}

TransitStore::TransitStore(std::string path) : path_(std::move(path)) {
    if (path_.empty()) {
        throw std::invalid_argument("TransitStore path must not be empty");
    }
}

const std::string& TransitStore::path() const noexcept {
    return path_;
}

void TransitStore::saveAtomic(const std::vector<TransitRecord>& records) const {
    saveRecordsAtomic(path_, records);
}

std::vector<TransitRecord> TransitStore::load() const {
    return loadRecordsVerified<TransitRecord>(path_);
}

}  // namespace Persistence
}  // namespace ReliefOps
