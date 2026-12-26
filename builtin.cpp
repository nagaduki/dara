/* builtin.cpp */
#include "builtin.hpp"

#include <algorithm>
#include <chrono>
#include <format>
#include <memory>
#include <memory_resource>
#include <string>
#include <string_view>
#include <utility>

#include "callable.hpp"
#include "error.hpp"
#include "interpreter.hpp"
#include "tuple.hpp"
#include "value.hpp"

#define PRINT_LINE() \
	std::cout << "Line: " << __LINE__ << " (in " << __FILE__ << ")" << std::endl

// using String = std::pmr::string;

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
}  // namespace

std::expected<Value, dara::error::InterpreterError> BuiltinClock::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	auto now = std::chrono::system_clock::now().time_since_epoch();
	int seconds = std::chrono::duration_cast<std::chrono::seconds>(now).count();

	return Value{.data = seconds};
}

// using String = std::pmr::string;
std::expected<Value, dara::error::InterpreterError> BuiltinDate::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	// auto now = std::chrono::system_clock::now().time_since_epoch();
	auto now = std::chrono::system_clock::now();
	auto sec_time = floor<std::chrono::seconds>(now);
	auto local_time =
	    std::chrono::zoned_time{std::chrono::current_zone(), sec_time};
	// int seconds =
	// std::chrono::duration_cast<std::chrono::seconds>(now).count();
	// String seconds(std::format("{:%Y-%m-%d %H:%M:%S}", local_time),
	// interpreter.get_allocator()); //(**)
	// String seconds(std::format("{:%Y-%m-%d}", local_time),
	//               interpreter.get_allocator());  //(**)
	//
	// return Value{.data = seconds};
	return Value{
	    .data = make_shared_string(interpreter.get_allocator(),
	                               std::format("{:%Y-%m-%d}", local_time))};
}

// using String = std::pmr::string;
std::expected<Value, dara::error::InterpreterError> BuiltinTime::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	// auto now = std::chrono::system_clock::now().time_since_epoch();
	auto now = std::chrono::system_clock::now();
	auto sec_time = floor<std::chrono::seconds>(now);
	auto local_time =
	    std::chrono::zoned_time{std::chrono::current_zone(), sec_time};
	// int seconds =
	// std::chrono::duration_cast<std::chrono::seconds>(now).count();
	// String seconds(std::format("{:%Y-%m-%d %H:%M:%S}", local_time),
	// interpreter.get_allocator()); //(**)
	// String seconds(std::format("{:%H:%M:%S}", local_time),
	//               interpreter.get_allocator());
	// String seconds(std::format("{:%Y-%m-%d}", local_time),
	// interpreter.get_allocator()); //(**)

	// return Value{.data = seconds};

	return Value{
	    .data = make_shared_string(interpreter.get_allocator(),
	                               std::format("{:%H:%M:%S}", local_time))};
}

// using String = std::pmr::string;
std::expected<Value, dara::error::InterpreterError> BuiltinNow::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	// auto now = std::chrono::system_clock::now().time_since_epoch();
	auto now = std::chrono::system_clock::now();
	auto sec_time = floor<std::chrono::seconds>(now);
	auto local_time =
	    std::chrono::zoned_time{std::chrono::current_zone(), sec_time};
	// int seconds =
	// std::chrono::duration_cast<std::chrono::seconds>(now).count();
	// String seconds(std::format("{:%Y-%m-%d %H:%M:%S}", local_time),
	//               interpreter.get_allocator());  //(**)
	// String seconds(std::format("{:%H:%M:%S}", local_time),
	// interpreter.get_allocator()); //(**) String
	// seconds(std::format("{:%Y-%m-%d}", local_time),
	// interpreter.get_allocator()); //(**)

	// return Value{.data = seconds};
	return Value{.data = make_shared_string(
	                 interpreter.get_allocator(),
	                 std::format("{:%Y-%m-%d %H:%M:%S}", local_time))};
}

std::expected<Value, dara::error::InterpreterError> BuiltinLen::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	const auto& arg = arguments.at(0);
	// if (const auto* arr = std::get_if<std::vector<Value>>(&arg.data)) {
	/*
	if (const auto* arr = std::get_if<Array>(&arg.data)) {
	    return Value{.data = static_cast<int>(arr->size())};
	}
	if (const auto* str = std::get_if<String>(&arg.data)) {
	    return Value{.data = static_cast<int>(str->length())};
	}
	return std::unexpected(
	    dara::error::InterpreterError("Arguments must be an vector"));
	*/
	return std::visit(
	    // overloaded{[](const std::shared_ptr<Array& arr) -> Result<Value> {
	    // overloaded{[](const std::shared_ptr<Array> arr) -> Result<Value> {
	    //               return Value{static_cast<int>(arr->size())};
	    overloaded{
	        [](const std::shared_ptr<Array>& arr) -> Result<Value> {
		        // return Value{static_cast<int>(arr->size())};
		        return Value{arr ? static_cast<int>(arr->size()) : 0};
	        },
	        //[](const String& str) -> Result<Value> {
	        //    return Value{static_cast<int>(str.length())};
	        //},
	        [](const std::shared_ptr<const String>& str) -> Result<Value> {
		        return Value{str ? static_cast<int>(str->length()) : 0};
	        },
	        //[](const std::shared_ptr<Map> map) -> Result<Value> {
	        //    return Value{static_cast<int>(map->size())};
	        //},
	        [](const std::shared_ptr<Map>& map) -> Result<Value> {  //(***)
		        return Value{map ? static_cast<int>(map->size()) : 0};
	        },
	        [](auto&&) -> Result<Value> {
		        return std::unexpected(dara::error::InterpreterError(
		            "Argument must be an Array, Map or String"));
	        }},
	    arg.data);
}

std::expected<Value, dara::error::InterpreterError> BuiltinType::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	const auto& arg = arguments.at(0);
	const auto alloc = interpreter.get_allocator();

	return std::visit(
	    // overloaded{
	    //     [&](int) -> Result<Value> {
	    overloaded{
	        [&](int) -> Result<Value> {
		        // return Value{String("Integer", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "Integer")};
	        },
	        [&](double) -> Result<Value> {
		        // return Value{String("Double", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "Double")};
	        },
	        [&](char) -> Result<Value> {
		        // return Value{String("Char", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "Char")};
	        },
	        [&](bool) -> Result<Value> {
		        // return Value{String("Bool", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "Bool")};
	        },
	        //[&](std::shared_ptr<dara::backend::Callable>&) -> Result<Value> {
	        [&](const std::shared_ptr<dara::backend::Callable>&)
	            -> Result<Value> {
		        // return Value{String("Function",
		        // interpreter.get_allocator())};
		        return Value{.data = make_shared_string(alloc, "Function")};
	        },
	        //[&](std::shared_ptr<dara::backend::Class>) -> Result<Value> {
	        [&](const std::shared_ptr<dara::backend::Class>&) -> Result<Value> {
		        // return Value{String("Class", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "Class")};
	        },
	        //[&](std::shared_ptr<dara::backend::Instance> instance)
	        [&](const std::shared_ptr<dara::backend::Instance>& instance)
	            -> Result<Value> {
		        // return Value{String(instance->get_class()->name.c_str(),
		        if (!instance || !instance->get_class()) {
			        return Value{make_shared_string(alloc, "Unknown")};
		        }
		        return Value{// make_shared_string(alloc,
		                     // "instance->get_class()->name")};
		                     make_shared_string(
		                         alloc, instance->get_class()->name_view())};
	        },
	        //[&](const String&) -> Result<Value> {
	        [&](const std::shared_ptr<const String>&) -> Result<Value> {
		        // return Value{String("String", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "String")};
	        },
	        [&](const Array&) -> Result<Value> {
		        // return Value{String("Array", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "Array")};
	        },
	        [&](const std::shared_ptr<Array>&) -> Result<Value> {
		        // return Value{String("Array", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "Array")};
	        },
	        [&](const Map&) -> Result<Value> {
		        // return Value{String("Map", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "Map")};
	        },
	        [&](const std::shared_ptr<Map>&) -> Result<Value> {
		        // return Value{String("Map", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "Map")};
	        },
	        [&](auto&&) -> Result<Value> {
		        // return Value{String("Unknown", interpreter.get_allocator())};
		        return Value{make_shared_string(alloc, "Unknown")};
	        }},
	    arg.data);
}

/*
std::expected<Value, dara::error::InterpreterError> BuiltinType::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
    const auto& arg = arguments.at(0);
    if (const auto* arr = std::get_if<std::vector<Value>>(&arg.data)) {
        // return Value{.data = static_cast<int>(arr->size())};
        return Value{.data = "vector"};
    }
    if (const auto* str = std::get_if<std::string>(&arg.data)) {
        // return Value{.data = static_cast<int>(str->length())};
        // return Value{.data = static_cast<int>(str->length())};
        return Value{.data = "string"};
    }
    //
    //if (const auto* str = std::get_if<int>(&arg.data)) {
    //	return Value{.data = "integer"};
    //}
    //
    if (const auto* str = std::get_if<int>(&arg.data)) {
        return Value{.data = "integer"};
    }
    if (const auto* str = std::get_if<char>(&arg.data)) {
        return Value{.data = "char"};
    }
    if (const auto* str = std::get_if<bool>(&arg.data)) {
        return Value{.data = "bool"};
    }
    if (const auto* str =
            std::get_if<std::shared_ptr<dara::backend::Callable>>(&arg.data))
{ return Value{.data = "function"};
    }
    if (const auto* str =
            std::get_if<std::shared_ptr<dara::backend::Class>>(&arg.data))
{ return Value{.data = "class"};
    }

    if (const auto* inst =
            std::get_if<std::shared_ptr<dara::backend::Instance>>(&arg.data))
{
        // return Value{.data = "instance"};
        return Value{.data = (*inst)->get_class()->name};
    }
    return Value{.data = std::string("unknown")};
}
*/

std::expected<Value, dara::error::InterpreterError> BuiltinAssert::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (!interpreter.is_truthy(arguments[0])) {  //
		std::string msg = "Assertion failed";
		// if (auto* str = std::get_if<std::string>(&arguments[1].data)) {
		// if (auto* str = std::get_if<String>(&arguments[1].data)) {
		if (const String* str = as_string(arguments[1])) {
			// PRINT_LINE();
			// msg += ": " + *str;
			msg += ": ";
			msg += std::string_view(*str);
		}
		// PRINT_LINE();
		return std::unexpected(dara::error::InterpreterError(msg));
	}
	// PRINT_LINE();
	std::cout << "Assert passed" << std::endl;
	return Value{.data = true};
}

/*
std::expected<Value, dara::error::InterpreterError> BuiltinProps::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
    const auto& arg = arguments.at(0);

    std::vector<Value> prop_names;

    if (const auto* instance =
            std::get_if<std::shared_ptr<dara::backend::Instance>>(&arg.data))
{
        // instance->get();
        std::vector<std::string> names =
(*instance)->get_property_names();

        for (const std::string& name : names) {
            prop_names.push_back(Value{.data = name});
        }
        return Value{.data = prop_names};
    }

    return std::unexpected(dara::error::InterpreterError("Argument must
be an instance"));
}
*/

std::expected<Value, dara::error::InterpreterError> BuiltinProps::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	const auto& arg = arguments.at(0);

	// std::vector<Value> prop_names;
	std::set<std::string> prop_names;

	if (const auto* instance =
	        std::get_if<std::shared_ptr<dara::backend::Instance>>(&arg.data)) {
		// instance->get();
		std::vector<std::string> names = (*instance)->get_property_names();

		for (const auto& name : (*instance)->get_property_names()) {
			prop_names.insert(name);
		}

		auto current_class = (*instance)->get_class();
		while (current_class != nullptr) {
			// for (const auto& [name, method] : current_class->methods) {
			for (const auto& [name, method] : current_class->members) {
				// prop_names.insert(name);
				prop_names.emplace(name.data(), name.size());
			}

			for (const auto& mixin : current_class->mixins) {
				// for (const auto& [name, method] : mixin->methods) {
				for (const auto& [name, method] : mixin->members) {
					// prop_names.insert(name);
					prop_names.emplace(name.data(), name.size());
				}
			}

			current_class = current_class->super;
		}
		// std::vector<Value> result_array;

		// Array result_array;
		// Array result_array(interpreter.get_allocator());
		const auto alloc = interpreter.get_allocator();
		Array result_array(alloc);
		result_array.reserve(prop_names.size());

		for (const auto& name : prop_names) {
			// String pmr_name(name.c_str(), interpreter.get_allocator());
			// result_array.push_back(Value{.data = pmr_name});
			result_array.push_back(
			    Value{.data = make_shared_string(alloc, name)});
		}

		// auto array_ptr = std::allocate_shared<Array>(
		//     interpreter.get_allocator(), std::move(result_array));

		auto array_ptr =
		    std::allocate_shared<Array>(alloc, std::move(result_array));
		return Value{.data = std::move(array_ptr)};
		// return Value{.data = prop_names};
	}

	return std::unexpected(
	    dara::error::InterpreterError("Arguments must be an instance"));
}

std::expected<Value, dara::error::InterpreterError> BuiltinId::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	const auto& arg = arguments.at(0);
	const auto alloc = interpreter.get_allocator();

	if (auto* instance =
	        std::get_if<std::shared_ptr<dara::backend::Instance>>(&arg.data)) {
		// return Value{.data = std::format("{:p}", (void*)instance->get())};
		// return Value{String(std::format("{:p}", (void*)instance->get()),
		//                    interpreter.get_allocator())};
		return Value{.data = make_shared_string(
		                 alloc, std::format("{:p}", (void*)instance->get()))};
	}
	// return Value{.data = std::string("not a reference type")};
	// return Value{String("not a reference type",
	// interpreter.get_allocator())};
	return Value{.data = make_shared_string(alloc, "not a reference type")};
}

bool BuiltinIs_A::check_inheritance(
    std::shared_ptr<dara::backend::Class> current,
    std::shared_ptr<dara::backend::Class> target) {
	if (!current) {
		return false;
	};

	if (current == target) {
		return true;
	}

	for (const auto& mixin : current->mixins) {
		if (check_inheritance(mixin, target)) {
			return true;
		}
	}

	return check_inheritance(current->super, target);
}

std::expected<Value, dara::error::InterpreterError> BuiltinIs_A::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (auto* inst = std::get_if<std::shared_ptr<dara::backend::Instance>>(
	        &arguments[0].data)) {
		if (auto* target_cls =
		        std::get_if<std::shared_ptr<dara::backend::Class>>(
		            &arguments[1].data)) {
			bool result = check_inheritance((*inst)->get_class(), *target_cls);
			return Value{.data = result};
		}
		return std::unexpected(dara::error::InterpreterError(
		    "Second argument to 'is_a' must be a class or mixin"));
	}
	return Value{.data = false};
}

std::expected<Value, dara::error::InterpreterError> BuiltinIs_Proper::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (auto* instance = std::get_if<std::shared_ptr<dara::backend::Instance>>(
	        &arguments[0].data)) {
		if (auto* target_class =
		        std::get_if<std::shared_ptr<dara::backend::Class>>(
		            &arguments[1].data)) {
			if ((*instance)->get_class() == *target_class) {
				// return true;
				return Value{.data = true};
			} else {
				return Value{.data = false};
			}
		}
		return std::unexpected(dara::error::InterpreterError(
		    "Second argument to 'is_proper' must be a class or mixin"));
	}
	return Value{.data = false};
}

std::expected<Value, dara::error::InterpreterError> BuiltinRequire::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	// if (!std::holds_alternative<String>(arguments[0].data)) {
	const String* pmr_path = as_string(arguments[0]);
	if (!pmr_path) {
		return std::unexpected(
		    dara::error::InterpreterError("require() expects a string path"));
	}
	// const String& pmr_path = std::get<String>(arguments[0].data);
	// std::string req_path_str(pmr_path.c_str());
	std::string req_path_str(pmr_path->data(), pmr_path->size());

	// std::string path = std::get<std::string>(arguments[0].data);
	// std::string req_path_str = std::get<std::string>(arguments[0].data);
	// std::string req_path_str =
	// std::get<std::string>(arguments[0].data);//(**)
	std::filesystem::path target_path(req_path_str);

	if (!target_path.is_absolute() && !interpreter.dir_stack.empty()) {
		target_path = interpreter.dir_stack.back() / target_path;
	}

	std::error_code ec;
	target_path = std::filesystem::weakly_canonical(target_path, ec);

	if (std::filesystem::is_directory(target_path)) {
		return std::unexpected(dara::error::InterpreterError(
		    "Cannot require a directory: " + target_path.string()));
	}

	// std::cout << "[DEBUG] require resolved to: " <<
	// target_path.string()
	//           << std::endl;

	if (ec) {
		return std::unexpected(dara::error::InterpreterError(
		    "Invalid path: " + req_path_str));  //(*)
	}

	return interpreter.load_module(target_path.string());
}

std::expected<Value, dara::error::InterpreterError> BuiltinZip::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (arguments.size() < 2) {
		return std::unexpected(dara::error::InterpreterError(
		    "zip() expects at least 2 array arguments"));
	}

	std::vector<Array*> input_arrays;
	input_arrays.reserve(arguments.size());
	size_t min_size = static_cast<size_t>(-1);

	for (const auto& arg : arguments) {
		const auto* arr_ptr = std::get_if<std::shared_ptr<Array>>(&arg.data);
		if (arr_ptr == nullptr || *arr_ptr == nullptr) {
			return std::unexpected(dara::error::InterpreterError(
			    "all arguments to zip() must be arrays"));
		}

		input_arrays.push_back(arr_ptr->get());

		if ((*arr_ptr)->size() < min_size) {
			min_size = (*arr_ptr)->size();
		}
	}

	const auto alloc = interpreter.get_allocator();
	auto result_array = std::allocate_shared<Array>(alloc);
	result_array->reserve(min_size);

	const size_t num_arrays = input_arrays.size();
	for (size_t i = 0; i < min_size; ++i) {
		std::pmr::vector<Value> tuple_elements(alloc);
		tuple_elements.reserve(num_arrays);

		for (size_t j = 0; j < num_arrays; ++j) {
			tuple_elements.push_back((*input_arrays[j])[i].clone(alloc));
		}

		auto zipped_tuple = std::allocate_shared<Tuple>(
		    alloc, std::move(tuple_elements));  //(*)
		result_array->push_back(Value{.data = std::move(zipped_tuple)});
	}
	return Value{.data = std::move(result_array)};
}

std::expected<Value, dara::error::InterpreterError> BuiltinBreakPoint::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (!arguments.empty()) {
		return std::unexpected(dara::error::InterpreterError(
		    "breakpoint() expects exactly 0 arguments"));
	}
	interpreter.debug.trigger_breakpoint(interpreter);
	return Value{.data = std::monostate{}};
}

}  // namespace dara::backend
