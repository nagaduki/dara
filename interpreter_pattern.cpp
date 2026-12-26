#include <memory>
#include <string>
#include <variant>

#include "class.hpp"
#include "enum.hpp"
#include "error.hpp"
#include "instance.hpp"
#include "interpreter.hpp"
#include "pattern.hpp"
#include "tuple.hpp"

namespace dara::backend {

using namespace dara::ast;

template <class... Ts>
struct overloaded : Ts... {
	using Ts::operator()...;
};

template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

static Value literal_to_value(Interpreter& interp, const LiteralValue& lit) {
	return std::visit(
	    overloaded{
	        [](bool v) -> Value { return Value{.data = v}; },
	        [](double v) -> Value { return Value{.data = v}; },
	        [](int v) -> Value { return Value{.data = v}; },
	        [&interp](const std::string& v) -> Value {
		        //return Value{.data = String(v.c_str(), interp.get_allocator())};
		        return Value{.data = make_shared_string(interp.get_allocator(), v)};
	        },
	        [](char v) -> Value { return Value{.data = v}; },
	        [](std::monostate) -> Value { return Value{std::monostate{}}; },
	    },
	    lit);
}

static Result<Value> resolve_pattern_path(Interpreter& interp,
                                          const PathPattern& path) {
	const auto& root = path.segments[0];
	auto cur_opt = interp.get_environment()->get(root.lexeme);
	if (!cur_opt.has_value()) {
		return std::unexpected(dara::error::InterpreterError{
		    "undefined symbol '" + root.lexeme + "' in match pattern",
		    root.span});
	}
	Value current = cur_opt.value();

	for (size_t i = 1; i < path.segments.size(); ++i) {
		const auto& seg = path.segments[i];

		auto next_res = std::visit(
		    overloaded{
		        [&](const std::shared_ptr<EnumDef>& enum_def) -> Result<Value> {
			        if (!enum_def) {
				        return std::unexpected(dara::error::InterpreterError{
				            "internal error: null enum definition", seg.span});
			        }
			        auto ord_opt = enum_def->find_ordinal(seg.lexeme);
			        if (!ord_opt.has_value()) {
				        return std::unexpected(dara::error::InterpreterError{
				            "enum '" + enum_def->name + "' has no member '" +
				                seg.lexeme,
				            seg.span});
			        }
			        auto ev = std::allocate_shared<EnumValue>(
			            interp.get_allocator(), enum_def, seg.lexeme,
			            ord_opt.value());
			        return Value{.data = std::move(ev)};
		        },
		        [&](const std::shared_ptr<Class>& cls) -> Result<Value> {
			        if (!cls) {
				        return std::unexpected(dara::error::InterpreterError{
				            "internal error: null class in pattern path",
				            seg.span});
			        }
			        auto prop_res = cls->get(interp, seg.lexeme);
			        if (!prop_res) {
				        return std::unexpected(
				            prop_res.error().enrich_span(seg.span));
			        }
			        return prop_res;
		        },
		        [&](const std::shared_ptr<Instance>& inst) -> Result<Value> {
			        if (!inst) {
				        return std::unexpected(dara::error::InterpreterError{
				            "internal error: null instance in pattern path",
				            seg.span});
			        }
			        auto prop_res = inst->get(interp, seg.lexeme);
			        if (!prop_res) {
				        return std::unexpected(
				            prop_res.error().enrich_span(seg.span));
			        }
			        return prop_res;
		        },
		        [&](const auto&) -> Result<Value> {
			        return std::unexpected(dara::error::InterpreterError{
			            "cannot access member '" + seg.lexeme +
			                "' in match pattern",
			            seg.span});
		        },

		    },
		    current.data);
		if (!next_res) {
			return std::unexpected(next_res.error());
		}
		current = next_res.value();
	}
	return current;
}

Result<bool> match_pattern(Interpreter& interp,
                           const dara::ast::Pattern* pattern,
                           const Value& target,
                           std::shared_ptr<Environment> arm_env) {
	if (pattern == nullptr) {
		return false;
	}

	return std::visit(
	    overloaded{
	        [](const WildcardPattern&) -> Result<bool> { return true; },
	        [&](const VarPattern& p) -> Result<bool> {
		        arm_env->define(p.name.lexeme, target);
		        return true;
	        },
	        [&](const LiteralPattern& p) -> Result<bool> {
		        Value pat_val = literal_to_value(interp, p.value);
		        return target == pat_val;
	        },
	        [&](const PathPattern& p) -> Result<bool> {
		        auto resolved = resolve_pattern_path(interp, p);
		        if (!resolved) {
			        return std::unexpected(resolved.error());
		        }
		        return target == resolved.value();
	        },
	        [&](const TuplePattern& p) -> Result<bool> {
		        const auto* target_tpl =
		            std::get_if<std::shared_ptr<Tuple>>(&target.data);
		        if (target_tpl == nullptr || !(*target_tpl)) {
			        return false;
		        }
		        if ((*target_tpl)->size() != p.elements.size()) {
			        return false;
		        }

		        for (size_t i = 0; i < p.elements.size(); ++i) {
			        auto elem_match = match_pattern(
			            interp, p.elements[i].get(), (**target_tpl)[i],
			            arm_env);
			        if (!elem_match) {
				        return std::unexpected(elem_match.error());
			        }
			        if (!elem_match.value()) {
				        return false;
			        }
		        }
		        return true;
	        },
	    },
	    pattern->value);
}

}  // namespace dara::backend
