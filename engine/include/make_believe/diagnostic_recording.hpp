#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <vector>

namespace make_believe {

class DiagnosticRecording {
public:
    DiagnosticRecording(const std::filesystem::path& path, std::size_t capacity_frames);
    ~DiagnosticRecording();
    DiagnosticRecording(const DiagnosticRecording&) = delete;
    DiagnosticRecording& operator=(const DiagnosticRecording&) = delete;

    void append(const float* samples, std::size_t frames) noexcept;
    void finish();
    std::size_t recorded_frames() const noexcept;
    std::uint64_t dropped_frames() const noexcept;

private:
    std::filesystem::path path_;
    std::vector<float> samples_;
    std::size_t recorded_frames_ = 0;
    std::uint64_t dropped_frames_ = 0;
    std::FILE* file_ = nullptr;
    bool finished_ = false;
};

}
