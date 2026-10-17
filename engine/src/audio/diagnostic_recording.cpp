#include "make_believe/diagnostic_recording.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <system_error>

namespace make_believe {

namespace {
void write_bytes(std::FILE* file, const void* data, std::size_t size) {
    if (size > 0 && std::fwrite(data, 1, size, file) != size) {
        throw std::runtime_error("recording WAV write failed");
    }
}

void write_u16(std::FILE* file, std::uint16_t value) {
    const std::array<unsigned char, 2> bytes{
        static_cast<unsigned char>(value), static_cast<unsigned char>(value >> 8)};
    write_bytes(file, bytes.data(), bytes.size());
}

void write_u32(std::FILE* file, std::uint32_t value) {
    const std::array<unsigned char, 4> bytes{
        static_cast<unsigned char>(value), static_cast<unsigned char>(value >> 8),
        static_cast<unsigned char>(value >> 16), static_cast<unsigned char>(value >> 24)};
    write_bytes(file, bytes.data(), bytes.size());
}
}

DiagnosticRecording::DiagnosticRecording(const std::filesystem::path& path,
                                         std::size_t capacity_frames)
    : path_(path) {
    if (path.empty() || capacity_frames == 0 || capacity_frames > 61ull * 48000) {
        throw std::invalid_argument("invalid recording path or capacity");
    }
    samples_.resize(capacity_frames);
    if (!path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path());
    }
#ifdef _WIN32
    _wfopen_s(&file_, path.c_str(), L"wbx");
#else
    file_ = std::fopen(path.c_str(), "wbx");
#endif
    if (file_ == nullptr) {
        throw std::runtime_error("cannot create recording WAV: file exists or path is not writable");
    }
}

DiagnosticRecording::~DiagnosticRecording() {
    if (file_ != nullptr) {
        std::fclose(file_);
    }
    if (!finished_) {
        std::error_code ignored;
        std::filesystem::remove(path_, ignored);
    }
}

void DiagnosticRecording::append(const float* samples, std::size_t frames) noexcept {
    if (samples == nullptr || finished_) {
        dropped_frames_ += frames;
        return;
    }
    const auto count = std::min(frames, samples_.size() - recorded_frames_);
    std::copy_n(samples, count, samples_.data() + recorded_frames_);
    recorded_frames_ += count;
    dropped_frames_ += frames - count;
}

void DiagnosticRecording::finish() {
    if (finished_) {
        return;
    }
    if (file_ == nullptr) {
        throw std::runtime_error("recording output is already closed");
    }
    const auto data_bytes = static_cast<std::uint32_t>(recorded_frames_ * 2);
    write_bytes(file_, "RIFF", 4);
    write_u32(file_, 36 + data_bytes);
    write_bytes(file_, "WAVEfmt ", 8);
    write_u32(file_, 16);
    write_u16(file_, 1);
    write_u16(file_, 1);
    write_u32(file_, 48000);
    write_u32(file_, 96000);
    write_u16(file_, 2);
    write_u16(file_, 16);
    write_bytes(file_, "data", 4);
    write_u32(file_, data_bytes);
    std::array<unsigned char, 8192> block;
    for (std::size_t offset = 0; offset < recorded_frames_;) {
        const auto count = std::min(block.size() / 2, recorded_frames_ - offset);
        for (std::size_t index = 0; index < count; ++index) {
            const auto sample = samples_[offset + index];
            if (!std::isfinite(sample)) {
                throw std::runtime_error("recording contains a nonfinite sample");
            }
            const auto pcm = static_cast<std::int16_t>(
                std::lround(std::clamp(sample, -1.0f, 1.0f) * 32767.0f));
            const auto bits = static_cast<std::uint16_t>(pcm);
            block[2 * index] = static_cast<unsigned char>(bits);
            block[2 * index + 1] = static_cast<unsigned char>(bits >> 8);
        }
        write_bytes(file_, block.data(), count * 2);
        offset += count;
    }
    const auto close_result = std::fclose(file_);
    file_ = nullptr;
    if (close_result != 0) {
        throw std::runtime_error("recording WAV could not be finalized");
    }
    finished_ = true;
}

std::size_t DiagnosticRecording::recorded_frames() const noexcept {
    return recorded_frames_;
}

std::uint64_t DiagnosticRecording::dropped_frames() const noexcept {
    return dropped_frames_;
}

}
