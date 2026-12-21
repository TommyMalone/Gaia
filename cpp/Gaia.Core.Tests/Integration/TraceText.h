#pragma once

// Port only: this file's twin is cpp/Reference/GuardTraces/TraceText.cs, the reference half of the matching check,
// rather than a file in Gaia.Core.Tests.

#include <string>
#include <string_view>
#include <vector>

#include <Reasoners/ReasonerBase.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Time/Seconds.h>
#include <Spatial/Vector3.h>

namespace Gaia::Core::Tests::Integration
{
    /// <summary>The text the loaded brains' traces share: the header lines and the columns every cycle line starts and ends with.</summary>
    /// <remarks>
    ///     Every number is written in the invariant culture's shortest round-trip form, which is what a float's or a double's
    ///     ToString gives on .NET Core 3.0 and later. The C++ side reads each number back and compares it by value.
    /// </remarks>
    // Port: the C++ writes each number with Porting::FormatInvariant, the shortest text that reads back as the same value,
    // which need not be .NET's spelling (see "Number text: the one loosened rule" in cpp/PORTING.md).
    class TraceText final
    {
    public:
        TraceText() = delete;

        // Internal to the library.
        /// <summary>The name of the format, written after a # on the first line of every loaded trace.</summary>
        static constexpr std::string_view FormatName = "gaia loaded trace 1";

        // Internal to the library.
        static std::string Number(float value);

        // Internal to the library.
        static std::string Number(double value);

        // Internal to the library.
        static std::string Number(int value);

        // Internal to the library.
        /// <summary>Writes the header lines every loaded trace opens with, up to and not including any lines of its own.</summary>
        static void AppendHeader(
            std::string& text,
            std::string_view brainFile,
            int seed,
            int scriptSeed,
            int cycleCount,
            std::string_view actorName,
            Spatial::Vector3 actorPosition,
            const Services::Diagnostics::MonitorSettings& settings);

        // Internal to the library.
        /// <summary>Writes the legend line naming the columns, the last line of every header.</summary>
        static void AppendLegend(std::string& text);

        // Internal to the library.
        /// <summary>Writes a vector's three numbers, each after a tab.</summary>
        static void AppendVector(std::string& text, Spatial::Vector3 vector);

        // Internal to the library.
        /// <summary>Writes the first five columns: the cycle, its length, the events, the selection and the calls.</summary>
        static void AppendCycle(
            std::string& line,
            int cycle,
            Services::Time::Seconds delta,
            const std::vector<std::string>& events,
            std::string_view selectedName,
            const std::vector<std::string>& calls);

        // Internal to the library.
        /// <summary>
        ///     Writes name:rank:weight for each of the reasoner's options in the order it holds them, each after a tab, the
        ///     name after the given path and a slash when the path is not empty.
        /// </summary>
        static void AppendOptions(std::string& line, const Reasoners::ReasonerBase& reasoner, std::string_view path);
    };
}
