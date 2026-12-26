/* interpreter_expr.cpp */

// #pragma once
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>

#include "interpreter.hpp"
// #include "environment.hpp"

#include <cmath>
#include <memory>
#include <numeric>
#include <ranges>
#include <string_view>
#include <typeinfo>
#include <utility>
#include <variant>

#include "callable.hpp"
#include "class.hpp"
#include "controlflow.hpp"
#include "error.hpp"
#include "instance.hpp"
// #include "native_function.hpp"
#include "array.hpp"
#include "builtin.hpp"
#include "enum.hpp"
#include "environment.hpp"
#include "map.hpp"
#include "operator.hpp"
#include "parser.hpp"
#include "pattern.hpp"
#include "string.hpp"
#include "tuple.hpp"
#include "value.hpp"

#define PRINT_LINE() \
	std::cout << "Line: " << __LINE__ << " (in " << __FILE__ << ")" << std::endl

namespace dara::backend {

using namespace dara::lexer;
using namespace dara::ast;

template <class... Ts>
struct overloaded : Ts... {
	using Ts::operator()...;
};

template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

template <typename T>
concept Numeric = std::is_same_v<T, int> || std::is_same_v<T, double>;

namespace {
const String* as_string(const Value& val) noexcept {
	const auto* ptr = std::get_if<std::shared_ptr<const String>>(&val.data);
	return (ptr && *ptr) ? ptr->get() : nullptr;
}

}  // namespace

// helper function
static bool check_inheritance(std::shared_ptr<dara::backend::Class> current,
                              std::shared_ptr<dara::backend::Class> target) {
	if (!current) return false;
	if (current == target) return true;
	for (const auto& mixin : current->mixins) {
		if (check_inheritance(mixin, target)) return true;
	}
	return check_inheritance(current->super, target);
}

static std::optional<std::string_view> infix_op_to_method_name(
    dara::core::InfixOperator op) {
	// 1201
	using Op = dara::core::InfixOperator;
	switch (op) {
		case Op::Add:
			return "operator+";
		case Op::Sub:
			return "operator-";
		case Op::Mul:
			return "operator*";
		case Op::Div:
			return "operator/";
		case Op::Pow:
			return "operator^";
		case Op::Less:
			return "operator<";
		case Op::Greater:
			return "operator>";
		case Op::LessEqual:
			return "operator<=";
		case Op::GreaterEqual:
			return "operator>=";
		case Op::EqualEqual:
			return "operator==";
		case Op::NotEqual:
			return "operator!=";
		case Op::Range:
			return "operator..";
			//		case Op::BitOr:
			//			return "operator|";
		case Op::LShift:
			return "operator<<";
		case Op::RShift:
			return "operator>>";
		default:
			return std::nullopt;
	}
}

/*
Result<Value> Interpreter::invoke_callable(const Value& callee,
                                           const std::vector<Value>& arguments,
                                           const dara::core::Span& span) {
    ///
    //struct SpanGuard {
    //	Interpreter* interpreter;
    //	std::optional<dara::core::Span> prev;
    //	SpanGuard(Interpreter* i, dara::core::Span s)
    //	    : interpreter(i), prev(i->get_last_call_span()) {
    //		interpreter->set_last_call_span(s);
    //	}
    //	~SpanGuard() { interpreter->set_last_call_span(prev); }
    //};
    //SpanGuard guard(this, span);
    ///

    auto guard = this->debug.enter_call(span);

    return std::visit(
        overloaded{
            [&](std::shared_ptr<dara::backend::Callable> callable)
                -> Result<Value> {
                if (arguments.size() != callable->arity() &&
                    callable->arity() != VARIADIC_ARITY) {
                    return std::unexpected(dara::error::InterpreterError{
                        "Expected " + std::to_string(callable->arity()) +
                            " argument but got " +
                            std::to_string(arguments.size()),
                        span});
                }
                ///*
                //struct SpanGuard {
                //    Interpreter* interpreter;
                //    std::optional<dara::core::Span> prev;
                //    SpanGuard(Interpreter* i, dara::core::Span s)
                //        : interpreter(i), prev(i->get_last_call_span()) {
                //        interpreter->set_last_call_span(*prev);
                //    }
                //};
                //SpanGuard gard(this, span);
                ///
                auto call_res = callable->call(*this, arguments);
                if (!call_res) {
                    return std::unexpected(call_res.error().enrich_span(span));
                }
                return call_res;
            },
            [&](std::shared_ptr<dara::backend::Class> cls) -> Result<Value> {
                if (arguments.size() != cls->arity() &&
                    cls->arity() != static_cast<size_t>(-1)) {
                    return std::unexpected(dara::error::InterpreterError{
                        "Expected " + std::to_string(cls->arity()) +
                            " argument but got_ " +
                            std::to_string(arguments.size()),
                        span});
                }
                auto call_res = cls->call(*this, arguments);
                if (!call_res) {
                    return std::unexpected(call_res.error().enrich_span(span));
                }
                return call_res;
            },
            [&](auto&&) -> Result<Value> {
                return std::unexpected(dara::error::InterpreterError(
                    "can only call function and classes", span));
            }

        }  // namespace dara::backend
        ,
        callee.data);
}
*/

/* eval_infix */
Result<Value> Interpreter::eval_infix(InfixOperator op, const Value& lhs_val,
                                      const Value& rhs_val, const Expr* expr) {
	// overload dispatch //
	if (const auto* lhs_inst =
	        std::get_if<std::shared_ptr<dara::backend::Instance>>(
	            &lhs_val.data)) {
		if (*lhs_inst) {
			if (auto method_name = infix_op_to_method_name(op)) {
				auto method_res =
				    (*lhs_inst)->get(*this, std::string(*method_name));
				if (method_res.has_value()) {
					std::vector<Value> args = {rhs_val};
					return invoke_callable(*this, method_res.value(), args,
					                       expr->span);
				}
			}
		}
	}

	return std::visit(
	    overloaded{
	        // Numeric
	        [op, expr, this](const Numeric auto& l,
	                         const Numeric auto& r) -> Result<Value> {
		        switch (op) {
			        case InfixOperator::Add: {
				        return Value{l + r};
			        }
			        case InfixOperator::Sub:
				        return Value{l - r};
			        case InfixOperator::Mul:
				        return Value{l * r};
			        case InfixOperator::Pow:
				        // return Value{static_cast<int>(std::pow(l,
				        // r))};
				        if constexpr (std::is_same_v<std::decay_t<decltype(l)>,
				                                     int> &&
				                      std::is_same_v<std::decay_t<decltype(r)>,
				                                     int>) {
					        return Value{static_cast<int>(std::pow(l, r))};
				        } else {
					        return Value{static_cast<double>(std::pow(l, r))};
				        }
			        case InfixOperator::Div:
				        if (r == 0) {
					        return std::unexpected(
					            dara::error::InterpreterError{
					                "division by zero", expr->span});
				        }
				        return Value{l / r};
			        case InfixOperator::Greater:
				        return Value{l > r};
			        case InfixOperator::GreaterEqual:
				        return Value{l >= r};
			        case InfixOperator::Less:
				        return Value{l < r};
			        case InfixOperator::LessEqual:
				        return Value{l <= r};
			        case InfixOperator::EqualEqual:
				        return Value{l == r};
			        case InfixOperator::NotEqual:
				        return Value{l != r};
			        case InfixOperator::Range:
				        if constexpr (std::is_same_v<std::decay_t<decltype(l)>,
				                                     int> &&
				                      std::is_same_v<std::decay_t<decltype(r)>,
				                                     int>) {
					        return Value{dara::backend::Range{l, r}};
				        } else {
					        return std::unexpected(
					            dara::error::InterpreterError{
					                "Range operands must be "
					                "integers.",
					                expr->span});
				        }
				        // return Value{l != r};
			        default:
				        return std::unexpected(dara::error::InterpreterError{
				            std::format("unsupported operator error. {}",
				                        expr->to_string()),
				            expr->span});
		        }
	        },
	        //[op, expr, this](const String& l,
	        //                 const String& r) -> Result<Value> {
	        [op, expr, this](
	            const std::shared_ptr<const String>& l,
	            const std::shared_ptr<const String>& r) -> Result<Value> {
		        std::string_view lv =
		            l ? std::string_view(*l) : std::string_view{};
		        std::string_view rv =
		            r ? std::string_view(*r) : std::string_view{};
		        switch (op) {
			        case InfixOperator::Add: {
				        //// return Value{l + r};
				        // String res(l, this->alloc);
				        // res += r;
				        // return Value{std::move(res)};
				        String res(this->alloc);
				        res.reserve(lv.size() + rv.size());
				        res.append(lv);
				        res.append(rv);
				        return Value{.data = make_shared_string(
				                         this->alloc, std::move(res))};
			        }
			        case InfixOperator::EqualEqual:
				        // return Value{l == r};
				        return Value{lv == rv};
			        case InfixOperator::NotEqual:
				        // return Value{l != r};
				        return Value{lv != rv};
			        default:
				        return std::unexpected(dara::error::InterpreterError{
				            "unsupported operator for strings", expr->span});
		        }
	        },
	        [op, expr](
	            std::shared_ptr<dara::backend::Instance> l,
	            std::shared_ptr<dara::backend::Instance> r) -> Result<Value> {
		        // return Value{.data = true};
		        if (op == InfixOperator::EqualEqual) {
			        return Value{.data = (l == r)};
		        }
		        if (op == InfixOperator::StrictEqual) {
			        return Value{.data = (l == r)};
		        }
		        return std::unexpected(dara::error::InterpreterError{
		            "unsupported oerator", expr->span});
	        },
	        [op, expr](
	            std::shared_ptr<dara::backend::Instance> l,
	            std::shared_ptr<dara::backend::Class> r) -> Result<Value> {
		        if (op == InfixOperator::Is) {
			        return Value{.data = check_inheritance(l->get_class(), r)};
		        }
		        if (op == InfixOperator::StrictEqual) {
			        return Value{.data = (l->get_class() == r)};
		        }
		        if (op == InfixOperator::EqualEqual) {
			        return Value{.data = true};
		        }

		        // return Value{.data = false};
		        return std::unexpected(
		            dara::error::InterpreterError{"unsupported operator"});
	        },

	        // char + any //
	        [op, expr, this](const char l, const char r) -> Result<Value> {
		        if (op == InfixOperator::Add) {
			        // std::string r_str = dara::backend::to_string(Value{r});
			        // std::string l_str = dara::backend::to_string(Value{l});
			        //// String str_l = std::basic_string(l, this->alloc);
			        // String res(l_str + r_str, this->alloc);
			        //// res += l;
			        // return Value{std::move(res)};
			        const char buf[2] = {l, r};
			        return Value{.data = make_shared_string(
			                         this->alloc, std::string_view(buf, 2))};
		        }
		        return std::unexpected(dara::error::InterpreterError{
		            "unsupported oprator", expr->span});
	        },
	        [op, expr, this](const char l,
	                         const Numeric auto& r) -> Result<Value> {
		        switch (op) {
			        case InfixOperator::Add: {
				        // std::string l_str =
				        // dara::backend::to_string(Value{l}); String res(l_str,
				        // this->alloc); res +=
				        // dara::backend::to_string(Value{r}); return
				        // Value{std::move(res)};
				        std::string r_str = dara::backend::to_string(Value{r});
				        String res(this->alloc);
				        res.reserve(1 + r_str.size());
				        res.push_back(l);
				        res.append(r_str);
				        return Value{.data = make_shared_string(
				                         this->alloc, std::move(res))};
			        }
			        case InfixOperator::EqualEqual:
			        case InfixOperator::StrictEqual:
				        return Value{false};
			        case InfixOperator::NotEqual:
				        return Value{true};
			        default:
				        return std::unexpected(dara::error::InterpreterError{
				            "unsupported operator for string and "
				            "integer"});
		        }
	        },
	        [op, expr, this](const Numeric auto& l,
	                         // const std::string& r) -> Result<Value> {
	                         const char r) -> Result<Value> {
		        switch (op) {
			        case InfixOperator::Add: {
				        // std::string r_str =
				        // dara::backend::to_string(Value{r}); std::string l_str
				        // = dara::backend::to_string(Value{l}); String
				        // res(l_str, this->alloc); res += r_str; return
				        // Value{std::move(res)};
				        std::string l_str = dara::backend::to_string(Value{l});
				        String res(this->alloc);
				        res.reserve(l_str.size() + 1);
				        res.append(l_str);
				        res.push_back(r);
				        return Value{.data = make_shared_string(
				                         this->alloc, std::move(res))};
			        }
			        case InfixOperator::EqualEqual:
			        case InfixOperator::StrictEqual:
				        return Value{false};
			        case InfixOperator::NotEqual:
				        return Value{true};
			        default:
				        return std::unexpected(dara::error::InterpreterError{
				            "unsupported operator for integer and "
				            "string"});
		        }
	        },
	        //[op, expr, this](const String& l, const auto& r) -> Result<Value>
	        //{
	        [op, expr, this](const std::shared_ptr<const String>& l,
	                         const auto& r) -> Result<Value> {
		        if (op == InfixOperator::Add) {
			        if constexpr (std::is_same_v<std::decay_t<decltype(r)>,
			                                     std::monostate>) {
				        return std::unexpected(dara::error::InterpreterError{
				            "cannot concatenate string and nil", expr->span});
			        }
			        std::string_view lv =
			            l ? std::string_view(*l) : std::string_view{};
			        std::string r_str = dara::backend::to_string(Value{r});
			        // String res(l, this->alloc);
			        // res += r_str;
			        // return Value{std::move(res)};
			        String res(this->alloc);
			        res.reserve(lv.size() + r_str.size());
			        res.append(lv);
			        res.append(r_str);
			        return Value{.data = make_shared_string(this->alloc,
			                                                std::move(res))};
		        }
		        if (op == InfixOperator::Is ||
		            op == InfixOperator::EqualEqual ||
		            op == InfixOperator::StrictEqual) {
			        return Value{.data = false};
			        // return Value{.data = true};
		        }
		        if (op == InfixOperator::NotEqual) {
			        return Value{.data = true};
		        }
		        return std::unexpected(dara::error::InterpreterError{
		            "unsupported oprator", expr->span});
	        },

	        //[op, expr, this](const auto& l, const String& r) -> Result<Value>
	        //{
	        [op, expr, this](
	            const auto& l,
	            const std::shared_ptr<const String>& r) -> Result<Value> {
		        if (op == InfixOperator::Add) {
			        if constexpr (std::is_same_v<std::decay_t<decltype(l)>,
			                                     std::monostate>) {
				        return std::unexpected(dara::error::InterpreterError{
				            "cannot cocatenate nill and string", expr->span});
			        }
			        std::string l_str = dara::backend::to_string(Value{l});
			        // String res(l_str, this->alloc);
			        // res += r;
			        // return Value{std::move(res)};
			        std::string_view rv =
			            r ? std::string_view(*r) : std::string_view{};
			        String res(this->alloc);
			        res.reserve(l_str.size() + rv.size());
			        res.append(l_str);
			        res.append(rv);
			        return Value{.data = make_shared_string(this->alloc,
			                                                std::move(res))};
		        }
		        if (op == InfixOperator::Is ||
		            op == InfixOperator::EqualEqual ||
		            op == InfixOperator::StrictEqual) {
			        return Value{.data = false};
		        }
		        if (op == InfixOperator::NotEqual) {
			        return Value{.data = true};
		        }
		        return std::unexpected(dara::error::InterpreterError{
		            "unsupported oprator", expr->span});
	        },

	        [op, expr](
	            std::shared_ptr<dara::backend::EnumValue> l,
	            std::shared_ptr<dara::backend::EnumValue> r) -> Result<Value> {
		        bool same = (l && r) && (l->def == r->def) &&
		                    (l->ordinal == r->ordinal);
		        if (op == InfixOperator::EqualEqual ||
		            op == InfixOperator::StrictEqual) {
			        return Value{.data = same};
		        }
		        if (op == InfixOperator::NotEqual) {
			        return Value{.data = !same};
		        }
		        return std::unexpected(dara::error::InterpreterError{
		            "unsupported operator for enum", expr->span});
	        },
	        [op, expr](
	            std::shared_ptr<dara::backend::EnumValue> l,
	            std::shared_ptr<dara::backend::EnumDef> r) -> Result<Value> {
		        if (op == InfixOperator::Is) {
			        return Value{.data = (l && r && l->def == r)};
		        }
		        return std::unexpected(dara::error::InterpreterError{
		            "unsupported operator for enum", expr->span});
	        },

	        //[op, expr](const auto&, const auto& r_val) ->
	        // Result<Value> {
	        /*
	        [op, expr](const auto&, const auto&) -> Result<Value> {
	            //
	            if (op == InfixOperator::Is) {
	                return Value{.data = false};
	            }
	            if (op == InfixOperator::EqualEqual ||
	                op == InfixOperator::StrictEqual) {
	                return Value{.data = false};
	            }
	            if (op == InfixOperator::NotEqual) {
	                return Value{.data = true};
	            }
	            return std::unexpected(dara::error::InterpreterError{
	                "type mismatch in binary operation"});
	        }
	        */
	        [op, expr, &lhs_val, &rhs_val](const auto&,
	                                       const auto&) -> Result<Value> {
		        if (op == InfixOperator::Is) {
			        return Value{.data = false};
		        }

		        if (op == InfixOperator::EqualEqual ||
		            op == InfixOperator::StrictEqual) {
			        bool is_equal = (lhs_val == rhs_val);
			        return Value{.data = is_equal};
		        }
		        if (op == InfixOperator::NotEqual) {
			        bool is_not_equal = !(lhs_val == rhs_val);
			        return Value{.data = is_not_equal};
		        }
		        return std::unexpected(dara::error::InterpreterError{
		            "type mismatch in binary operation", expr->span});
	        }},
	    lhs_val.data, rhs_val.data);
}

/* eval_prefix */
Result<Value> Interpreter::eval_prefix(PrefixOperator op, const Value& rhs_val,
                                       const Expr* expr) {
	if (op == PrefixOperator::Not) {
		return Value{!is_truthy(rhs_val)};
	}

	return std::visit(
	    overloaded{[op, expr](const Numeric auto& r) -> Result<Value> {
		               switch (op) {
			               case PrefixOperator::Neg:
				               return Value{-r};
			               case PrefixOperator::Pos:
				               return Value{+r};
			               default:
				               return std::unexpected(
				                   dara::error::InterpreterError{
				                       "[ pre] unsupported operator error."});
				               //"[ pre] unsupported operator error.",
				               // expr->line, expr->col});
		               }
	               },
	               [expr](const auto&) -> Result<Value> {
		               return std::unexpected(dara::error::InterpreterError{
		                   "type mismatch in prefix operation"});
		               // dara::error::InterpreterError{"type mismatch in
		               // prefix operation", expr->line, expr->col});
	               }},
	    rhs_val.data);
}

// __eval_postfix__
Result<Value> Interpreter::eval_postfix(PostfixOperator op,
                                        const Value& lhs_val,
                                        const Expr* expr) {
	return std::visit(
	    overloaded{
	        [op, expr, this](int l) -> Result<Value> {
		        switch (op) {
				        /*
				       case PostfixOperator::Inc:
				           return Value{l};
				       case PostfixOperator::Dec:
				           return Value{l};
				        */
			        case PostfixOperator::Fac:
				        if (l < 0) {
					        return std::unexpected(
					            dara::error::InterpreterError{
					                .message = "factorial of negative number",
					                .span = expr->span,  //  短く書ける
					                //.actual =
					                //    std::nullopt  //
					                //    無理にcharにしない
					            });
					        // return std::unexpected(
					        //     dara::error::InterpreterError{
					        //         "factorial of negative number",
					        //         // expr->line, expr->col});
					        //         Span{expr->span.start,
					        //         expr->span.end}, l + '0'});
				        }
				        return Value{this->factorial(l)};
			        default:
				        return std::unexpected(dara::error::InterpreterError{
				            .message = "[post] unsupported "
				                       "operator error.",
				            .span = expr->span,
				            //.actual = std::nullopt
				        });

				        // return
				        // std::unexpected(dara::error::InterpreterError{
				        //     "[post] unsupported operator error.",
				        //     Span{expr->span.start, expr->span.end}, l
				        //     + '0'});
		        }
	        },
	        [expr](const auto& actual) -> Result<Value> {
		        return std::unexpected(dara::error::InterpreterError{
		            .message = "type mismatch in postfix operation "
		                       "(expected integer)",
		            .span = expr->span,
		            //.actual = std::nullopt  // 🌟 ここもnulloptでOK！
		        });

		        // return std::unexpected(dara::error::InterpreterError{
		        //     "type mismatch in postfix operation",
		        //     Span{expr->span.start, expr->span.end}, actual});
		        //     //***
		        //  expr->line,
		        //   xpr->col});
	        }},
	    lhs_val.data);
}

// __visit_expr__
Result<Value> Interpreter::visit_expr(const Expr* expr) {
	if (!expr) {
		//  エラーになったノードの start が何を持っているか確認！
		std::cout << "[DEBUG] Error Node Span Start: " << expr->span.start
		          << "[DEBUG] Error Node Span end: " << expr->span.end
		          << std::endl;
	}

	return std::visit(
	    overloaded{
	        [](const BoolExpr& e) -> Result<Value> { return Value{e.value}; },
	        [](const NilExpr&) -> Result<Value> {
		        return Value{std::monostate{}};
	        },
	        [](const DoubleExpr& e) -> Result<Value> { return Value{e.value}; },
	        [](const IntExpr& e) -> Result<Value> { return Value{e.value}; },
	        [this, expr](const ThisExpr& e) -> Result<Value> {
		        auto this_opt = this->env->get("this");
		        if (!this_opt.has_value()) {
			        return std::unexpected(dara::error::InterpreterError{
			            .message = "cannot use 'this' outside of a method",
			            .span = expr->span});
		        }
		        return this->env->get("this").value();
	        },

	        [this](const StringExpr& e) -> Result<Value> {
		        // return Value{e.value};
		        // return Value{String(e.value.c_str(), this->alloc)};
		        return Value{.data = make_shared_string(this->alloc, e.value)};
	        },
	        [](const CharExpr& e) -> Result<Value> { return Value{e.value}; },
	        [this](const FunctionExpr& e) -> Result<Value> {
		        std::shared_ptr<Environment> current_env = this->env;
		        // auto function =
		        // std::make_shared<dara::backend::Function>(
		        auto function = std::allocate_shared<dara::backend::Function>(
		            this->alloc, &e, current_env);  //(*)

		        return Value{function};
	        },
	        // PMR
	        [this, expr](const ArrayExpr& e) -> Result<Value> {
		        Array evaluated_elements(this->alloc);

		        for (const auto& elem : e.elements) {
			        auto evaluated_val = this->visit_expr(elem.get());
			        if (!evaluated_val) {
				        return std::unexpected(evaluated_val.error());
			        }

			        evaluated_elements.push_back(evaluated_val.value());
		        }
		        auto array_ptr = std::allocate_shared<Array>(
		            this->alloc, std::move(evaluated_elements));

		        return Value{std::move(array_ptr)};
	        },
	        [this, expr](const TupleExpr& tpl_expr) -> Result<Value> {
		        std::pmr::vector<Value> elements(this->alloc);
		        elements.reserve(tpl_expr.elements.size());

		        for (const auto& elem_expr : tpl_expr.elements) {
			        auto val_res = this->visit_expr(elem_expr.get());
			        if (!val_res) {
				        return std::unexpected(val_res.error());
			        }
			        Value cloned_val =
			            this->ensure_value_semantics(val_res.value());
			        elements.push_back(std::move(cloned_val));
		        }

		        auto tpl_ptr = std::allocate_shared<dara::backend::Tuple>(
		            this->alloc, std::move(elements));

		        return Value{.data = std::move(tpl_ptr)};
	        },
	        [this, expr](const MapExpr& e) -> Result<Value> {
		        auto map_obj = std::allocate_shared<Map>(this->alloc);

		        for (const auto& pair : e.elements) {
			        auto val_res = this->visit_expr(pair.second.get());
			        if (!val_res) {
				        return std::unexpected(val_res.error());
			        }
			        // std::pmr::string pmr_key(pair.first.c_str(),
			        // this->alloc);
			        //(*map_obj)[pmr_key] = val_res.value();
			        map_obj->insert_or_assign(String(pair.first, this->alloc),
			                                  val_res.value());
		        }

		        return Value{.data = map_obj};
	        },
	        // __visit_expr__IndexExpr__
	        [this, expr](const IndexExpr& e) -> Result<Value> {
		        auto target_res = this->visit_expr(e.target.get());
		        if (!target_res) {
			        return std::unexpected(target_res.error());
		        }
		        auto index_res = this->visit_expr(e.index.get());
		        if (!index_res) {
			        return std::unexpected(index_res.error());
		        }

		        const Value& target_val = target_res.value();
		        const Value& index_val = index_res.value();

		        if (auto* arr_ptr =
		                std::get_if<std::shared_ptr<Array>>(&target_val.data)) {
			        //
			        Array* raw_array = (*arr_ptr).get();
			        const auto* index_ptr =
			            std::get_if<int>(&index_res.value().data);
			        if (!index_ptr) {
				        return std::unexpected(dara::error::InterpreterError{
				            "Array index must be integer"});
			        }
			        int index = *index_ptr;
			        int arr_size = static_cast<int>(raw_array->size());

			        if (index < 0 || index >= arr_size) {
				        return std::unexpected(dara::error::InterpreterError{
				            "Array index out of bounds: " +
				                std::to_string(index) + " (size is " +
				                std::to_string(arr_size) + ")",
				            expr->span});
			        }
			        return (*raw_array)[index];
		        }
		        if (auto* map_ptr =
		                std::get_if<std::shared_ptr<Map>>(&target_val.data)) {
			        // const auto* key_str =
			        // std::get_if<String>(&index_val.data);
			        const auto* key_str = as_string(index_val);
			        if (!key_str) {
				        return std::unexpected(dara::error::InterpreterError(
				            "Map keys must be strings"));
			        }
			        if (!*map_ptr) {
				        return std::unexpected(
				            dara::error::InterpreterError("Map is null"));
			        }
			        auto map_obj = *map_ptr;
			        // auto it = map_obj->find(*key_str);
			        auto it = map_obj->                          // 1223
			                  find(std::string_view(*key_str));  //(***)
			        if (it != map_obj->end()) {
				        return it->second;
			        } else {
				        return std::unexpected(dara::error::InterpreterError(
				            "key '" + std::string(key_str->c_str()) +
				            "' not found"));
			        }
		        }
		        // __visit_expr__IndexExpr__tpl__
		        if (auto* tpl_ptr =
		                std::get_if<std::shared_ptr<dara::backend::Tuple>>(
		                    &target_val.data)) {
			        auto idx_res = this->visit_expr(e.index.get());
			        if (!idx_res) {
				        return std::unexpected(idx_res.error());
			        }
			        Value idx_val = idx_res.value();
			        auto* raw_idx = std::get_if<int>(&idx_val.data);
			        if (raw_idx == nullptr) {
				        return std::unexpected(dara::error::InterpreterError(
				            "tuple index must be an interger", e.index->span));
			        }

			        int index = *raw_idx;
			        int size = static_cast<int>((*tpl_ptr)->size());

			        if (index < 0) {
				        index += size;
			        }
			        if (index < 0 || index >= size) {
				        return std::unexpected(dara::error::InterpreterError(
				            "tuple index out of bounds", e.index->span));
			        }
			        return (**tpl_ptr)[static_cast<size_t>(index)];
		        }

		        return std::unexpected(dara::error::InterpreterError(
		            "only arrays, maps and tuple can be indexed", expr->span));
	        },
	        //__visit_expr__VarExpr__
	        [this, expr](const VarExpr& e) -> Result<Value> {
		        // auto val_opt = this->env.get(e.name);
		        auto val_opt = this->env.get()->get(e.name.lexeme);
		        if (!val_opt) {
			        // PRINT_LINE();
			        return std::unexpected(dara::error::InterpreterError{
			            .message = "undefined variable '" + e.name.lexeme + "'",
			            .span = e.name.span,
			        });
		        }
		        return Value{val_opt.value()};
	        },
	        [this, expr](const CallExpr& e) -> Result<Value> {
		        auto val_opt = this->visit_expr(e.callee.get());
		        if (!val_opt) {
			        return std::unexpected(val_opt.error());
		        }
		        std::vector<Value> arguments;
		        arguments.reserve(e.arguments.size());
		        for (const auto& arg_expr : e.arguments) {
			        auto arg_res = this->visit_expr(arg_expr.get());
			        if (!arg_res) {
				        return std::unexpected(arg_res.error());
			        }
			        arguments.push_back(arg_res.value());
		        }
		        return invoke_callable(*this, val_opt.value(), arguments,
		                               expr->span);
	        },
	        /*
	        //__vist_expr__CallExpr__
	        [this, expr](const CallExpr& e) -> Result<Value> {
	            auto val_opt = this->visit_expr(e.callee.get());

	            if (!val_opt) {
	                return std::unexpected(val_opt.error());
	            }
	            Value callee = val_opt.value();
	            std::vector<Value> arguments;
	            // Array arguments;
	            for (const auto& arg_expr : e.arguments) {
	                auto arg_res = this->visit_expr(arg_expr.get());
	                if (!arg_res) return std::unexpected(arg_res.error());
	                arguments.push_back(arg_res.value());  //(A)
	            }
	            return std::visit(
	                overloaded{
	                    //__visit__CallExpr__Callable__
	                    [&, expr](
	                        std::shared_ptr<dara::backend::Callable> callable)
	                        -> Result<Value> {
	                        // if (callable->arity() != -1) {
	                        if (arguments.size() != callable->arity() &&
	                            // callable->arity() != -1) {
	                            callable->arity() != VARIADIC_ARITY) {
	                            return std::unexpected(
	                                dara::error::InterpreterError{
	                                    "Expected " +
	                                        std::to_string(callable->arity()) +
	                                        " argument but got " +
	                                        std::to_string(arguments.size()) +
	                                        " in __visit__CallExpr__Callable__",
	                                    expr->span});
	                        }
	                        // SpanGuard
	                        struct SpanGuard {
	                            Interpreter* interpreter;
	                            std::optional<dara::core::Span> prev;
	                            SpanGuard(Interpreter* i, dara::core::Span s)
	                                : interpreter(i),

	                                  prev(i->get_last_call_span()) {
	                                interpreter->set_last_call_span(s);
	                            }
	                            ~SpanGuard() {
	                                // if (prev.has_value()) {
	                                interpreter->set_last_call_span(*prev);
	                                //}
	                            }
	                        };
	                        this->set_last_call_span(expr->span);
	                        auto call_res = callable->call(*this, arguments);
	                        if (!call_res) {
	                            return std::unexpected(
	                                call_res.error().enrich_span(expr->span));
	                        }
	                        return call_res;
	                    },
	                    //__visit__CallExpr__Class__
	                    [&, expr](std::shared_ptr<dara::backend::Class> cls)
	                        -> Result<Value> {
	                        // 1029
	                        if (arguments.size() != cls->arity() &&
	                            cls->arity() != static_cast<size_t>(-1)) {
	                            return std::unexpected(
	                                dara::error::InterpreterError{
	                                    "Expected " +
	                                        std::to_string(cls->arity()) +
	                                        " argument but got " +
	                                        std::to_string(arguments.size()) +
	                                        ".",
	                                    expr->span});
	                        }

	                        auto call_res = cls->call(*this, arguments);
	                        if (!call_res) {
	                            return std::unexpected(
	                                call_res.error().enrich_span(expr->span));
	                        }
	                        return call_res;
	                    },
	                    [&](auto&&) -> Result<Value> {
	                        return std::unexpected(
	                            dara::error::InterpreterError(
	                                "Can only call function and "
	                                "classes",
	                                expr->span));
	                    }},
	                callee.data);
	        },
	        */

	        // __visit_expr__GetExpr__
	        [this, expr](const GetExpr& e) -> Result<Value> {
		        // object.methodのうちまず"object"の方を評価する
		        auto obj_res = this->visit_expr(e.object.get());
		        if (!obj_res) {
			        return std::unexpected(obj_res.error());
		        }
		        //// 左のnodeを作成終了
		        //Value obj = obj_res.value();
                const Value& obj = obj_res.value();

		        // object.methodのうち"method"の方を評価する。実質は既に登録されていないか"探す
		        // nodeのdataが1. instance 2. class, 3. それ以外
		        // 見つかったらmethodの名前を使ってgetし、環境に登録していあるValueをそのまま帰す
		        return std::visit(
		            overloaded{
		                // 1.
		                // インスタンスに対するプロパティ/メソッドアクセス
		                // __visit_expr__GetExpr__Instance__
		                [&](std::shared_ptr<dara::backend::Instance> instance)
		                    -> Result<Value> {
			                auto inst_res = instance->get(*this, e.name.lexeme);
			                if (!inst_res) {
				                return std::unexpected(
				                    inst_res.error().enrich_span(e.name.span));
			                }
			                return inst_res;
		                },
		                //  2.
		                //  クラスに対するスタティックメソッドアクセス
		                // (Person.new など)
		                // __visit_expr__GetExpr__Class__
		                [&](std::shared_ptr<dara::backend::Class> cls)
		                    -> Result<Value> {
			                auto cls_res = cls->get(*this, e.name.lexeme);
			                if (!cls_res) {
				                auto cls_err = cls_res.error();
				                cls_err.span = expr->span;
				                return std::unexpected(cls_err);
			                }
			                return cls_res;
		                },
		                // __visit_expr__GetExpr__Tuple__
		                [&](std::shared_ptr<Tuple> tuple) -> Result<Value> {
			                return dara::backend::get_tuple_property(
			                    *this, tuple, e.name);
		                },
		                // __visit_expr__GetExpr__Array__
		                [&](std::shared_ptr<Array> array) -> Result<Value> {
			                return dara::backend::get_array_property(
			                    *this, array, e.name);
		                },
		                // __visit_expr__GetExpr__Map__
		                [&](std::shared_ptr<Map> map) -> Result<Value> {
			                return dara::backend::get_map_property(*this, map,
			                                                       e.name);
		                },
		                // __visit_expr__GetExpr__String__
		                //[&](String str) -> Result<Value> {
		                [&](const std::shared_ptr<const String>& str)
		                    -> Result<Value> {
			                return dara::backend::get_string_property(
			                    *this, str, e.name);
		                },
		                [&](std::shared_ptr<EnumDef> enum_def)
		                    -> Result<Value> {
			                auto ord_opt =
			                    enum_def->find_ordinal(e.name.lexeme);
			                if (!ord_opt.has_value()) {
				                return std::unexpected(
				                    dara::error::InterpreterError(
				                        "enum '" + enum_def->name +
				                            "' has no member '" +
				                            e.name.lexeme + "'",
				                        e.name.span));
			                }
			                auto ev = std::allocate_shared<EnumValue>(
			                    this->alloc, enum_def, e.name.lexeme,
			                    ord_opt.value());
			                return Value{ev};
		                },
		                [&](std::shared_ptr<EnumValue> enum_val)
		                    -> Result<Value> {
			                if (e.name.lexeme == "name") {
				                // return Value{String(enum_val->name.c_str(),
				                //                     this->alloc)};
				                return Value{.data = make_shared_string(
				                                 this->alloc, enum_val->name)};
			                }
			                if (e.name.lexeme == "ordinal") {
				                return Value{enum_val->ordinal};
			                }
			                return std::unexpected(
			                    dara::error::InterpreterError(
			                        "enum value '" + enum_val->def->name + "." +
			                            enum_val->name + "' has no property '" +
			                            e.name.lexeme,
			                        e.name.span));
		                },

		                // 3. それ以外の型にはドットアクセス不可
		                //[&](auto&&) -> Result<Value> {
		                [&](const auto&) -> Result<Value> {
			                return std::unexpected(
			                    dara::error::InterpreterError(
			                        "only instances and classes have "
			                        "properties.",
			                        expr->span));
		                }},
		            obj.data);
	        },

	        [this, expr](const InfixOpExpr& e) -> Result<Value> {
		        auto lhs_res = this->visit_expr(e.lhs.get());
		        if (!lhs_res) return std::unexpected(lhs_res.error());

		        auto rhs_res = this->visit_expr(e.rhs.get());
		        if (!rhs_res) return std::unexpected(rhs_res.error());

		        return this->eval_infix(e.op, lhs_res.value(), rhs_res.value(),
		                                expr);
	        },
	        [this, expr](const LogicalOpExpr& e) -> Result<Value> {
		        auto lhs_res = this->visit_expr(e.lhs.get());
		        if (!lhs_res) return lhs_res;

		        if (e.op == LogicalOperator::Or) {
			        if (Interpreter::is_truthy(lhs_res.value())) {
				        return lhs_res;
			        }
		        } else {  // LogicalOperator::And
			        if (!Interpreter::is_truthy(lhs_res.value())) {
				        return lhs_res;
			        }
		        }

		        // return std::visit(*this, expr.)
		        return this->visit_expr(e.rhs.get());
	        },

	        //},
	        [this, expr](const PrefixOpExpr& e) -> Result<Value> {
		        auto rhs_res = this->visit_expr(e.rhs.get());
		        if (!rhs_res) return std::unexpected(rhs_res.error());

		        return this->eval_prefix(e.op, rhs_res.value(), expr);
	        },
	        [this, expr](const PostfixOpExpr& e) -> Result<Value> {
		        auto lhs_res = this->visit_expr(e.lhs.get());
		        if (!lhs_res) return std::unexpected(lhs_res.error());

		        return this->eval_postfix(e.op, lhs_res.value(), expr);
	        },
	        [this, expr](const MatchExpr& e) -> Result<Value> {
		        auto target_res = this->visit_expr(e.target.get());
		        if (!target_res) {
			        return std::unexpected(target_res.error());
		        }
		        const Value& target_val = target_res.value();

		        for (const auto& arm : e.arms) {
			        auto arm_env = std::allocate_shared<Environment>(
			            this->alloc, this->env);
			        auto matched = match_pattern(*this, arm.pattern.get(),
			                                     target_val, arm_env);
			        if (!matched) {
				        return std::unexpected(matched.error());
			        }
			        if (!matched.value()) {
				        continue;
			        }
			        EnvironmentGuard guard(this, arm_env);

			        if (arm.guard != nullptr) {
				        auto guard_res = this->visit_expr(arm.guard.get());
				        if (!guard_res) {
					        return std::unexpected(guard_res.error());
				        }
				        if (!this->is_truthy(guard_res.value())) {
					        continue;
				        }
			        }
			        return this->visit_expr(arm.body.get());
		        }
		        return std::unexpected(dara::error::InterpreterError{
		            "non-exhaustive match expression", expr->span});
	        },

	        [expr](const auto&) -> Result<Value> {
		        return std::unexpected(dara::error::InterpreterError{
		            .message = "unimplemented expression evaluation",
		            .span = expr->span,
		            //.actual = std::nullopt
		        });
	        },
	    },
	    expr->value);
}

// helper function
int Interpreter::factorial(int n) {
	if (n <= 1) return 1;
	auto rng = std::views::iota(1, n + 1);
	return std::accumulate(rng.begin(), rng.end(), 1LL, std::multiplies<int>());
}

}  // namespace dara::backend
