#pragma once

// Port only: this file has no C# twin. It is the one fixed substitute for the exceptions the C# throws at a
// programmer who misuses the library, such as ArgumentException, ArgumentOutOfRangeException and
// NotSupportedException, and for Debug.Assert.

#include <string_view>

/// <summary>
///     True where GAIA_ASSERT checks its condition. On by default, and off where NDEBUG is defined, unless the build
///     sets it itself. The CMake option GAIA_ASSERTS sets it for the library and both spec programs, on unless turned
///     off.
/// </summary>
#ifndef GAIA_ASSERTS_ENABLED
#ifdef NDEBUG
#define GAIA_ASSERTS_ENABLED 0
#else
#define GAIA_ASSERTS_ENABLED 1
#endif
#endif

namespace Gaia::Core::Porting
{
    /// <summary>What GAIA_ASSERT calls when its condition is false.</summary>
    /// <param name="condition">The condition as written.</param>
    /// <param name="message">What the C# would have put in the exception it threw.</param>
    /// <param name="file">The source file of the assert.</param>
    /// <param name="line">The line of the assert.</param>
    using AssertHandler = void (*)(std::string_view condition, std::string_view message, std::string_view file,
                                   int line);

    /// <summary>
    ///     Replaces the handler GAIA_ASSERT calls. The default writes the failure to the standard error stream and
    ///     aborts. A host routes it to its own assert, and the spec program counts calls instead.
    /// </summary>
    /// <returns>The handler that was in force before, so a caller can put it back.</returns>
    AssertHandler SetAssertHandler(AssertHandler handler);

    /// <summary>Calls the handler in force. GAIA_ASSERT calls this, and nothing else should.</summary>
    void FailAssert(std::string_view condition, std::string_view message, std::string_view file, int line);
}

/// <summary>
///     Checks a condition a programmer is responsible for, and calls the assert handler with the message when it is
///     false. The message is only evaluated when the condition is false. The code after an assert still returns a safe
///     value, since asserts are compiled out of a shipping build.
/// </summary>
#if GAIA_ASSERTS_ENABLED
#define GAIA_ASSERT(condition, message)                                                                               \
    do                                                                                                                \
    {                                                                                                                 \
        if (!(condition))                                                                                             \
        {                                                                                                             \
            ::Gaia::Core::Porting::FailAssert(#condition, (message), __FILE__, __LINE__);                             \
        }                                                                                                             \
    } while (false)
#else
// The condition and the message are named in sizeof, which evaluates neither, so a parameter or local read only by an
// assert is still used and nothing runs.
#define GAIA_ASSERT(condition, message)                                                                               \
    do                                                                                                                \
    {                                                                                                                 \
        static_cast<void>(sizeof(condition));                                                                         \
        static_cast<void>(sizeof(message));                                                                           \
    } while (false)
#endif
