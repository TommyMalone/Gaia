#include <iostream>
#include <streambuf>
#include <string>
#include <vector>

#include <doctest.h>

#include <Services/Log/LogSinkExtensions.h>
#include <Services/Log/NullLogSink.h>
#include <Services/Log/TraceLogSink.h>

#include "Helpers/RecordingLogSink.h"
#include "Helpers/SpecSupport.h"

namespace Gaia::Core::Tests::Services::Log
{
    using namespace Gaia::Core::Services::Log;
    using Gaia::Core::Tests::Helpers::RecordingLogSink;
    using Gaia::Core::Tests::Helpers::StringList;

    /// <summary>Covers <see cref="ILogSink" />, <see cref="TraceLogSink" />, and <see cref="NullLogSink" />.</summary>
    /// <remarks>
    ///     The per-severity methods are exercised against a <see cref="RecordingLogSink" />, which is also how any other
    ///     spec would observe logging. <see cref="TraceLogSink" /> is observed through a buffer put in place of
    ///     <see cref="std::clog" />'s for the duration of a test, and <see cref="NullLogSink" /> is shown to discard.
    /// </remarks>
    class LogSinkSpec
    {
    public:
        LogSinkSpec()
        {
            BuildSinks();
        }

        ~LogSinkSpec()
        {
            DetachTheListener();
        }

        void BuildSinks()
        {
            _recordingSink = RecordingLogSink();
            _traceSink = TraceLogSink();
            _nullSink = NullLogSink();
            _capturedLines = std::vector<std::string>();
            _traceListener = new CapturingTraceListener(_capturedLines);
            _standingBuffer = std::clog.rdbuf(_traceListener);
        }

        void DetachTheListener()
        {
            std::clog.rdbuf(_standingBuffer);
            delete _traceListener;
        }

    protected:
        /// <summary>A buffer that appends each full line <see cref="std::clog" /> is given to a list the spec owns.</summary>
        class CapturingTraceListener final : public std::streambuf
        {
        private:
            std::vector<std::string>& _lines;

            // Port only: the line being written, which a TraceListener is handed whole.
            std::string _pendingLine;

        public:
            explicit CapturingTraceListener(std::vector<std::string>& lines) : _lines(lines)
            {
            }

        protected:
            /// <summary>Records the line once its end arrives, and gathers the characters before it.</summary>
            int_type overflow(int_type character) override
            {
                if (character == traits_type::eof())
                {
                    return traits_type::not_eof(character);
                }

                if (traits_type::to_char_type(character) == '\n')
                {
                    _lines.push_back(_pendingLine);
                    _pendingLine.clear();
                }
                else
                {
                    _pendingLine += traits_type::to_char_type(character);
                }

                return character;
            }
        };

        RecordingLogSink _recordingSink;
        TraceLogSink _traceSink;
        NullLogSink _nullSink;
        std::vector<std::string> _capturedLines;
        CapturingTraceListener* _traceListener = nullptr;

        // Port only: the buffer std::clog had before the listener, which DetachTheListener puts back.
        std::streambuf* _standingBuffer = nullptr;
    };

    TEST_SUITE("LogSinkSpec")
    {
        TEST_CASE_FIXTURE(LogSinkSpec, "WritesTheSeverityThatMatchesTheMethodCalled")
        {
            LogMessage(_recordingSink, "Guard", "patrolling");
            LogWarning(_recordingSink, "Guard", "no waypoints");
            LogError(_recordingSink, "Guard", "no brain");

            CHECK(_recordingSink.GetEntries() == StringList{
                                                     "Message Guard patrolling",
                                                     "Warning Guard no waypoints",
                                                     "Error Guard no brain",
                                                 });
        }

        TEST_CASE_FIXTURE(LogSinkSpec, "IsEnabledForEverySeverityAsATraceSink")
        {
            CHECK(_traceSink.IsEnabled(LogSeverity::Message) == true);
            CHECK(_traceSink.IsEnabled(LogSeverity::Warning) == true);
            CHECK(_traceSink.IsEnabled(LogSeverity::Error) == true);
        }

        TEST_CASE_FIXTURE(LogSinkSpec, "WritesOneLineThroughTraceAsATraceSink")
        {
            LogWarning(_traceSink, "Guard", "no waypoints");

            CHECK(_capturedLines == StringList{"Warning Guard no waypoints"});
        }

        TEST_CASE_FIXTURE(LogSinkSpec, "IsEnabledForNothingAsANullSink")
        {
            CHECK(_nullSink.IsEnabled(LogSeverity::Message) == false);
            CHECK(_nullSink.IsEnabled(LogSeverity::Warning) == false);
            CHECK(_nullSink.IsEnabled(LogSeverity::Error) == false);
        }

        TEST_CASE_FIXTURE(LogSinkSpec, "DiscardsWhatItIsGivenAsANullSink")
        {
            LogError(_nullSink, "Guard", "no brain");

            CHECK(_capturedLines.empty());
        }
    }
}
