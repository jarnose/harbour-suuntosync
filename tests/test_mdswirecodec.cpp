// Standalone, Qt-free test harness for MdsWireCodec, run with plain g++
// (see the build command at the bottom of this comment) since this
// environment has no Sailfish/Qt toolchain. Not yet wired into CMakeLists -
// that's a follow-up once the codec has proven itself against more captured
// traffic (see ~/.claude/plans/agile-hopping-harp.md, Phase 6).
//
// Every expected byte string below is copied verbatim from a real Bluetooth
// HCI snoop log capture (Suunto Race, official Android app, 2026-09-21) -
// see wb_traffic.tsv in that session's scratchpad for the full decoded
// trace this was extracted from.
//
//   g++ -std=c++17 -I../src/ble ../src/ble/mdswirecodec.cpp test_mdswirecodec.cpp -o /tmp/test_mdswirecodec && /tmp/test_mdswirecodec

#include "../src/ble/mdswirecodec.h"

#include <cstdio>
#include <stdexcept>
#include <cstdlib>
#include <string>

namespace {

int g_failures = 0;

std::vector<uint8_t> fromHex(const std::string &hex)
{
    std::vector<uint8_t> out;
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i + 1 < hex.size(); i += 2)
        out.push_back(static_cast<uint8_t>(std::stoul(hex.substr(i, 2), nullptr, 16)));
    return out;
}

std::string toHex(const std::vector<uint8_t> &bytes)
{
    static const char *digits = "0123456789abcdef";
    std::string out;
    out.reserve(bytes.size() * 2);
    for (uint8_t b : bytes) {
        out.push_back(digits[b >> 4]);
        out.push_back(digits[b & 0xF]);
    }
    return out;
}

void expectEq(const std::string &name, const std::string &actual, const std::string &expected)
{
    if (actual == expected) {
        std::printf("PASS %s\n", name.c_str());
    } else {
        std::printf("FAIL %s\n  expected: %s\n  actual:   %s\n", name.c_str(),
                     expected.c_str(), actual.c_str());
        ++g_failures;
    }
}

void expectEqU(const std::string &name, unsigned actual, unsigned expected)
{
    if (actual == expected) {
        std::printf("PASS %s\n", name.c_str());
    } else {
        std::printf("FAIL %s: expected %u, got %u\n", name.c_str(), expected, actual);
        ++g_failures;
    }
}

// --- captured request round-trips (phone -> watch, Write Without Response, handle 0x0012) ---

void testEncodeLogbookEntries()
{
    // frame 6644, t=382.007s: GET /Logbook/Entries, requestId 0x04AF
    const auto encoded = Mds::encodeGetRequest(0x04AF, "/Logbook/Entries");
    expectEq("encodeGetRequest(/Logbook/Entries)", toHex(encoded),
              "7ea50a1400af04018000102f4c6f67626f6f6b2f456e7472696573eecbb1ed7e");
}

void testEncodeSystemMode()
{
    // frame 3154, t=330.787s: GET /System/Mode, requestId 0x0192
    const auto encoded = Mds::encodeGetRequest(0x0192, "/System/Mode");
    expectEq("encodeGetRequest(/System/Mode)", toHex(encoded),
              "7ea50a10009201018000" "0c2f53797374656d2f4d6f6465943595257e");
}

void testEncodeLogbookByIdData()
{
    // frame 7826, t=389.894s: GET /Logbook/byId/1785740504/Data, requestId 0x052A
    const auto encoded = Mds::encodeGetRequest(0x052A, "/Logbook/byId/1785740504/Data");
    expectEq("encodeGetRequest(/Logbook/byId/.../Data)", toHex(encoded),
              "7ea50a21002a050180001d2f4c6f67626f6f6b2f627949642f313738353734303530342f44617461996658537e");
}

void testLiteralHandshakeRequest()
{
    // frame 3138, t=330.608s: the very first write on the connection,
    // before any GET - TYPE=0x12, reqId=0. See mdswirecodec.h's comment on
    // literalSessionHandshakeRequest() for why this is a verbatim byte
    // replay rather than a from-scratch encoding.
    const auto handshake = Mds::literalSessionHandshakeRequest();
    expectEq("literalSessionHandshakeRequest()", toHex(handshake),
              "7ea5122000000009092016455641100441101000000004010200000000000300000000000000004204a8677e");
}

void testEncodeStreamStartTrigger()
{
    // frame 7868, t=390.492s: the TYPE=0x10 trigger that starts the bulk
    // /Logbook/byId/1785740504/Data stream, requestId 0x0535, built from
    // the TYPE=0x02 ack at frame 7828 (requestId 0x052A - a *different*
    // requestId than the trigger itself, since the trigger is its own new
    // request; only its ack's *body* feeds into this). See
    // mdswirecodec.h's doc comment on encodeStreamStartTrigger() for what
    // this does and doesn't confirm about the wider fetch sequence.
    const auto ackBody = fromHex("00240e018000c800");
    const auto encoded = Mds::encodeStreamStartTrigger(0x0535, ackBody);
    expectEq("encodeStreamStartTrigger(...)", toHex(encoded),
              "7ea5100700350500240e01800000516dae727e");
}

void testEncodeStreamStopTrigger()
{
    // frame 10767, t=409.638s: the TYPE=0x11 "stop the stream" the official
    // app sends once the bulk /Data transfer has finished, requestId
    // 0x054E - built from the very same ack (frame 9407, requestId 0x054B,
    // body "00240e018000c800") its TYPE=0x10 start trigger was built from,
    // and byte-identical to it apart from the message type. Skipping this
    // is what made every /Data fetch after the first on one connection time
    // out in silence - see mdswirecodec.h's doc comment.
    const auto ackBody = fromHex("00240e018000c800");
    const auto encoded = Mds::encodeStreamStopTrigger(0x054E, ackBody);
    expectEq("encodeStreamStopTrigger(...)", toHex(encoded),
              "7ea51107004e0500240e01800000367cfd9b7e");
}

void testEncodeReleaseHandle()
{
    // The two releases the official app alternates between, from
    // btsnoop_race_sync_20261106.log. After a /Summary GET it lets go of the
    // /Data handle (00 24 0e); after a /Data GET, of the /Summary handle
    // (00 24 12). The body is the previous GET's ack, first six bytes only.
    const auto dataAck = fromHex("00240e018000c800");
    expectEq("encodeReleaseHandle(Data handle, reqId 0x01e3)",
              toHex(Mds::encodeReleaseHandle(0x01e3, dataAck)),
              "7ea50b0600e30100240e018000d9d748f07e");
    const auto summaryAck = fromHex("002412018000c800");
    expectEq("encodeReleaseHandle(Summary handle, reqId 0x01f9)",
              toHex(Mds::encodeReleaseHandle(0x01f9, summaryAck)),
              "7ea50b0600f9010024120180001d12fc077e");
}

void testEncodeEntriesFetchTrigger()
{
    // frame reqid 0x04c5: the TYPE=0x0D request that returns the real
    // /Logbook/Entries array directly, built from the TYPE=0x02 ack at
    // frame 6646 (requestId 0x04af, body "f02400018000c800") to the
    // initial GET /Logbook/Entries at frame 6644. See mdswirecodec.h's
    // doc comment on encodeEntriesFetchTrigger() - this skips the entire
    // 15-step handle-walk documented in docs/logbook-data-format.md.
    const auto ackBody = fromHex("f02400018000c800");
    const auto encoded = Mds::encodeEntriesFetchTrigger(0x04c5, ackBody);
    expectEq("encodeEntriesFetchTrigger(...)", toHex(encoded),
              "7ea50d0700c504f0240001800000ffc60b617e");
}

void testEncodePagedReadRequest()
{
    // frames 9331 and 9343: the first two pages of the real
    // /Logbook/byId/1785740504/Summary fetch, requestIds 0x0542 and 0x0543,
    // both built from the GET's TYPE=0x02 ack at frame 9299 (requestId
    // 0x0539, body "002412018000c800"). Page size is 451 bytes, so the
    // second read starts at offset 451 (0x1c3).
    const auto ackBody = fromHex("002412018000c800");
    expectEq("encodePagedReadRequest(offset 0)",
              toHex(Mds::encodePagedReadRequest(0x0542, ackBody, 0)),
              "7ea50d0d00420500241201800001060000000000bc3cc84b7e");
    expectEq("encodePagedReadRequest(offset 451)",
              toHex(Mds::encodePagedReadRequest(0x0543, ackBody, 451)),
              "7ea50d0d004305002412018000010600c30100008bcc09977e");

    // /Dev/Capabilities types the same field differently: its cursor is an
    // item index, and the captured request says 07 00 where /Summary's says
    // 06 00. Sending 06 00 there is answered with a ten-byte status frame
    // and no page - found on the watch, not in the capture, which is why the
    // bytes are pinned here. btsnoop_watchface_ok_20261012.log, reqIds
    // 1795 and 1796, ack f07a00018000c800.
    const auto capsAck = fromHex("f07a00018000c800");
    expectEq("encodePagedReadRequest(kParamIndex, item 0)",
              toHex(Mds::encodePagedReadRequest(1795, capsAck, 0, Mds::kParamIndex)),
              "7ea50d0d000307f07a0001800001070000000000aa26b42b7e");
    expectEq("encodePagedReadRequest(kParamIndex, item 10)",
              toHex(Mds::encodePagedReadRequest(1796, capsAck, 10, Mds::kParamIndex)),
              "7ea50d0d000407f07a000180000107000a000000d4c908df7e");

    // /Logbook/Entries pages the same way, with the *last id already seen*
    // as the cursor. A Race holding more than eighteen workouts lists
    // eighteen and says status 100; this is the official app's request for
    // the rest, from btsnoop_race_sync_20261106.log, reqId 0x01de, ack
    // f02400018000c800. The cursor is 82 ea e9 6a = 1793714818, the last id
    // of the first page.
    //
    // Pinned because four wrong requests came before it, and each was
    // refused in a way that pointed at it: int32 and int64 with the id were
    // 400 (wrong type code), kParamIndex with 1 and 18 was 404 (right type
    // code, and a value that is not an id).
    const auto entriesAck = fromHex("f02400018000c800");
    expectEq("encodePagedReadRequest(kParamIndex, last entry id) - /Logbook/Entries page 2",
              toHex(Mds::encodePagedReadRequest(0x01de, entriesAck, 1793714818, Mds::kParamIndex)),
              "7ea50d0d00de01f0240001800001070082eae96aae69d2fb7e");
}

// --- captured response decode (watch -> phone, Handle Value Notification, handle 0x0015) ---

void testDecodeSinglePacketResponse()
{
    // frame 4364, t=347.977s: short ack-style response, reqId echoes 0x02A1 (673)
    // from the "/Logbook/UnsynchronisedLogs" GET at frame 4362.
    const auto raw = fromHex("7ea5020800a102f0240d018000c8009ad22ebe7e");
    Mds::Decoder decoder;
    const auto frames = decoder.feed(raw.data(), raw.size());
    expectEqU("decode single-packet response: frame count", frames.size(), 1);
    if (frames.size() == 1) {
        expectEqU("  type", frames[0].type, 0x02);
        expectEqU("  requestId", frames[0].requestId, 0x02A1);
        expectEqU("  body length", frames[0].body.size(), 8);
        expectEq("  body hex", toHex(frames[0].body), "f0240d018000c800");
    }
}

void testDecodeMultiFragmentResponse()
{
    // frames 3178 + 3179: one logical message split across two BLE
    // notification PDUs - only the first carries the leading 0x7E, only the
    // second carries the trailing 0x7E. Fed here as two separate feed()
    // calls to exercise the reassembly path exactly as BLE delivery would.
    const auto frag1 = fromHex(
            "7ea50534009601f00003018000c800230028348e3f001b00001c000000010000000200000022"
            "000000ffffe301001cffff4d6f646500016a016b0185");
    const auto frag2 = fromHex("31d59e7e");

    Mds::Decoder decoder;
    auto frames = decoder.feed(frag1.data(), frag1.size());
    expectEqU("decode multi-fragment response: frames after fragment 1", frames.size(), 0);

    frames = decoder.feed(frag2.data(), frag2.size());
    expectEqU("decode multi-fragment response: frames after fragment 2", frames.size(), 1);
    if (frames.size() == 1) {
        expectEqU("  type", frames[0].type, 0x05);
        expectEqU("  requestId", frames[0].requestId, 0x0196);
        expectEqU("  body length", frames[0].body.size(), 52);
    }
}

void testDecoderRejectsCorruptedCrc()
{
    auto raw = fromHex("7ea5020800a102f0240d018000c8009ad22ebe7e");
    raw[raw.size() - 2] ^= 0xFF; // flip a byte inside the CRC trailer
    Mds::Decoder decoder;
    const auto frames = decoder.feed(raw.data(), raw.size());
    expectEqU("decoder drops a frame with a corrupted CRC", frames.size(), 0);
}

// The sleep timeline fetch, byte-for-byte against the 2026-09-23 capture.
// Frame reqid 0x0278 (632), built from the ack at reqid 631 to
// GET /Daily/Sleep/Timeline/Data. CRC32 of the captured frame verified
// independently before this test was written, so a match here means the
// whole frame - header, body, checksum - reproduces what the official app
// sent.
void testTimelineFileFetchMatchesTheCapture()
{
    // The ack body: f0 46 16 01 80 00
    const std::vector<uint8_t> ackBody = { 0xF0, 0x46, 0x16, 0x01, 0x80, 0x00 };
    const std::vector<uint8_t> expected = {
        0x7E,
        0xA5, 0x0D, 0x1E, 0x00, 0x78, 0x02,
        0xF0, 0x46, 0x16, 0x01, 0x80, 0x00,
        0x02,
        0x08, 0x00, 0x68, 0xF6, 0x32, 0xC7, 0xA0, 0x01, 0x00, 0x00,
        0x0C, 0x00, 0x6D, 0x64, 0x73, 0x53, 0x6C, 0x70, 0x2E, 0x73, 0x62, 0x6D, 0x00,
        0x27, 0x96, 0xE0, 0xC5,
        0x7E,
    };

    const std::vector<uint8_t> got =
            Mds::encodeTimelineFileFetch(0x0278, ackBody, 1790048401000LL, "mdsSlp.sbm");
    expectEq("timeline fetch reproduces the captured frame", toHex(got), toHex(expected));
}

// The file read, byte-for-byte against the capture: reqid 20, the first
// read of mdsSlp.sbm at offset 0. Its reply began "SBEM0102".
void testFileReadMatchesTheCapture()
{
    const std::vector<uint8_t> ackBody = { 0xF0, 0x23, 0x0A, 0x03, 0x80, 0x01 };
    const std::vector<uint8_t> expectedBody = {
        0xF0, 0x23, 0x0A, 0x03, 0x80, 0x01,
        0x02,
        0x0C, 0x00, 0x6D, 0x64, 0x73, 0x53, 0x6C, 0x70, 0x2E, 0x73, 0x62, 0x6D, 0x00,
        0x06, 0x00, 0x00, 0x00, 0x00, 0x00,
    };
    const std::vector<uint8_t> frame =
            Mds::encodeFileReadRequest(20, ackBody, "mdsSlp.sbm", 0);
    // Compare the body, skipping the 0x7E + 6-byte header and the CRC+0x7E.
    const std::vector<uint8_t> body(frame.begin() + 7, frame.end() - 5);
    expectEq("file read at offset 0 matches the capture", toHex(body), toHex(expectedBody));

    // And the third read, at offset 0x0386, confirms the offset encoding.
    const std::vector<uint8_t> third =
            Mds::encodeFileReadRequest(22, ackBody, "mdsSlp.sbm", 0x0386);
    const std::vector<uint8_t> thirdBody(third.begin() + 7, third.end() - 5);
    expectEq("file read offset is little-endian int32",
              toHex(std::vector<uint8_t>(thirdBody.end() - 4, thirdBody.end())),
              "86030000");
}

// The write that marks a workout as synced on the watch, from
// btsnoop_s7_weather_wifion_20261019.log: reqid 0x0202, PUT, eleven bytes -
// the six-byte handle, one parameter of type 0x0005, and the value 3.
void testFlagsWriteMatchesTheCapture()
{
    const std::vector<uint8_t> ack = { 0x00, 0x24, 0x10, 0x01, 0x80, 0x00 };
    const std::vector<uint8_t> frame =
            Mds::encodePut(0x0202, ack, { { Mds::kParamUInt16, { 0x03, 0x00 } } });
    const std::vector<uint8_t> expectedBody = fromHex("0024100180000105000300");
    // 7 bytes of SLIP/header in front and 5 (CRC + terminator) behind, the
    // same slicing the file-read test uses.
    const std::vector<uint8_t> body(frame.begin() + 7, frame.end() - 5);
    expectEq("Flags write body matches the capture", toHex(body), toHex(expectedBody));
}

// PUT frames, byte-for-byte against the 2026-09-23 capture. These are the
// first writes this project encodes; everything before was a read.
void testPutMatchesTheCapture()
{
    // A zero-parameter PUT: reqid 674. CRC32 of the captured frame
    // verified before this was written.
    const std::vector<uint8_t> ackA = { 0xF0, 0x53, 0x0E, 0x01, 0x80, 0x00 };
    const std::vector<uint8_t> expectedA = {
        0x7E, 0xA5, 0x0E, 0x07, 0x00, 0xA2, 0x02,
        0xF0, 0x53, 0x0E, 0x01, 0x80, 0x00, 0x00,
        0xFD, 0x72, 0xEF, 0x41, 0x7E,
    };
    expectEq("zero-parameter PUT matches the capture",
              toHex(Mds::encodePut(674, ackA, {})), toHex(expectedA));

    // A string PUT: reqid 651, writing a SuuntoPlus plugin id. Same shape
    // the GNSS cloud URL and session-key writes use.
    const std::vector<uint8_t> ackB = { 0xF0, 0x53, 0x11, 0x01, 0x80, 0x00 };
    const std::vector<uint8_t> expectedB = {
        0x7E, 0xA5, 0x0E, 0x12, 0x00, 0x8B, 0x02,
        0xF0, 0x53, 0x11, 0x01, 0x80, 0x00,
        0x01, 0x0C, 0x00,
        0x7A, 0x7A, 0x62, 0x72, 0x6E, 0x72, 0x66, 0x69, 0x00,
        0x4B, 0x36, 0x17, 0x3F, 0x7E,
    };
    expectEq("string PUT matches the capture",
              toHex(Mds::encodePutString(651, ackB, "zzbrnrfi")), toHex(expectedB));

    // PUT and fetch differ only in the frame type - assert that rather
    // than leaving it as a claim in a comment.
    //
    // Decoded rather than sliced at fixed offsets: SLIP escapes any 0x7E
    // or 0x7D in the CRC, so two frames with identical bodies can differ
    // in length. An earlier version of this check sliced blindly and
    // failed for exactly that reason - the codec was right, the test was
    // wrong.
    const std::vector<uint8_t> put = Mds::encodePut(1, ackA, {});
    const std::vector<uint8_t> fetch = Mds::encodeParameterisedFetch(1, ackA, {});

    Mds::Decoder putDecoder, fetchDecoder;
    const std::vector<Mds::Frame> putFrames = putDecoder.feed(put.data(), put.size());
    const std::vector<Mds::Frame> fetchFrames = fetchDecoder.feed(fetch.data(), fetch.size());
    if (putFrames.size() != 1 || fetchFrames.size() != 1) {
        expectEqU("both frames decode", 1, 0);
        return;
    }
    expectEqU("PUT frame type is 0x0E", putFrames[0].type, 0x0E);
    expectEqU("fetch frame type is 0x0D", fetchFrames[0].type, 0x0D);
    expectEq("their bodies are identical",
              toHex(putFrames[0].body), toHex(fetchFrames[0].body));
}

// /Entries is the same envelope with no parameters - confirming the two
// encoders agree rather than being separate guesses.
void testEntriesIsTheZeroParameterCase()
{
    const std::vector<uint8_t> ackBody = { 0xF0, 0x24, 0x00, 0x01, 0x80, 0x00 };
    const std::vector<uint8_t> viaGeneral =
            Mds::encodeParameterisedFetch(0x1234, ackBody, {});
    const std::vector<uint8_t> viaEntries =
            Mds::encodeEntriesFetchTrigger(0x1234, ackBody);
    expectEq("/Entries is the zero-parameter case of the same envelope",
              toHex(viaGeneral), toHex(viaEntries));
}

} // namespace


// The stream setup walk, against the sixteen frames the official app sent
// between registering /Dev/FileSystem/Stream and writing the first byte -
// btsnoop_watchface_ok_20261012.log, request ids 2 to 18. An install that
// skipped them was accepted at every step and left nothing on the watch.
void testStreamSetupWalk()
{
    const auto streamAck = fromHex("f0230a038001c800");
    const auto hashAck = fromHex("f0000e038001c800");
    const auto bodies = Mds::streamSetupWalk(streamAck, hashAck);

    const char *const expected[] = {
        "f0000e03800100",
        "f000030380010105000a23",
        "f000040380010205000a23030001",
        "f000070380010205008201030000",
        "f000070380010205008201030001",
        "f000050380010305000a23030001030000",
        "f000050380010305000a23030001030001",
        "f000050380010305000a23030001030002",
        "f000050380010305000a23030001030003",
        "f000050380010305000a23030001030004",
        "f000050380010305000a23030001030005",
        "f0000c038001010500aa42",
        "f0000c038001010500b7a2",
        "f0000b0380010105000c00",
        "f0000b0380010105000d00",
        "f0000c0380010105004414"
    };
    const size_t count = sizeof(expected) / sizeof(expected[0]);
    expectEq("streamSetupWalk frame count", std::to_string(bodies.size()),
              std::to_string(count));
    for (size_t i = 0; i < bodies.size() && i < count; ++i) {
        expectEq("streamSetupWalk body " + std::to_string(i + 1),
                  toHex(bodies[i]), expected[i]);
    }

    // The stream's resource id is taken from the handle rather than baked
    // in, and the handle holds it with the bytes the other way round from
    // the parameter. A different watch issuing a different handle has to
    // come out differently.
    const auto otherAck = fromHex("f01234038001c800");
    const auto other = Mds::streamSetupWalk(otherAck, hashAck);
    expectEq("a different stream handle changes the walk",
              other[1] != bodies[1] ? "differs" : "same", "differs");
}

// The clock write, from the layout reported in jarnose/harbour-suuntosync#1.
// Hand-made from that description - the capture itself is private - so what
// this pins is that the codec follows the report and agrees with itself, not
// that a watch accepts it.
void testClockStructAndFrame()
{
    Mds::WatchClock clock;
    clock.utcTime = 1766500000;
    clock.utcOffsetMinutes = 120;
    clock.dstOffsetMinutes = 180;
    clock.dstActive = false;
    clock.dstChangeTimes = { 1761440400, 1774749600, 1792890000 };
    clock.tzName = "Europe/Helsinki";

    const std::vector<uint8_t> value = Mds::encodeClockStruct(clock);
    // 32 fixed + 3 times * 4 + "Europe/Helsinki" + NUL + two empty strings' NULs.
    expectEqU("clock struct size", static_cast<unsigned>(value.size()), 32 + 12 + 16 + 1 + 1);
    expectEq("clock struct fixed part",
             toHex(std::vector<uint8_t>(value.begin(), value.begin() + 32)),
             "a0a64a697800b4000000000003000000200000002c0000003c0000003d000000");

    Mds::WatchClock back;
    expectEqU("clock struct decodes", Mds::decodeClockStruct(value.data(), value.size(), &back), 1);
    expectEq("clock tz name", back.tzName, "Europe/Helsinki");
    expectEqU("clock utc offset", static_cast<unsigned>(back.utcOffsetMinutes), 120);
    expectEqU("clock dst offset", static_cast<unsigned>(back.dstOffsetMinutes), 180);
    expectEqU("clock change times", static_cast<unsigned>(back.dstChangeTimes.size()), 3);
    expectEqU("clock local offset in winter", static_cast<unsigned>(back.localOffsetMinutes()), 120);

    // The PUT: count, type, length (struct + 3), 14 34 00 00, struct.
    const std::vector<uint8_t> ack = { 0x01, 0x80, 0x00, 0x00, 0x00, 0x00 };
    const std::vector<uint8_t> frame = Mds::encodeClockPut(0x0210, ack, clock);
    std::vector<uint8_t> expectedBody = ack;
    expectedBody.insert(expectedBody.end(), { 0x01, 0x10, 0x35,
                                              static_cast<uint8_t>(value.size() + 3),
                                              0x14, 0x34, 0x00, 0x00 });
    expectedBody.insert(expectedBody.end(), value.begin(), value.end());
    const std::vector<uint8_t> body(frame.begin() + 7, frame.end() - 5);
    expectEq("clock PUT body", toHex(body), toHex(expectedBody));

    // A watch's reply: handle, status 200, type, length (struct + 2), 24, two bytes.
    std::vector<uint8_t> reply = ack;
    reply.insert(reply.end(), { 0xC8, 0x00, 0x10, 0x35, static_cast<uint8_t>(value.size() + 2),
                                0x24, 0x00, 0x00 });
    reply.insert(reply.end(), value.begin(), value.end());
    Mds::WatchClock read;
    expectEqU("clock value decodes", Mds::decodeClockValue(reply, &read), 1);
    expectEq("clock value tz", read.tzName, "Europe/Helsinki");

    // A layout that does not line up is refused, not half-read.
    std::vector<uint8_t> bent = value;
    bent[16] = 0x21;
    expectEqU("clock struct with a wrong list offset is refused",
              Mds::decodeClockStruct(bent.data(), bent.size(), &read), 0);
    std::vector<uint8_t> truncated(value.begin(), value.end() - 1);
    expectEqU("clock struct without its last NUL is refused",
              Mds::decodeClockStruct(truncated.data(), truncated.size(), &read), 0);
    reply[reply.size() - value.size() - 4] = 0x00;   // the length byte
    expectEqU("clock value with a wrong length is refused",
              Mds::decodeClockValue(reply, &read), 0);

    // Too long for the length byte.
    Mds::WatchClock longName = clock;
    longName.tzName = std::string(120, 'x');
    bool threw = false;
    try {
        Mds::encodeClockStruct(longName);
    } catch (const std::invalid_argument &) {
        threw = true;
    }
    expectEqU("a struct the length byte cannot carry throws", threw, 1);
}

int main()
{
    testTimelineFileFetchMatchesTheCapture();
    testFileReadMatchesTheCapture();
    testPutMatchesTheCapture();
    testFlagsWriteMatchesTheCapture();
    testClockStructAndFrame();
    testEntriesIsTheZeroParameterCase();
    testEncodeLogbookEntries();
    testEncodeSystemMode();
    testEncodeLogbookByIdData();
    testLiteralHandshakeRequest();
    testEncodeStreamStartTrigger();
    testEncodeStreamStopTrigger();
    testEncodeReleaseHandle();
    testEncodeEntriesFetchTrigger();
    testEncodePagedReadRequest();
    testDecodeSinglePacketResponse();
    testDecodeMultiFragmentResponse();
    testDecoderRejectsCorruptedCrc();
    testStreamSetupWalk();

    if (g_failures == 0) {
        std::printf("\nAll tests passed.\n");
        return 0;
    }
    std::printf("\n%d test(s) FAILED.\n", g_failures);
    return 1;
}
