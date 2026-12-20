#include "make_believe/diagnostic_recording.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

std::vector<unsigned char> read_bytes(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    require(static_cast<bool>(input), "cannot open recorded fixture");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

std::uint32_t read_u32(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes.at(offset)) |
           (static_cast<std::uint32_t>(bytes.at(offset + 1)) << 8) |
           (static_cast<std::uint32_t>(bytes.at(offset + 2)) << 16) |
           (static_cast<std::uint32_t>(bytes.at(offset + 3)) << 24);
}

std::uint16_t read_u16(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return static_cast<std::uint16_t>(bytes.at(offset)) |
           (static_cast<std::uint16_t>(bytes.at(offset + 1)) << 8);
}
}

int main(int argc, char** argv) {
    if (argc > 2) {
        throw std::runtime_error("optional output WAV path expected");
    }
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto directory = std::filesystem::current_path() /
        ("recording-test-" + std::to_string(unique));
    require(std::filesystem::create_directory(directory), "cannot create test directory");
    const auto output = directory / "nested" / "recording.wav";
    const std::array<float, 2> first{0.0f, -0.5f};
    const std::array<float, 3> second{0.25f, 1.0f, -1.0f};
    {
        make_believe::DiagnosticRecording recording(output, 4);
        recording.append(first.data(), first.size());
        recording.append(second.data(), second.size());
        require(recording.recorded_frames() == 4 && recording.dropped_frames() == 1,
                "bounded recording did not preserve its prefix or report overflow");
        recording.finish();
        recording.finish();
    }
    const auto bytes = read_bytes(output);
    require(bytes.size() == 52 && read_u32(bytes, 4) == 44 && read_u32(bytes, 40) == 8,
            "recording WAV lengths are incorrect");
    require(std::string(bytes.begin(), bytes.begin() + 4) == "RIFF" &&
            std::string(bytes.begin() + 8, bytes.begin() + 16) == "WAVEfmt " &&
            std::string(bytes.begin() + 36, bytes.begin() + 40) == "data",
            "recording WAV chunk names are incorrect");
    require(read_u32(bytes, 16) == 16 && read_u16(bytes, 20) == 1 &&
            read_u16(bytes, 22) == 1 && read_u32(bytes, 24) == 48000 &&
            read_u32(bytes, 28) == 96000 && read_u16(bytes, 32) == 2 &&
            read_u16(bytes, 34) == 16, "recording is not 48 kHz mono PCM16");
    const std::array<std::int16_t, 4> expected{0, -16384, 8192, 32767};
    for (std::size_t index = 0; index < expected.size(); ++index) {
        require(read_u16(bytes, 44 + 2 * index) == static_cast<std::uint16_t>(expected[index]),
                "recording samples were reordered or encoded incorrectly");
    }
    bool overwrite_rejected = false;
    try {
        make_believe::DiagnosticRecording existing(output, 4);
    } catch (const std::runtime_error&) {
        overwrite_rejected = true;
    }
    require(overwrite_rejected && read_bytes(output) == bytes,
            "recording overwrote an existing file");

    const auto abandoned = directory / "abandoned.wav";
    {
        make_believe::DiagnosticRecording recording(abandoned, 4);
        recording.append(first.data(), first.size());
    }
    require(!std::filesystem::exists(abandoned), "unfinished recording was not cleaned up");

    const auto empty = directory / "empty.wav";
    {
        make_believe::DiagnosticRecording recording(empty, 1);
        recording.append(nullptr, 1);
        require(recording.recorded_frames() == 0 && recording.dropped_frames() == 1,
                "null samples were not reported as dropped");
        recording.finish();
    }
    require(read_bytes(empty).size() == 44, "empty recording has an invalid WAV header");

    const auto invalid = directory / "invalid.wav";
    bool nonfinite_rejected = false;
    try {
        make_believe::DiagnosticRecording recording(invalid, 1);
        const auto sample = std::numeric_limits<float>::quiet_NaN();
        recording.append(&sample, 1);
        recording.finish();
    } catch (const std::runtime_error&) {
        nonfinite_rejected = true;
    }
    require(nonfinite_rejected && !std::filesystem::exists(invalid),
            "invalid recording was accepted or left a partial WAV");

    for (const auto capacity : {0ull, 61ull * 48000 + 1}) {
        bool capacity_rejected = false;
        try {
            make_believe::DiagnosticRecording recording(invalid, capacity);
        } catch (const std::invalid_argument&) {
            capacity_rejected = true;
        }
        require(capacity_rejected && !std::filesystem::exists(invalid),
                "invalid capacity was accepted or created a file");
    }
    std::filesystem::remove(output);
    std::filesystem::remove(empty);
    std::filesystem::remove(output.parent_path());
    std::filesystem::remove(directory);

    if (argc == 2) {
        const std::array<float, 6> samples{-1.0f, -0.5f, 0.0f, 0.25f, 0.5f, 1.0f};
        make_believe::DiagnosticRecording fixture(argv[1], samples.size());
        fixture.append(samples.data(), samples.size());
        fixture.finish();
    }
}
