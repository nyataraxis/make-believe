#include "make_believe/wasapi_stream.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    const bool fixed = argc >= 7 && std::string(argv[3]) == "--fixed";
    const bool preset = argc >= 6 && std::string(argv[3]) == "--preset";
    const auto option_start = fixed ? 7 : 6;
    const auto print_usage = [] {
        std::cerr << "usage: morph_stream <capture-id> <render-id> --fixed <pitch-ratio> <formant-ratio> <seconds> [--record output.wav] [--record-input input.wav]\n"
                     "       morph_stream <capture-id> <render-id> --preset <preset.vmp> <seconds> [--record output.wav] [--record-input input.wav]\n";
    };
    if ((!fixed && !preset) || (argc - option_start) % 2 != 0) {
        print_usage();
        return 2;
    }
    try {
        make_believe::DiagnosticStreamSpec spec;
        for (int index = option_start; index < argc; index += 2) {
            const std::string option = argv[index];
            if (option == "--record" && !spec.recording_path) {
                spec.recording_path = argv[index + 1];
            } else if (option == "--record-input" && !spec.input_recording_path) {
                spec.input_recording_path = argv[index + 1];
            } else {
                print_usage();
                return 2;
            }
        }
        spec.input_id = std::wstring(argv[1], argv[1] + std::string(argv[1]).size());
        spec.output_id = std::wstring(argv[2], argv[2] + std::string(argv[2]).size());
        if (fixed) {
            spec.pitch_ratio = std::stod(argv[4]);
            spec.formant_ratio = std::stod(argv[5]);
            spec.seconds = static_cast<unsigned>(std::stoul(argv[6]));
        } else {
            spec.preset_path = argv[4];
            spec.seconds = static_cast<unsigned>(std::stoul(argv[5]));
        }
        const auto stats = make_believe::run_diagnostic_stream(spec);
        std::cout << "captured_frames=" << stats.captured_frames
                  << " rendered_frames=" << stats.rendered_frames
                  << " processed_blocks=" << stats.processed_blocks
                  << " input_overflow_frames=" << stats.input_overflow_frames
                  << " output_underrun_frames=" << stats.output_underrun_frames
                  << " startup_silence_frames=" << stats.startup_silence_frames
                  << " capture_discontinuities=" << stats.capture_discontinuities
                  << " nonfinite_input_samples=" << stats.nonfinite_input_samples
                  << " limited_input_samples=" << stats.limited_input_samples
                  << " nonfinite_output_samples=" << stats.nonfinite_output_samples
                  << " limited_output_samples=" << stats.limited_output_samples
                  << " algorithmic_delay_ms=" << stats.algorithmic_delay_ms
                  << " first_packet_capture_discontinuities=" << stats.first_packet_capture_discontinuities
                  << " later_capture_discontinuities="
                  << (stats.capture_discontinuities - stats.first_packet_capture_discontinuities)
                  << " output_underrun_events=" << stats.output_underrun_events
                  << " first_output_underrun_ms=" << stats.first_output_underrun_ms
                  << " last_output_underrun_ms=" << stats.last_output_underrun_ms
                  << " recorded_frames=" << stats.recorded_frames
                  << " recording_dropped_frames=" << stats.recording_dropped_frames
                  << " recorded_input_frames=" << stats.recorded_input_frames
                  << " input_recording_dropped_frames=" << stats.input_recording_dropped_frames << '\n';
        if (spec.recording_path) {
            std::cout << "recording_path=" << spec.recording_path->string() << '\n';
        }
        if (spec.input_recording_path) {
            std::cout << "input_recording_path=" << spec.input_recording_path->string() << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
