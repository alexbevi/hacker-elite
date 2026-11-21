// SPDX-License-Identifier: GPL-3.0-or-later
#include "debug/error_report.h"
#include <atomic>
#include <utility>

namespace HackerElite::Debug {
namespace {
std::string_view sourcePath(std::string_view path) {
    auto at = path.rfind("/src/");
    if (at == path.npos) at = path.rfind("\\src\\");
    if (at != path.npos) return path.substr(at + 1);
    if (path.starts_with("src/") || path.starts_with("src\\")) return path;
    at = path.find_last_of("/\\");
    return at == path.npos ? path : path.substr(at + 1);
}
} // namespace

ErrorReference nextErrorReference() noexcept {
    static std::atomic<ErrorReference> next{1};
    return next.fetch_add(1, std::memory_order_relaxed);
}

std::string errorReferenceText(ErrorReference reference) { return "HE-" + std::to_string(reference); }

ErrorReport::ErrorReport(Component component, std::string code, std::string detail, ErrorReference reference,
                         std::source_location origin)
    : component(component), code(std::move(code)), detail(std::move(detail)),
      reference(reference ? reference : nextErrorReference()), origin(origin) {}

void ErrorReport::log() const noexcept {
    try {
        std::string text = "ref=" + errorReferenceText(reference) + " code=" + code + " at=";
        text += sourcePath(origin.file_name());
        text += ':' + std::to_string(origin.line());
        if (!frames.empty()) {
            text += " trace=";
            for (auto frame = frames.rbegin(); frame != frames.rend(); ++frame) {
                if (frame != frames.rbegin()) text += " -> ";
                text += *frame;
            }
        }
        if (!detail.empty()) text += " detail=" + detail;
        writeError(component, text);
    } catch (...) {
        // Diagnostics must not interfere with recovery.
    }
}

DiagnosticError::DiagnosticError(ErrorReport value)
    : std::runtime_error(value.code + ": " + value.detail), report(std::move(value)) {}

} // namespace HackerElite::Debug
