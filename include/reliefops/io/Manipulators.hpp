#ifndef RELIEFOPS_IO_MANIPULATORS_HPP
#define RELIEFOPS_IO_MANIPULATORS_HPP

#include <iosfwd>

namespace ReliefOps {
namespace IO {

// [Unit IV] User-defined parameterless and parameterised stream manipulators

/// Prints a horizontal separator rule matching the tabular manifest width.
std::ostream& rule(std::ostream& os);

/// Prints the formatted column header and divider rule for manifest tables.
std::ostream& manifestHeader(std::ostream& os);

/// Wrapper struct returned by the parameterised col(width) manipulator.
struct ColWidth {
    int width;
};

/// Parameterised manipulator setting left-aligned field width for tabular output.
ColWidth col(int width) noexcept;

/// Applies ColWidth alignment and width to an output stream.
std::ostream& operator<<(std::ostream& os, const ColWidth& cw);

}  // namespace IO
}  // namespace ReliefOps

#endif  // RELIEFOPS_IO_MANIPULATORS_HPP
