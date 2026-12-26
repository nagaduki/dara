/* io.cpp */
#include "io.hpp"

#include <filesystem>
#include <sstream>
#include <string>
#include <memory>
#include <string_view>
#include <utility>
#include <variant>

#include "error.hpp"
#include "interpreter.hpp"

namespace dara::backend {

namespace {

std::expected<std::ios::openmode, dara::error::InterpreterError>
parse_open_mode(const std::string& mode_str) {
	if (mode_str == "r") {
		return std::ios::in;
	}
	if (mode_str == "w") {
		return std::ios::out | std::ios::trunc;
	}
	if (mode_str == "a") {
		return std::ios::out | std::ios::app;
	}
	if (mode_str == "r+" || mode_str == "rw") {
		return std::ios::in | std::ios::out;
	}
	return std::unexpected(dara::error::InterpreterError(
	    "unsupported file open mode '''" + mode_str + "'"));
}

std::filesystem::path resolve_path(Interpreter& interpreter,
                                   const std::string& raw_path) {
	std::filesystem::path p(raw_path);
	if (p.is_relative() && !interpreter.dir_stack.empty()) {
		return interpreter.dir_stack.back() / p;
	}
	return p;
}

const String* as_string(const Value& val) noexcept {
	const auto* ptr = std::get_if<std::shared_ptr<const String>>(&val.data);
	return (ptr && *ptr) ? ptr->get() : nullptr;
}


}  // namespace

std::expected<Value, dara::error::InterpreterError> BuiltinIoOpen::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (arguments.size() < 1 || arguments.size() > 2) {
		return std::unexpected(dara::error::InterpreterError(
		    "IO.open() expects 1 or 2 arguments"));
	}

	//const auto* path_ptr = std::get_if<String>(&arguments[0].data);
	const auto* path_ptr = as_string(arguments[0]);
	if (path_ptr == nullptr) {
		return std::unexpected(
		    dara::error::InterpreterError("IO.open() path must be a string"));
	}

	std::string mode_str = "r";
	if (arguments.size() == 2) {
		//const auto* mode_ptr = std::get_if<String>(&arguments[1].data);
		const auto* mode_ptr = as_string(arguments[1]);
		if (mode_ptr == nullptr) {
			return std::unexpected(dara::error::InterpreterError(
			    "IO.open() mode must be a string"));
		}
		mode_str = mode_ptr->c_str();
	}

	auto mode_res = parse_open_mode(mode_str);
	if (!mode_res) {
		return std::unexpected(mode_res.error());
	}

	// resolve path and open stream
	const auto alloc = interpreter.get_allocator();
	const std::filesystem::path resolved =
	    resolve_path(interpreter, path_ptr->c_str());

	auto fs = std::allocate_shared<FileStream>(alloc, resolved.string(),
	                                           mode_res.value());

	if (!fs->is_open()) {
		return Value{.data = std::monostate{}};
	}

	auto instance = std::allocate_shared<Instance>(alloc, this->file_class);

	std::shared_ptr<Callable> read_fn =
	    std::allocate_shared<BuiltinFileRead>(alloc, fs);
	std::shared_ptr<Callable> write_fn =
	    std::allocate_shared<BuiltinFileWrite>(alloc, fs);
	std::shared_ptr<Callable> close_fn =
	    std::allocate_shared<BuiltinFileClose>(alloc, fs);

	instance->set("read", Value{.data = std::move(read_fn)});
	instance->set("write", Value{.data = std::move(write_fn)});
	instance->set("close", Value{.data = std::move(close_fn)});

	return Value{.data = std::move(instance)};
}

std::expected<Value, dara::error::InterpreterError> BuiltinFileRead::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	if (arguments.size() < 1 || arguments.size() > 2) {
		return std::unexpected(
		    dara::error::InterpreterError("read() expects 0 or 1 arguments"));
	}

	if (!file_stream || !file_stream->is_open()) {
		return Value{.data = std::monostate{}};
	}

	std::string mode = "a";
	if (arguments.size() == 2) {
		//const auto* mode_ptr = std::get_if<String>(&arguments[1].data);
		const auto* mode_ptr = as_string(arguments[1]);
		if (mode_ptr == nullptr) {
			return std::unexpected(
			    dara::error::InterpreterError("read() mode must be a string"));
		}
		mode = mode_ptr->c_str();
	}

	const auto alloc = interpreter.get_allocator();

    /* this is buggy.
	if (mode == "a" || mode == "*a") {
		if (file_stream->stream.eof()) {
			return Value{.data = std::monostate{}};
		}
		std::ostringstream oss;
		oss << file_stream->stream.rdbuf();
		std::string content = oss.str();
		if (content.empty() && file_stream->stream.eof()) {
			return Value{.data = std::monostate{}};
		}
		return Value{.data = String(content.c_str(), alloc)};
	}
    */

	if (mode == "a" || mode == "*a") {
		if (file_stream->stream.peek() == std::char_traits<char>::eof()) {
			return Value{.data = std::monostate{}};
		}
		std::ostringstream oss;
		oss << file_stream->stream.rdbuf();
		//return Value{.data = String(oss.str().c_str(), alloc)};
		return Value{.data = make_shared_string(alloc, oss.str())};
	}
	if (mode == "l" || mode == "*l") {
		std::string line;
		if (!std::getline(file_stream->stream, line)) {
			return Value{.data = std::monostate{}};
		}
		if (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}
		//return Value{.data = String(line.c_str(), alloc)};
		return Value{.data = make_shared_string(alloc, line)};
	}
	return std::unexpected(
	    dara::error::InterpreterError("unsupported read mode '" + mode + "'"));
}

std::expected<Value, dara::error::InterpreterError> BuiltinFileWrite::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	(void)interpreter;  // (*)
	if (arguments.size() != 2) {
		return std::unexpected(
		    dara::error::InterpreterError("write() expects 1 arguments"));
	}

	if (!file_stream || !file_stream->is_open()) {
		return Value{.data = std::monostate{}};
	}

	//const auto* data_ptr = std::get_if<String>(&arguments[1].data);
	const auto* data_ptr = as_string(arguments[1]);
	if (data_ptr == nullptr) {
		return std::unexpected(
		    dara::error::InterpreterError("write() argument must be a string"));
	}

	file_stream->stream.write(data_ptr->data(),
	                          static_cast<std::streamsize>(data_ptr->size()));

	if (!file_stream->stream.good()) {
		return Value{.data = std::monostate{}};
	}

	return Value{.data = static_cast<int>(data_ptr->size())};
}

std::expected<Value, dara::error::InterpreterError> BuiltinFileClose::call(
    Interpreter& interpreter, const std::vector<Value>& arguments) {
	(void)interpreter;
	if (arguments.size() != 1) {
		return std::unexpected(
		    dara::error::InterpreterError("close() expects 0 arguments"));
	}

	if (file_stream) {
		file_stream->close();
	}

	return Value{.data = true};
}



/*
void define_io_class(Interpreter& interpreter) {
	const auto alloc = interpreter.get_allocator();
	std::unordered_map<std::string, Value> file_members;
	auto file_class = std::allocate_shared<Class>(
	    alloc, "File", nullptr, std::vector<std::shared_ptr<Class>>{},
	    std::move(file_members));

	std::unordered_map<std::string, Value> io_members;
	auto io_class = std::allocate_shared<Class>(
	    alloc, "IO", nullptr, std::vector<std::shared_ptr<Class>>{},
	    std::move(io_members));

	std::shared_ptr<Callable> open_fn =
	    std::allocate_shared<BuiltinIoOpen>(alloc, file_class);
	io_class
	    ->set_static("open", Value{.data = std::move(open_fn)}); 

	      interpreter.get_environment()
	    ->define("File", Value{.data = file_class});
	interpreter.get_environment()->define("IO", Value{.data = io_class});
}
*/
//
}  // namespace dara::backend
