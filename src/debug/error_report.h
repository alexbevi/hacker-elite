// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "debug/log.h"
#include <source_location>
#include <stdexcept>

namespace HackerElite::Debug {

using ErrorReference = std::uint64_t;
ErrorReference nextErrorReference() noexcept;
std::string errorReferenceText(ErrorReference reference);

// Causes and trace frames contain engine-owned diagnostics, never arbitrary exception text.
struct ErrorReport {
    Component component;
    std::string code, detail;
    ErrorReference reference;
    std::source_location origin;
    // Add frames from the failing operation outward. The log prints them in call order.
    std::vector<std::string> frames;

    ErrorReport(Component component, std::string code, std::string detail, ErrorReference reference = 0,
                std::source_location origin = std::source_location::current());
    void log() const noexcept;
};

class DiagnosticError : public std::runtime_error {
public:
    explicit DiagnosticError(ErrorReport value);
    ErrorReport report;
};

} // namespace HackerElite::Debug
