/* tubple.cpp */
#include "tuple.hpp"

#include <algorithm>
#include <chrono>
#include <format>
#include <memory>
#include <memory_resource>

#include "ast.hpp"
#include "callable.hpp"
#include "error.hpp"
#include "interpreter.hpp"
#include "value.hpp"

#define PRINT_LINE() \
	std::cout << "Line: " << __LINE__ << " (in " << __FILE__ << ")" << std::endl

using String = std::pmr::string;

template <class... Ts>
struct overloaded : Ts... {
	using Ts::operator()...;
};
template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

namespace dara::backend {

using namespace dara::ast;

std::expected<Value, dara::error::InterpreterError> get_tuple_property(
    Interpreter& interpreter, const std::shared_ptr<Tuple> tpl,
    const dara::ast::Identifier& name) {
	const auto& alloc = interpreter.get_allocator();
	const std::string& prop = name.lexeme;
	if (!tpl) {
		return std::unexpected(dara::error::InterpreterError(
		    "internal error: null tuple pointer", name.span));
	}

	if (prop == "fst") {
		// if (tpl->empty()) {
		if (tpl->size() < 1) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'first' on an empty tuple", name.span));
		}
		return (*tpl)[0];
	}
	if (prop == "snd") {
		// if (tpl->empty()) {
		if (tpl->size() < 2) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'second' on an empty tuple", name.span));
		}
		return (*tpl)[1];
	}
	if (prop == "thd") {
		if (tpl->size() < 3) {
			// if (tpl->empty()) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'third' on an empty tuple", name.span));
		}
		return (*tpl)[2];
	}
	if (prop == "fth") {
		// if (tpl->empty()) {
		if (tpl->size() < 4) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'fourth' on an empty tuple", name.span));
		}
		return (*tpl)[3];
	}
	if (prop == "fif") {
		// if (tpl->empty()) {
		if (tpl->size() < 5) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'fifth' on an empty tuple", name.span));
		}
		return (*tpl)[4];
	}
	if (prop == "six") {
		// if (tpl->empty()) {
		if (tpl->size() < 6) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'sixth' on an empty tuple", name.span));
		}
		return (*tpl)[5];
	}
	if (prop == "sev") {
		// if (tpl->empty()) {
		if (tpl->size() < 7) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'seventh' on an empty tuple", name.span));
		}
		return (*tpl)[6];
	}
	if (prop == "eit") {
		if (tpl->size() < 8) {
			// if (tpl->empty()) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'eighth' on an empty tuple", name.span));
		}
		return (*tpl)[7];
	}
	if (prop == "nin") {
		if (tpl->size() < 9) {
			// if (tpl->empty()) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'ninth' on an empty tuple", name.span));
		}
		return (*tpl)[8];
	}
	if (prop == "ten") {
		if (tpl->size() < 10) {
			// if (tpl->empty()) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'tenth' on an empty tuple", name.span));
		}
		return (*tpl)[9];
	}
	if (prop == "end") {
		if (tpl->empty()) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'end' on an empty tuple", name.span));
		}
		size_t last_index = tpl->size() - 1;
		return (*tpl)[last_index];
	}
	if (prop == "x") {
		// if (tpl->empty()) {
		if (tpl->size() < 1) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'x' on an empty tuple", name.span));
		}
		return (*tpl)[0];
	}
	if (prop == "y") {
		// if (tpl->empty()) {
		if (tpl->size() < 2) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'y' on an empty tuple", name.span));
		}
		return (*tpl)[1];
	}
	if (prop == "z") {
		// if (tpl->empty()) {
		if (tpl->size() < 3) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'z' on an empty tuple", name.span));
		}
		return (*tpl)[2];
	}
	if (prop == "left") {
		// if (tpl->empty()) {
		if (tpl->size() < 1) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'left' on an empty tuple", name.span));
		}
		return (*tpl)[0];
	}
	if (prop == "right") {
		// if (tpl->empty()) {
		if (tpl->size() < 2) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'right' on an empty tuple", name.span));
		}
		return (*tpl)[1];
	}
	if (prop == "key") {
		// if (tpl->empty()) {
		if (tpl->size() < 1) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'first' on an empty tuple", name.span));
		}
		return (*tpl)[0];
	}
	if (prop == "value") {
		// if (tpl->empty()) {
		if (tpl->size() < 2) {
			return std::unexpected(dara::error::InterpreterError(
			    "cannot access 'right' on an empty tuple", name.span));
		}
		return (*tpl)[1];
	}

	if (prop == "size") {
		auto fn = std::allocate_shared<BuiltinTupleSize>(alloc, tpl);
		return Value{.data = std::static_pointer_cast<Callable>(fn)};
	}

	if (prop == "empty") {
		auto fn = std::allocate_shared<BuiltinTupleEmpty>(alloc, tpl);
		return Value{.data = std::static_pointer_cast<Callable>(fn)};
	}

	// __contains__
	if (prop == "contains") {
		auto fn = std::allocate_shared<BuiltinTupleContains>(alloc, tpl);
		return Value{.data = std::static_pointer_cast<Callable>(fn)};
	}
	// __index_of__
	if (prop == "index_of") {
		auto fn = std::allocate_shared<BuiltinTupleIndexOf>(alloc, tpl);
		return Value{.data = std::static_pointer_cast<Callable>(fn)};
	}

	if (prop == "to_array") {
		auto fn = std::allocate_shared<BuiltinTupleToArray>(alloc, tpl);
		return Value{.data = std::static_pointer_cast<Callable>(fn)};
	}

	/*
	std::expected<Value, dara::error::InterpreterError>
	BuiltinTupleSize::call( Interpreter & interpreter, const
	std::vector<Value>& arguments) { if (!arguments.empty()) { return
	std::unexpected(dara::error::InterpreterError( "size() expects exactly 0
	argument"));
	    }

	    return Value{.data = static_cast<int>(this->tuple->size())};
	}
	*/
	return std::unexpected(dara::error::InterpreterError(
	    "undefined property or method '" + prop + "' on tuple", name.span));
}

std::expected<Value, dara::error::InterpreterError> BuiltinTupleSize::call(
    Interpreter&, const std::vector<Value>& arguments) {
	//
	if (!arguments.empty()) {
		return std::unexpected(dara::error::InterpreterError(
		    "tuple.size() expects exactly 0 arguments"));
	}
	int tuple_size = static_cast<int>(this->tuple->size());
	return Value{.data = tuple_size};
}

std::expected<Value, dara::error::InterpreterError> BuiltinTupleEmpty::call(
    Interpreter&, const std::vector<Value>& arguments) {
	//
	if (!arguments.empty()) {
		return std::unexpected(dara::error::InterpreterError(
		    "tuple.empty() expects exactly 0 arguments"));
	}
	bool is_empty = this->tuple->empty();
	return Value{.data = is_empty};
}

std::expected<Value, dara::error::InterpreterError> BuiltinTupleContains::call(
    Interpreter&, const std::vector<Value>& arguments) {
	//
	if (arguments.size() != 1) {
		return std::unexpected(dara::error::InterpreterError(
		    "tuple.contains() expects exactly 1 arguments"));
	}
	const Value& target = arguments[0];
	for (const auto& elem : this->tuple->elements) {
		if (elem == target) {
			return Value{.data = true};
		}
	}
	return Value{.data = false};
}

std::expected<Value, dara::error::InterpreterError> BuiltinTupleIndexOf::call(
    Interpreter&, const std::vector<Value>& arguments) {
	if (arguments.size() != 1) {
		return std::unexpected(dara::error::InterpreterError(
		    "tuple.index_of() expects exactly 1 argument"));
	}

	const Value& target = arguments[0];
	const size_t count = this->tuple->size();
	for (size_t i = 0; i < count; ++i) {
		if ((*this->tuple)[i] == target) {
			return Value{.data = static_cast<int>(i)};
		}
	}
	return Value{.data = -1};
}

std::expected<Value, dara::error::InterpreterError> BuiltinTupleToArray::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (!arguments.empty()) {
		return std::unexpected(dara::error::InterpreterError(
		    "tuple.to_array() expects exactly 0 argument"));
	}

	const auto alloc = interpreter.get_allocator();
	Array result_array(alloc);

	result_array.reserve(this->tuple->size());

	for (const auto& elem : this->tuple->elements) {
		result_array.push_back(elem.clone(alloc));
	}

    auto array_ptr = std::allocate_shared<Array>(alloc, std::move(result_array));

    return Value{.data = std::move(array_ptr)};
}

}  // namespace dara::backend
