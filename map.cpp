/* map.cpp */
// #include <algorithm>
// #include <chrono>
// #include <format>
// #include <memory>
// #include <memory_resource>

// #include "builtin.hpp"
#include "map.hpp"

#include <memory>
#include <string_view>
#include <utility>
#include <variant>

#include "callable.hpp"
#include "error.hpp"
#include "interpreter.hpp"
#include "tuple.hpp"
#include "value.hpp"

#define PRINT_LINE() \
	std::cout << "Line: " << __LINE__ << " (in " << __FILE__ << ")" << std::endl

//using String = std::pmr::string;

template <class... Ts>
struct overloaded : Ts... {
	using Ts::operator()...;
};
template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

namespace dara::backend {

using namespace dara::ast;

namespace {
const String* as_string(const Value& val) noexcept {
	const auto* ptr = std::get_if<std::shared_ptr<const String>>(&val.data);
	return (ptr && *ptr) ? ptr->get() : nullptr;
}

} 

std::expected<Value, dara::error::InterpreterError> get_map_property(
    Interpreter& interpreter, const std::shared_ptr<Map> map,
    const dara::ast::Identifier& name) {
	// const auto& alloc = interpreter.get_allocator();
	const auto& alloc = interpreter.get_allocator();

	if (name.lexeme == "clear") {
		std::shared_ptr<dara::backend::Callable> clear_method =
		    std::allocate_shared<dara::backend::BuiltinMapClear>(alloc, map);
		return Value{.data = std::move(clear_method)};
	}
	if (name.lexeme == "has") {
		std::shared_ptr<dara::backend::Callable> has_method =
		    std::allocate_shared<dara::backend::BuiltinMapHas>(alloc, map);
		return Value{.data = std::move(has_method)};
	}
	if (name.lexeme == "keys") {
		std::shared_ptr<dara::backend::Callable> keys_method =
		    std::allocate_shared<dara::backend::BuiltinMapKeys>(alloc, map);
		return Value{.data = std::move(keys_method)};
	}
	if (name.lexeme == "values") {
		std::shared_ptr<dara::backend::Callable> values_method =
		    std::allocate_shared<dara::backend::BuiltinMapValues>(alloc, map);
		return Value{.data = std::move(values_method)};
	}
	if (name.lexeme == "get") {
		std::shared_ptr<dara::backend::Callable> get_method =
		    std::allocate_shared<dara::backend::BuiltinMapGet>(alloc, map);
		return Value{.data = std::move(get_method)};
	}
	if (name.lexeme == "clone") {
		std::shared_ptr<dara::backend::Callable> clone_method =
		    std::allocate_shared<dara::backend::BuiltinMapClone>(alloc, map);
		return Value{.data = std::move(clone_method)};
	}
	if (name.lexeme == "entries") {
		std::shared_ptr<dara::backend::Callable> entries_method =
		    std::allocate_shared<dara::backend::BuiltinMapEntries>(alloc, map);
		return Value{.data = std::move(entries_method)};
	}

	return std::unexpected(dara::error::InterpreterError(
	    "map does not have property '" + name.lexeme + "'.", name.span));
}

// in builtin_map.cpp
std::expected<Value, dara::error::InterpreterError> BuiltinMapHas::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (arguments.size() != 1) {
		return std::unexpected(
		    dara::error::InterpreterError("has() expects exactly 1 argument"));
	}
	const auto& arg = arguments.at(0);

	// using String = std::pmr::string;
	/*
	  if (!std::holds_alternative<String>(arg.data)) {
	      // if (!std::holds_alternative<std::string>(arg.data)) {
	      return std::unexpected(dara::error::InterpreterError(
	          "first argument to has() must be an string key"));
	  }
	  */
	// using String = std::pmr::string;
	//const auto* str_ptr = std::get_if<String>(&arg.data);  
    const String* str_ptr = as_string(arg);
	if (!str_ptr) {
		return std::unexpected(dara::error::InterpreterError(
		    "first argument to has() must be a string key"));
	}
	//bool found = this->map->contains(*str_ptr);
	bool found = this->map->contains(std::string_view(*str_ptr));
	// bool found = this->map->contains(&arg.data);
	//  bool found = ((*this->map).find(*str_ptr) != (*this->map).end());

	return Value{.data = found};
}

std::expected<Value, dara::error::InterpreterError> BuiltinMapKeys::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (!arguments.empty()) {
		return std::unexpected(
		    dara::error::InterpreterError("Keys() expects 0 arguments"));
	}

	//// auto keys_array =
	//// std::allocate_shared<Array>(interpreter.get_allocator(),
	//// interpreter.get_allocator());
	//auto keys_array = std::allocate_shared<Array>(interpreter.get_allocator());

    const auto alloc = interpreter.get_allocator();
    auto keys_array = std::allocate_shared<Array>(alloc);
    keys_array->reserve(this->map->size());

	for (const auto& [key, value] : *this->map) {
		//keys_array->push_back(Value{.data = key});
		keys_array->push_back(Value{.data = make_shared_string(alloc, std::string_view(key))});
	}

	//return Value{.data = keys_array};
	return Value{.data = std::move(keys_array)};
}

std::expected<Value, dara::error::InterpreterError> BuiltinMapValues::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (!arguments.empty()) {
		return std::unexpected(
		    dara::error::InterpreterError("Values() expects 0 arguments"));
	}

	auto values_array =
	    std::allocate_shared<Array>(interpreter.get_allocator());

	for (const auto& [key, value] : *this->map) {
		values_array->push_back(Value{value});
	}

	return Value{.data = values_array};
}

std::expected<Value, dara::error::InterpreterError> BuiltinMapGet::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (arguments.size() != 2) {
		return std::unexpected(
		    dara::error::InterpreterError("get() expects exactly 2 arguments"));
	}
	const auto& key = arguments.at(0);
	const auto& default_value = arguments.at(1);

	/*
	if (!std::holds_alternative<String>(key.data)) {
	    // if (!std::holds_alternative<std::string>(arg.data)) {
	    return std::unexpected(dara::error::InterpreterError(
	        "First argument to get() must be an string key"));
	}
	*/

	// using String = std::pmr::string;
	//const auto* key_ptr = std::get_if<String>(&key.data);

    const String* key_ptr = as_string(key);

	if (!key_ptr) {
		return std::unexpected(dara::error::InterpreterError(
		    "first argument to get() must be a string key"));
	}

	// bool found = this->map->contains(*key_ptr);
	//auto it = this->map->find(*key_ptr);
	auto it = this->map->find(std::string_view(*key_ptr));
	if (it != this->map->end()) {
		//auto it = this->map->find(*key_ptr);
		//// return Value{.data = it->first};
		return it->second;
	} else {
		return default_value;
	}
	// bool found = ((*this->map).find(*str_ptr) != (*this->map).end());
}

std::expected<Value, dara::error::InterpreterError> BuiltinMapClone::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (arguments.size() != 0) {
		return std::unexpected(dara::error::InterpreterError(
		    "clone() expects exactly 0 argument"));
	}
	/*
	auto filtered_array = std::make_shared<Array>();
	for (const auto& elem : *(this->array)) {
	    filtered_array->push_back(elem.clone(interpreter.get_allocator()));
	}
	*/
	Value self_val{.data = this->map};

	return self_val.clone(interpreter.get_allocator());
}

std::expected<Value, dara::error::InterpreterError> BuiltinMapClear::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	// const auto& arg = arguments.at(0);

	if (!arguments.empty()) {
		return std::unexpected(
		    dara::error::InterpreterError("clear() take no arguments"));
	}

	this->map->clear();

	return Value{.data = this->map};
}

std::expected<Value, dara::error::InterpreterError> BuiltinMapEntries::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (!arguments.empty()) {
		return std::unexpected(
		    dara::error::InterpreterError("entries() take no arguments"));
	}

	const auto alloc = interpreter.get_allocator();
	auto result_array = std::allocate_shared<Array>(alloc);
	result_array->reserve(this->map->size());

	for (const auto& [key, val] : *(this->map)) {
		std::pmr::vector<Value> pair_elements(alloc);
		pair_elements.reserve(2);
		//String cloned_key(key.c_str(), alloc);
		//pair_elements.push_back(Value{.data = std::move(cloned_key)});
        pair_elements.push_back(Value{.data = make_shared_string(alloc, std::string_view(key))});
		pair_elements.push_back(val.clone(alloc));

		auto entry_tuple =
		    std::allocate_shared<Tuple>(alloc, std::move(pair_elements));
		result_array->push_back(Value{.data = std::move(entry_tuple)});
	}

	return Value{.data = std::move(result_array)};
}

}  // namespace dara::backend
