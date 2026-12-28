#include "mdswirecodec.h"

#include <array>
#include <stdexcept>
#include <string>

namespace Mds {

namespace {

constexpr uint8_t kFrameDelimiter = 0x7E;
constexpr uint8_t kEscape = 0x7D;
constexpr uint8_t kEscapedDelimiter = 0x5E; // 0x7D 0x5E -> literal 0x7E
constexpr uint8_t kEscapedEscape = 0x5D;    // 0x7D 0x5D -> literal 0x7D
constexpr uint8_t kSync = 0xA5;
constexpr uint8_t kTypeGetRequest = 0x0A;
constexpr uint8_t kTypeStreamStartTrigger = 0x10;
constexpr uint8_t kTypeStreamStopTrigger = 0x11;
constexpr uint8_t kTypeRelease = 0x0B;
constexpr uint8_t kTypeHandleFetch = 0x0D;
// PUT via a handle. The captured app uses it to write settings onto the
// watch - the cloud URL and session key it needs for its own WiFi
// downloads, plugin ids, the timezone - and to delete a rendered file.
constexpr uint8_t kTypePut = 0x0E;
constexpr uint8_t kGetVerb = 0x01;

std::array<uint32_t, 256> makeCrcTable()
{
    std::array<uint32_t, 256> table{};
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i;
        for (int k = 0; k < 8; ++k)
            c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        table[i] = c;
    }
    return table;
}

void appendEscaped(std::vector<uint8_t> *out, uint8_t byte)
{
    if (byte == kFrameDelimiter) {
        out->push_back(kEscape);
        out->push_back(kEscapedDelimiter);
    } else if (byte == kEscape) {
        out->push_back(kEscape);
        out->push_back(kEscapedEscape);
    } else {
        out->push_back(byte);
    }
}

// Shared by every encoder: SYNC TYPE LEN_LO LEN_HI REQID_LO REQID_HI BODY
// CRC32_LE, SLIP-escaped and delimited.
std::vector<uint8_t> encodeFrame(uint8_t type, uint16_t requestId, const std::vector<uint8_t> &body)
{
    std::vector<uint8_t> inner;
    const uint16_t bodyLen = static_cast<uint16_t>(body.size());
    inner.push_back(kSync);
    inner.push_back(type);
    inner.push_back(static_cast<uint8_t>(bodyLen & 0xFF));
    inner.push_back(static_cast<uint8_t>((bodyLen >> 8) & 0xFF));
    inner.push_back(static_cast<uint8_t>(requestId & 0xFF));
    inner.push_back(static_cast<uint8_t>((requestId >> 8) & 0xFF));
    inner.insert(inner.end(), body.begin(), body.end());

    const uint32_t crc = Mds::crc32(inner.data(), inner.size());
    inner.push_back(static_cast<uint8_t>(crc & 0xFF));
    inner.push_back(static_cast<uint8_t>((crc >> 8) & 0xFF));
    inner.push_back(static_cast<uint8_t>((crc >> 16) & 0xFF));
    inner.push_back(static_cast<uint8_t>((crc >> 24) & 0xFF));

    std::vector<uint8_t> framed;
    framed.reserve(inner.size() + 2);
    framed.push_back(kFrameDelimiter);
    for (uint8_t b : inner)
        appendEscaped(&framed, b);
    framed.push_back(kFrameDelimiter);
    return framed;
}

} // namespace

uint32_t crc32(const uint8_t *data, size_t length)
{
    static const std::array<uint32_t, 256> table = makeCrcTable();
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < length; ++i)
        crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

std::vector<uint8_t> encodeGetRequest(uint16_t requestId, const std::string &path)
{
    return encodeRegisterRequest(requestId, path, kGetVerb, 0x00);
}

std::vector<uint8_t> encodeRegisterRequest(uint16_t requestId, const std::string &path,
                                            uint8_t verb, uint8_t session)
{
    // BODY = verb(1), 0x80, session(1), pathLen(1), path.
    //
    // The middle two bytes were read as a constant 0x80 0x00 for as long as
    // every registration this client made was a read. The captured install
    // registers /Dev/FileSystem/Stream, /Plugin/InstallAid and
    // /Plugin/Install with 0x03 0x80 0x01 instead, and zappctl's first frame
    // does the same - so the first byte is a verb and the third is not a
    // constant.
    std::vector<uint8_t> body;
    body.reserve(4 + path.size());
    body.push_back(verb);
    body.push_back(0x80);
    body.push_back(session);
    body.push_back(static_cast<uint8_t>(path.size()));
    body.insert(body.end(), path.begin(), path.end());
    return encodeFrame(kTypeGetRequest, requestId, body);
}

namespace {

// Start and stop differ only in the message type - the body (the resource
// handle the ack named, the fixed 0x01 0x80 0x00, and a trailing zero) is
// byte-for-byte identical in the capture.
std::vector<uint8_t> streamTriggerBody(const std::vector<uint8_t> &ackBody, const char *what)
{
    if (ackBody.size() < 6)
        throw std::invalid_argument(std::string(what) + ": ackBody shorter than 6 bytes");
    std::vector<uint8_t> body(ackBody.begin(), ackBody.begin() + 6);
    body.push_back(0x00);
    return body;
}

} // namespace

std::vector<uint8_t> encodeStreamStartTrigger(uint16_t requestId, const std::vector<uint8_t> &ackBody)
{
    return encodeFrame(kTypeStreamStartTrigger, requestId,
                        streamTriggerBody(ackBody, "encodeStreamStartTrigger"));
}

std::vector<uint8_t> encodeStreamStopTrigger(uint16_t requestId, const std::vector<uint8_t> &ackBody)
{
    return encodeFrame(kTypeStreamStopTrigger, requestId,
                        streamTriggerBody(ackBody, "encodeStreamStopTrigger"));
}

std::vector<uint8_t> encodeReleaseHandle(uint16_t requestId, const std::vector<uint8_t> &ackBody)
{
    if (ackBody.size() < 6)
        throw std::invalid_argument("encodeReleaseHandle: ackBody shorter than 6 bytes");
    return encodeFrame(kTypeRelease, requestId,
                        std::vector<uint8_t>(ackBody.begin(), ackBody.begin() + 6));
}

std::vector<uint8_t> encodeEntriesFetchTrigger(uint16_t requestId, const std::vector<uint8_t> &ackBody)
{
    if (ackBody.size() < 3)
        throw std::invalid_argument("encodeEntriesFetchTrigger: ackBody shorter than 3 bytes");
    std::vector<uint8_t> body;
    body.reserve(7);
    body.push_back(0xF0);
    body.push_back(ackBody[1]);
    body.push_back(ackBody[2]);
    body.push_back(0x01);
    body.push_back(0x80);
    body.push_back(0x00);
    body.push_back(0x00);
    return encodeFrame(kTypeHandleFetch, requestId, body);
}

namespace {

// Fetch and PUT share one body layout - [ackBody(6)][count][type16][bytes]...
// - and differ only in the frame type. Confirmed against captured frames of
// both kinds.
std::vector<uint8_t> parameterisedBody(const std::vector<uint8_t> &ackBody,
                                        const std::vector<FetchParameter> &parameters,
                                        const char *who)
{
    if (ackBody.size() < 6)
        throw std::invalid_argument(std::string(who) + ": ackBody shorter than 6 bytes");
    if (parameters.size() > 255)
        throw std::invalid_argument(std::string(who) + ": too many parameters");

    std::vector<uint8_t> body(ackBody.begin(), ackBody.begin() + 6);
    body.push_back(static_cast<uint8_t>(parameters.size()));
    for (const FetchParameter &p : parameters) {
        body.push_back(static_cast<uint8_t>(p.typeCode & 0xFF));
        body.push_back(static_cast<uint8_t>((p.typeCode >> 8) & 0xFF));
        body.insert(body.end(), p.bytes.begin(), p.bytes.end());
    }
    return body;
}

} // namespace

std::vector<uint8_t> encodeParameterisedFetch(uint16_t requestId,
                                                const std::vector<uint8_t> &ackBody,
                                                const std::vector<FetchParameter> &parameters)
{
    return encodeFrame(kTypeHandleFetch, requestId,
                        parameterisedBody(ackBody, parameters, "encodeParameterisedFetch"));
}

std::vector<uint8_t> encodePut(uint16_t requestId, const std::vector<uint8_t> &ackBody,
                                const std::vector<FetchParameter> &parameters)
{
    return encodeFrame(kTypePut, requestId,
                        parameterisedBody(ackBody, parameters, "encodePut"));
}

std::vector<uint8_t> encodePutString(uint16_t requestId, const std::vector<uint8_t> &ackBody,
                                      const std::string &value)
{
    std::vector<uint8_t> bytes(value.begin(), value.end());
    bytes.push_back(0x00);
    return encodePut(requestId, ackBody, { { kParamString, bytes } });
}

std::vector<uint8_t> encodeEphemerisChunk(uint16_t requestId,
                                            const std::vector<uint8_t> &ackBody,
                                            uint32_t totalBytes, uint32_t bytesThroughThisChunk,
                                            const uint8_t *data, size_t length)
{
    if (length > 0xFFFF)
        throw std::invalid_argument("encodeEphemerisChunk: chunk longer than a 16-bit length");

    std::vector<uint8_t> payload;
    payload.reserve(9 + length);
    payload.push_back(0x02);
    for (int i = 0; i < 3; ++i)
        payload.push_back(static_cast<uint8_t>((totalBytes >> (8 * i)) & 0xFF));
    for (int i = 0; i < 3; ++i)
        payload.push_back(static_cast<uint8_t>((bytesThroughThisChunk >> (8 * i)) & 0xFF));
    payload.push_back(static_cast<uint8_t>(length & 0xFF));
    payload.push_back(static_cast<uint8_t>((length >> 8) & 0xFF));
    payload.insert(payload.end(), data, data + length);

    return encodePut(requestId, ackBody, { { kParamBytes, payload } });
}

std::vector<uint8_t> encodeTimelineFileFetch(uint16_t requestId,
                                               const std::vector<uint8_t> &ackBody,
                                               int64_t newerThanMs,
                                               const std::string &filename)
{
    std::vector<uint8_t> timestamp(8);
    for (int i = 0; i < 8; ++i)
        timestamp[i] = static_cast<uint8_t>((static_cast<uint64_t>(newerThanMs) >> (8 * i)) & 0xFF);

    std::vector<uint8_t> name(filename.begin(), filename.end());
    name.push_back(0x00);

    return encodeParameterisedFetch(requestId, ackBody,
                                     { { kParamInt64, timestamp },
                                       { kParamString, name } });
}

std::vector<uint8_t> encodeFileReadRequest(uint16_t requestId,
                                             const std::vector<uint8_t> &ackBody,
                                             const std::string &filename,
                                             uint32_t offset)
{
    std::vector<uint8_t> name(filename.begin(), filename.end());
    name.push_back(0x00);

    std::vector<uint8_t> off(4);
    for (int i = 0; i < 4; ++i)
        off[i] = static_cast<uint8_t>((offset >> (8 * i)) & 0xFF);

    return encodeParameterisedFetch(requestId, ackBody,
                                     { { kParamString, name },
                                       { kParamInt32, off } });
}

std::vector<std::vector<uint8_t>> fileDeleteSetupWalk(const std::vector<uint8_t> &deleteAck,
                                                       const std::vector<uint8_t> &hashAck)
{
    if (deleteAck.size() < 6 || hashAck.size() < 6)
        throw std::invalid_argument("fileDeleteSetupWalk: an ack shorter than 6 bytes");

    const uint8_t idLow = deleteAck[2];
    const uint8_t idHigh = deleteAck[1];
    const std::vector<uint8_t> session(deleteAck.begin() + 3, deleteAck.begin() + 6);
    auto meta = [&session](uint8_t low, uint8_t high) {
        std::vector<uint8_t> h { 0xF0, low, high };
        h.insert(h.end(), session.begin(), session.end());
        return h;
    };
    auto frame = [](std::vector<uint8_t> handle, const std::vector<uint8_t> &tail) {
        handle.insert(handle.end(), tail.begin(), tail.end());
        return handle;
    };

    std::vector<std::vector<uint8_t>> bodies;
    bodies.push_back(frame(std::vector<uint8_t>(hashAck.begin(), hashAck.begin() + 6), { 0x00 }));
    bodies.push_back(frame(meta(0x00, 0x03), { 0x01, 0x05, 0x00, idLow, idHigh }));
    bodies.push_back(frame(meta(0x00, 0x04),
                            { 0x02, 0x05, 0x00, idLow, idHigh, 0x03, 0x00, 0x01 }));
    bodies.push_back(frame(meta(0x00, 0x07), { 0x02, 0x05, 0x00, 0x7B, 0x01, 0x03, 0x00, 0x00 }));
    for (uint8_t child = 0; child < 2; ++child) {
        bodies.push_back(frame(meta(0x00, 0x05),
                                { 0x03, 0x05, 0x00, idLow, idHigh,
                                  0x03, 0x00, 0x01, 0x03, 0x00, child }));
    }
    bodies.push_back(frame(meta(0x00, 0x0C), { 0x01, 0x05, 0x00, 0xAA, 0x42 }));
    bodies.push_back(frame(meta(0x00, 0x0B), { 0x01, 0x05, 0x00, 0x0C, 0x00 }));
    return bodies;
}

std::vector<uint8_t> encodeDirectoryList(uint16_t requestId,
                                          const std::vector<uint8_t> &ackBody,
                                          const std::string &path)
{
    std::vector<uint8_t> name(path.begin(), path.end());
    name.push_back(0x00);
    return encodeParameterisedFetch(requestId, ackBody,
                                     { { kParamString, name },
                                       { 0x0003, { 0x00 } } });
}

std::vector<uint8_t> encodeHandleFetch(uint16_t requestId, const std::vector<uint8_t> &body)
{
    return encodeFrame(kTypeHandleFetch, requestId, body);
}

std::vector<std::vector<uint8_t>> streamSetupWalk(const std::vector<uint8_t> &streamAck,
                                                   const std::vector<uint8_t> &hashAck)
{
    if (streamAck.size() < 6 || hashAck.size() < 6)
        throw std::invalid_argument("streamSetupWalk: an ack shorter than 6 bytes");

    // The resource id lives in the handle's second and third bytes - a handle
    // is f0 <id:2> <session:3> - and the walk's 0x0005 parameter carries the
    // same id with the bytes the other way round. The handle holds 23 0a and
    // the captured parameter holds 0a 23, so the handle is big-endian there
    // and the parameter little-endian. Getting this backwards was the first
    // thing the byte-for-byte check against the capture caught.
    const uint8_t idLow = streamAck[2];
    const uint8_t idHigh = streamAck[1];
    const std::vector<uint8_t> session(streamAck.begin() + 3, streamAck.begin() + 6);

    // A metadata endpoint's handle: f0 <id:2> <the same session>.
    auto meta = [&session](uint8_t low, uint8_t high) {
        std::vector<uint8_t> h { 0xF0, low, high };
        h.insert(h.end(), session.begin(), session.end());
        return h;
    };
    auto frame = [](std::vector<uint8_t> handle, const std::vector<uint8_t> &tail) {
        handle.insert(handle.end(), tail.begin(), tail.end());
        return handle;
    };

    std::vector<std::vector<uint8_t>> bodies;
    // /Meta/Hash, read with no parameters.
    bodies.push_back(frame(std::vector<uint8_t>(hashAck.begin(), hashAck.begin() + 6), { 0x00 }));
    // The stream resource, then the stream resource's element 1.
    bodies.push_back(frame(meta(0x00, 0x03), { 0x01, 0x05, 0x00, idLow, idHigh }));
    bodies.push_back(frame(meta(0x00, 0x04),
                            { 0x02, 0x05, 0x00, idLow, idHigh, 0x03, 0x00, 0x01 }));
    // 0x0182, twice, element 0 then element 1.
    bodies.push_back(frame(meta(0x00, 0x07), { 0x02, 0x05, 0x00, 0x82, 0x01, 0x03, 0x00, 0x00 }));
    bodies.push_back(frame(meta(0x00, 0x07), { 0x02, 0x05, 0x00, 0x82, 0x01, 0x03, 0x00, 0x01 }));
    // The stream's six children.
    for (uint8_t child = 0; child < 6; ++child) {
        bodies.push_back(frame(meta(0x00, 0x05),
                                { 0x03, 0x05, 0x00, idLow, idHigh,
                                  0x03, 0x00, 0x01, 0x03, 0x00, child }));
    }
    // The two fields the replies name, FileName and Data.
    bodies.push_back(frame(meta(0x00, 0x0C), { 0x01, 0x05, 0x00, 0xAA, 0x42 }));
    bodies.push_back(frame(meta(0x00, 0x0C), { 0x01, 0x05, 0x00, 0xB7, 0xA2 }));
    // The parameter types the write uses: 0x000c string, 0x000d byte array.
    bodies.push_back(frame(meta(0x00, 0x0B), { 0x01, 0x05, 0x00, 0x0C, 0x00 }));
    bodies.push_back(frame(meta(0x00, 0x0B), { 0x01, 0x05, 0x00, 0x0D, 0x00 }));
    bodies.push_back(frame(meta(0x00, 0x0C), { 0x01, 0x05, 0x00, 0x44, 0x14 }));
    return bodies;
}

std::vector<uint8_t> encodePagedReadRequest(uint16_t requestId, const std::vector<uint8_t> &ackBody,
                                              uint32_t offset, uint16_t parameterType)
{
    if (ackBody.size() < 6)
        throw std::invalid_argument("encodePagedReadRequest: ackBody shorter than 6 bytes");
    std::vector<uint8_t> body(ackBody.begin(), ackBody.begin() + 6);
    body.push_back(0x01);
    body.push_back(static_cast<uint8_t>(parameterType & 0xFF));
    body.push_back(static_cast<uint8_t>((parameterType >> 8) & 0xFF));
    body.push_back(static_cast<uint8_t>(offset & 0xFF));
    body.push_back(static_cast<uint8_t>((offset >> 8) & 0xFF));
    body.push_back(static_cast<uint8_t>((offset >> 16) & 0xFF));
    body.push_back(static_cast<uint8_t>((offset >> 24) & 0xFF));
    return encodeFrame(kTypeHandleFetch, requestId, body);
}

std::vector<uint8_t> literalSessionHandshakeRequest()
{
    // Captured verbatim (Suunto Race, official Android app, frame 3138 of
    // the 2026-09-21 HCI snoop log) - the very first write on the
    // connection, before any GET. Already fully SLIP-framed with a valid
    // CRC (verified: TYPE=0x12, reqId=0, 32-byte body) - send as-is.
    static const uint8_t kBytes[] = {
        0x7e, 0xa5, 0x12, 0x20, 0x00, 0x00, 0x00, 0x09, 0x09, 0x20, 0x16,
        0x45, 0x56, 0x41, 0x10, 0x04, 0x41, 0x10, 0x10, 0x00, 0x00, 0x00,
        0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x42, 0x04, 0xa8, 0x67, 0x7e,
    };
    return std::vector<uint8_t>(std::begin(kBytes), std::end(kBytes));
}

bool Decoder::tryParse(Frame *out) const
{
    // m_buffer holds the already-unescaped bytes between the delimiters:
    // SYNC TYPE LEN_LO LEN_HI REQID_LO REQID_HI BODY... CRC32(4)
    constexpr size_t kHeaderSize = 6;
    constexpr size_t kCrcSize = 4;
    if (m_buffer.size() < kHeaderSize + kCrcSize)
        return false;
    if (m_buffer[0] != kSync)
        return false;

    const uint16_t length = m_buffer[2] | (static_cast<uint16_t>(m_buffer[3]) << 8);
    if (m_buffer.size() != kHeaderSize + length + kCrcSize)
        return false;

    const size_t crcOffset = kHeaderSize + length;
    const uint32_t computed = Mds::crc32(m_buffer.data(), crcOffset);
    const uint32_t received = m_buffer[crcOffset]
            | (static_cast<uint32_t>(m_buffer[crcOffset + 1]) << 8)
            | (static_cast<uint32_t>(m_buffer[crcOffset + 2]) << 16)
            | (static_cast<uint32_t>(m_buffer[crcOffset + 3]) << 24);
    if (computed != received)
        return false;

    out->type = m_buffer[1];
    out->requestId = m_buffer[4] | (static_cast<uint16_t>(m_buffer[5]) << 8);
    out->body.assign(m_buffer.begin() + kHeaderSize, m_buffer.begin() + crcOffset);
    return true;
}

std::vector<Frame> Decoder::feed(const uint8_t *data, size_t length)
{
    std::vector<Frame> frames;

    for (size_t i = 0; i < length; ++i) {
        const uint8_t b = data[i];

        if (b == kFrameDelimiter && !m_escapeNext) {
            if (m_inFrame && !m_buffer.empty()) {
                Frame frame;
                if (tryParse(&frame))
                    frames.push_back(std::move(frame));
                // Whether or not it parsed, a delimiter always ends the
                // current frame - a corrupt/undecodable one is just dropped.
            }
            m_buffer.clear();
            m_inFrame = true; // this delimiter also opens the next frame
            m_escapeNext = false;
            continue;
        }

        if (!m_inFrame)
            continue; // stray byte outside any frame - ignore

        if (m_escapeNext) {
            if (b == kEscapedDelimiter)
                m_buffer.push_back(kFrameDelimiter);
            else if (b == kEscapedEscape)
                m_buffer.push_back(kEscape);
            else
                m_buffer.push_back(b); // malformed escape - keep raw byte rather than drop silently
            m_escapeNext = false;
            continue;
        }

        if (b == kEscape) {
            m_escapeNext = true;
            continue;
        }

        m_buffer.push_back(b);
    }

    return frames;
}

// --- /Settings/General/TimeZoneInfo ------------------------------------------

namespace {

constexpr size_t kClockFixed = 32;
// The length is one byte on the wire and is the struct plus three.
constexpr size_t kClockMaxStruct = 124;

void putLe16(std::vector<uint8_t> &out, uint32_t v)
{
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
}

void putLe32(std::vector<uint8_t> &out, uint32_t v)
{
    for (int i = 0; i < 4; ++i)
        out.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
}

uint32_t le32At(const uint8_t *d, size_t at)
{
    return static_cast<uint32_t>(d[at]) | (static_cast<uint32_t>(d[at + 1]) << 8)
            | (static_cast<uint32_t>(d[at + 2]) << 16) | (static_cast<uint32_t>(d[at + 3]) << 24);
}

uint16_t le16At(const uint8_t *d, size_t at)
{
    return static_cast<uint16_t>(d[at] | (d[at + 1] << 8));
}

} // namespace

std::vector<uint8_t> encodeClockStruct(const WatchClock &clock)
{
    for (const std::string *text : { &clock.tzName, &clock.tzShort, &clock.locationName }) {
        if (text->find('\0') != std::string::npos)
            throw std::invalid_argument("encodeClockStruct: a string with a NUL in it");
    }
    const size_t count = clock.dstChangeTimes.size();
    const size_t nameAt = kClockFixed + 4 * count;
    const size_t shortAt = nameAt + clock.tzName.size() + 1;
    const size_t locationAt = shortAt + clock.tzShort.size() + 1;
    const size_t total = locationAt + clock.locationName.size() + 1;
    if (total > kClockMaxStruct)
        throw std::invalid_argument("encodeClockStruct: more than the length byte can carry");

    std::vector<uint8_t> out;
    out.reserve(total);
    putLe32(out, clock.utcTime);
    putLe16(out, static_cast<uint16_t>(clock.utcOffsetMinutes));
    putLe16(out, static_cast<uint16_t>(clock.dstOffsetMinutes));
    out.push_back(clock.dstActive ? 1 : 0);
    out.insert(out.end(), { 0, 0, 0 });
    putLe16(out, static_cast<uint16_t>(count));
    out.insert(out.end(), { 0, 0 });
    putLe32(out, static_cast<uint32_t>(kClockFixed));
    putLe32(out, static_cast<uint32_t>(nameAt));
    putLe32(out, static_cast<uint32_t>(shortAt));
    putLe32(out, static_cast<uint32_t>(locationAt));
    for (uint32_t t : clock.dstChangeTimes)
        putLe32(out, t);
    for (const std::string *text : { &clock.tzName, &clock.tzShort, &clock.locationName }) {
        out.insert(out.end(), text->begin(), text->end());
        out.push_back(0);
    }
    return out;
}

bool decodeClockStruct(const uint8_t *data, size_t size, WatchClock *out)
{
    if (size < kClockFixed)
        return false;
    const size_t count = le16At(data, 12);
    const size_t nameAt = kClockFixed + 4 * count;
    if (le32At(data, 16) != kClockFixed || le32At(data, 20) != nameAt || nameAt >= size)
        return false;

    WatchClock clock;
    size_t at = nameAt;
    std::string *fields[3] = { &clock.tzName, &clock.tzShort, &clock.locationName };
    for (int field = 0; field < 3; ++field) {
        if (le32At(data, 20 + 4 * static_cast<size_t>(field)) != at)
            return false;
        size_t end = at;
        while (end < size && data[end] != 0)
            ++end;
        if (end == size)
            return false;
        fields[field]->assign(reinterpret_cast<const char *>(data + at), end - at);
        at = end + 1;
    }
    if (at != size)
        return false;

    clock.utcTime = le32At(data, 0);
    clock.utcOffsetMinutes = static_cast<int16_t>(le16At(data, 4));
    clock.dstOffsetMinutes = static_cast<int16_t>(le16At(data, 6));
    clock.dstActive = data[8] != 0;
    for (size_t i = 0; i < count; ++i)
        clock.dstChangeTimes.push_back(le32At(data, kClockFixed + 4 * i));
    *out = clock;
    return true;
}

std::vector<uint8_t> encodeClockPut(uint16_t requestId, const std::vector<uint8_t> &ackBody,
                                     const WatchClock &clock)
{
    const std::vector<uint8_t> value = encodeClockStruct(clock);
    std::vector<uint8_t> bytes;
    bytes.reserve(value.size() + 5);
    bytes.push_back(static_cast<uint8_t>(value.size() + 3));
    bytes.insert(bytes.end(), { 0x14, 0x34, 0x00, 0x00 });
    bytes.insert(bytes.end(), value.begin(), value.end());
    return encodePut(requestId, ackBody, { { kParamClock, bytes } });
}

bool decodeClockValue(const std::vector<uint8_t> &fetchBody, WatchClock *out)
{
    // handle(6) + status(2), then type(2) len(1) pad(1) pad(2) struct.
    if (fetchBody.size() < 8 + 6)
        return false;
    const uint8_t *v = fetchBody.data() + 8;
    const size_t size = fetchBody.size() - 8;
    if (le16At(v, 0) != kParamClock || v[2] != size - 4)
        return false;
    return decodeClockStruct(v + 6, size - 6, out);
}

} // namespace Mds
