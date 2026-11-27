#include "reliefops/io/Manipulators.hpp"

#include <iomanip>
#include <ostream>

namespace ReliefOps {
namespace IO {

std::ostream& rule(std::ostream& os) {
    os << "+--------------+-------+-----------------+--------+------------+----------+\n";
    return os;
}

std::ostream& manifestHeader(std::ostream& os) {
    os << rule;
    os << "| " << col(12) << "MANIFEST_ID"
       << " | " << col(5) << "BATCH"
       << " | " << col(15) << "SUPPLY_TYPE"
       << " | " << col(6) << "QTY"
       << " | " << col(10) << "MASS(KG)"
       << " | " << col(8) << "TRIAGE"
       << " |\n";
    os << rule;
    return os;
}

ColWidth col(int width) noexcept {
    ColWidth cw;
    cw.width = width;
    return cw;
}

std::ostream& operator<<(std::ostream& os, const ColWidth& cw) {
    os << std::left << std::setw(cw.width);
    return os;
}

}  // namespace IO
}  // namespace ReliefOps
