// The length checks in the SBEM parsers, with the watch as the adversary.
//
// A chunk's length can escape through 0xFF to a full 32-bit value that the
// watch chooses. `offset + length > size` is then evaluated in the width of
// the operands, and on the armv7hl build - the XA2 is one - that width is 32
// bits, so 14 + 0xFFFFFFF2 is 0 and the check lets a four-gigabyte chunk
// through. On a 64-bit host the same input is rejected, so the parsers are
// exercised here as they are and the arithmetic is exercised with uint32_t,
// which needs no 32-bit toolchain to be the same arithmetic.
//
// Fixture-free; built by CI with the SBEM sources and the heatshrink object.

#include "check.h"

#include "../src/ble/sbembounds.h"
#include "../src/ble/sbemcontainer.h"
#include "../src/ble/sbemtable.h"

#include <cstdint>
#include <vector>

namespace {

// A named check: a failing line says what was being claimed, which matters
// more here than which of four near-identical comparisons it was.
void check(bool ok, const char *what)
{
    if (ok) {
        ++Check::passes();
    } else {
        ++Check::failures();
        std::fprintf(stderr, "FAIL %s\n", what);
    }
}

void pushLe32(std::vector<uint8_t> &out, uint32_t v)
{
    for (int i = 0; i < 4; ++i)
        out.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
}

void testRangeFitsBoundaries()
{
    using Sbem::rangeFits;

    // The case the finding describes, in the width it goes wrong in.
    const uint32_t pos = 14;
    const uint32_t length = 0xFFFFFFF2u;
    check(static_cast<uint32_t>(pos + length) == 0,
          "the old expression really does wrap to zero in 32 bits");
    check(!rangeFits<uint32_t>(pos, length, 14),
          "a wrapping length is rejected in 32-bit arithmetic");
    check(!rangeFits<uint32_t>(pos, length, 0xFFFFFFFFu),
          "and against the largest possible buffer");

    check(rangeFits<uint32_t>(0, 0, 0), "an empty range in an empty buffer fits");
    check(rangeFits<uint32_t>(10, 0, 10), "an empty range at the end fits");
    check(!rangeFits<uint32_t>(10, 1, 10), "one byte past the end does not");
    check(rangeFits<uint32_t>(0, 10, 10), "the whole buffer fits");
    check(rangeFits<uint32_t>(4, 6, 10), "a range ending exactly at the end fits");
    check(!rangeFits<uint32_t>(4, 7, 10), "one byte longer does not");
    check(!rangeFits<uint32_t>(11, 0, 10), "an offset already past the end does not");

    check(!rangeFits<size_t>(14, static_cast<size_t>(0xFFFFFFF2u), 14),
          "and in the host's own size_t");
}

void testContainerRejectsWrappingLength()
{
    // SBEM0103, chunk id 1, length escaped to 0xFFFFFFF2. The header takes
    // the buffer to 14 bytes, so on a 32-bit build 14 + length is 0.
    std::vector<uint8_t> data = { 'S', 'B', 'E', 'M', '0', '1', '0', '3', 0x01, 0xFF };
    pushLe32(data, 0xFFFFFFF2u);
    check(data.size() == 14, "the crafted buffer is 14 bytes");
    const std::vector<Sbem::Chunk> chunks = Sbem::parseContainer(data);
    check(chunks.empty(), "a chunk whose length runs past the end is dropped");

    // Several chunks, the bad one last: the good ones before it are kept.
    std::vector<uint8_t> mixed = { 'S', 'B', 'E', 'M', '0', '1', '0', '3',
                                   0x07, 0x03, 0xAA, 0xBB, 0xCC };
    mixed.push_back(0x08);
    mixed.push_back(0xFF);
    pushLe32(mixed, 0xFFFFFFFEu);
    const std::vector<Sbem::Chunk> kept = Sbem::parseContainer(mixed);
    check(kept.size() == 1, "the chunk before the bad one survives");
    if (!kept.empty()) {
        check(kept[0].id == 7 && kept[0].value.size() == 3 && kept[0].value[2] == 0xCC,
              "and is intact");
    }
}

void testTableRejectsWrappingLength()
{
    // A /Descriptors payload: magic, chunk id 0, length escaped to a value
    // that wraps a 32-bit offset back inside the buffer.
    std::vector<uint8_t> payload = { 'S', 'B', 'E', 'M', '0', '1', '0', '3', 0x00, 0xFF };
    pushLe32(payload, 0xFFFFFFF2u);
    const SbemDescriptors::Table table = SbemDescriptors::Table::parse(payload);
    check(table.empty(), "a descriptor chunk longer than the payload yields no entries");

    const SbemDescriptors::Table notOne =
            SbemDescriptors::Table::parse(std::vector<uint8_t>{ 1, 2, 3 });
    check(notOne.empty(), "a payload that is not a container yields an empty table");
}

// A heatshrink stream (window 7, lookahead 5 - the parameters the decoder is
// built with) written bit by bit: one literal 'A', then `backrefs` copies of
// "offset 1, length 32", each of which turns 13 bits into 32 bytes.
std::vector<uint8_t> heatshrinkRepeat(size_t backrefs)
{
    std::vector<uint8_t> out;
    uint32_t acc = 0;
    int nbits = 0;
    auto put = [&](uint32_t value, int bits) {
        for (int i = bits - 1; i >= 0; --i) {
            acc = (acc << 1) | ((value >> i) & 1u);
            if (++nbits == 8) {
                out.push_back(static_cast<uint8_t>(acc));
                acc = 0;
                nbits = 0;
            }
        }
    };
    put(1, 1);
    put('A', 8);
    for (size_t i = 0; i < backrefs; ++i) {
        put(0, 1);   // back-reference
        put(0, 7);   // offset 1
        put(31, 5);  // length 32
    }
    if (nbits)
        put(0, 8 - nbits);
    return out;
}

void testDecompressionBombIsRefused()
{
    // Sanity first: the generator and the decoder agree on the format.
    const std::vector<uint8_t> small = Sbem::heatshrinkDecompress(heatshrinkRepeat(2));
    check(small.size() >= 65 && small[0] == 'A' && small[64] == 'A',
          "a small repeat stream decodes to the bytes it describes");

    // 2.2 million copies expand 3.4 MB into 70 MB, past the 64 MiB limit.
    const std::vector<uint8_t> bomb = heatshrinkRepeat(2200000);
    check(bomb.size() < 4 * 1024 * 1024, "the bomb itself is a few megabytes");
    const std::vector<uint8_t> inflated = Sbem::heatshrinkDecompress(bomb);
    check(inflated.empty(), "a stream that expands past the limit decodes to nothing");
}

} // namespace

int main()
{
    testRangeFitsBoundaries();
    testContainerRejectsWrappingLength();
    testTableRejectsWrappingLength();
    testDecompressionBombIsRefused();
    return checkSummary("sbembounds");
}
