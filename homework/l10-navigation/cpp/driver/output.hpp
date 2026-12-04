#pragma once

#include "navigation/replay.hpp"
#include <iomanip>
#include <locale>
#include <ostream>

inline void write_replay(std::ostream& out, const std::vector<navigation::ReplayFrame>& frames) {
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(6) << "{\"frames\":[";
    const char* frame_separator = "";
    for (const auto& frame : frames) {
        out << frame_separator << "{\"client\":\"" << frame.client << "\",\"path\":[";
        const char* separator = "";
        for (const auto& point : frame.path) {
            out << separator << '[' << point.x << ',' << point.y << ']';
            separator = ",";
        }
        out << "],\"speed\":" << frame.plan.speed << ",\"trajectory\":[";
        separator = "";
        for (const auto& sample : frame.plan.trajectory) {
            out << separator << "{\"x\":" << sample.point.x << ",\"y\":" << sample.point.y
                << ",\"seconds\":" << sample.seconds << '}';
            separator = ",";
        }
        out << "]}";
        frame_separator = ",";
    }
    out << "]}\n";
}
