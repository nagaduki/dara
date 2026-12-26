/* debug.hpp */
#pragma once

#include <functional>
#include <optional>
#include <string>

#include "source.hpp"

namespace dara::backend {

class Interpreter;

class DebugContext {
   public:
	using BreakpointHandler = std::function<void(Interpreter&)>;
	class [[nodiscard]] CallSpanGuard {
	   private:
		DebugContext& ctx;
		std::optional<dara::core::Span> previous_span;

	   public:
		CallSpanGuard(DebugContext& ctx, dara::core::Span span);
		~CallSpanGuard();

		CallSpanGuard(const CallSpanGuard&) = delete;
		CallSpanGuard& operator=(const CallSpanGuard&) = delete;
		CallSpanGuard(CallSpanGuard&&) = delete;
		CallSpanGuard& operator=(CallSpanGuard&&) = delete;
	};
	CallSpanGuard enter_call(dara::core::Span span);
	[[nodiscard]] std::optional<dara::core::Span> current_call_span()
	    const noexcept;
	void set_breakpoint_handler(BreakpointHandler handler);
	void trigger_breakpoint(Interpreter& interp) const;
	[[nodiscard]] std::string format_breakpoint_location(
	    dara::core::SourceManager& source_manager) const;
	void reset() noexcept;

   private:
	BreakpointHandler breakpoint_handler;
	std::optional<dara::core::Span> last_call_span;
};
}  // namespace dara::backend
