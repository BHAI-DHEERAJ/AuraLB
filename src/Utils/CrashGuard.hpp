#pragma once
//
// CrashGuard.hpp - runs a callable and turns an access violation into a log line.
//
// MSVC does not allow __try in a function that also needs C++ object unwinding
// (C2712), and every module tick and every render pass allocates strings, event
// holders and vectors. The __try therefore lives in this small function, which
// takes no objects at all, and the callable runs inside it.
//

#include <exception>

#include <spdlog/spdlog.h>

namespace CrashGuard
{
    using Fn = void (*)(void*);

    // Shared by both guards, kept free of any C++ object so the compiler is
    // happy with __try in the body.
    inline int runGuarded(Fn fn, void* context)
    {
        __try
        {
            fn(context);
            return 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return 1;
        }
    }

    // Runs fn. An access violation inside it is logged with `what` instead of
    // ending the process. C++ exceptions are left to the caller.
    template <typename F>
    inline void run(const char* what, F&& fn)
    {
        struct Invoker
        {
            static void call(void* p) { (*static_cast<F*>(p))(); }
        };

        F local = std::forward<F>(fn);
        const int crashed = runGuarded(&Invoker::call, &local);
        if (crashed != 0) spdlog::error("[CrashGuard] {} raised an access violation", what);
    }
} // namespace CrashGuard
