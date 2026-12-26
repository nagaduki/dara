#include "debug.hpp"

#include <algorithm>
#include <format>
#include <string_view>
#include <utility>

namespace dara::backend {

DebugContext::CallSpanGuard::CallSpanGuard(DebugContext& ctx,
                                           dara::core::Span span)
    : ctx(ctx), previous_span(ctx.last_call_span) {
	ctx.last_call_span = span;
}

DebugContext::CallSpanGuard::~CallSpanGuard() {
	ctx.last_call_span = previous_span;
}

DebugContext::CallSpanGuard DebugContext::enter_call(dara::core::Span span) {
	return CallSpanGuard(*this, span);
}

std::optional<dara::core::Span> DebugContext::current_call_span()
    const noexcept {
	return this->last_call_span;
}

void DebugContext::set_breakpoint_handler(BreakpointHandler handler) {
	this->breakpoint_handler = std::move(handler);
}

void DebugContext::trigger_breakpoint(Interpreter& interp) const {
	if (this->breakpoint_handler) {
		this->breakpoint_handler(interp);
	}
}

std::string DebugContext::format_breakpoint_location(
    dara::core::SourceManager& source_manager) const {
	if (!this->last_call_span.has_value()) {
		return "<unknown>";
	}
	const auto& span = *this->last_call_span;
	dara::core::Source* src = source_manager.get_source(span.id);
	if (src == nullptr) {
		return "<unknown>";
	}
	std::string_view content(src->code);
	size_t limit = std::min(static_cast<size_t>(span.start), content.size());
	size_t line = 1;
	for (size_t i = 0; i < limit; ++i) {
		if (content[i] == '\n') {
			++line;
		}
	}
	return std::format("{}:{}", src->name, line);
}

void DebugContext::reset() noexcept { this->last_call_span.reset(); }

}  // namespace dara::backend
