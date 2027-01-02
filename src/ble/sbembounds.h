#pragma once

#include <cstddef>

namespace Sbem {

// True when the `length` bytes starting at `pos` lie inside a buffer of
// `size` bytes.
//
// **Written as a subtraction on purpose.** `pos + length > size` adds first,
// and the addition is done in the width of the operands: on the armv7hl
// build `size_t` is 32 bits, so a length the watch escapes to 0xFFFFFFF2
// added to an offset of 14 comes to 0, the comparison passes, and the
// caller goes on to read or assign four billion bytes. On a 64-bit build the
// same input is rejected, which is why this only ever showed up as a
// paper finding and never as a crash on the device it was developed on.
//
// Templated so that a test can run the 32-bit arithmetic with `uint32_t` on
// any machine, rather than needing a 32-bit toolchain to prove it.
template <typename T>
constexpr bool rangeFits(T pos, T length, T size)
{
    return pos <= size && length <= size - pos;
}

} // namespace Sbem
