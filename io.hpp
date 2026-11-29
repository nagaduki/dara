/* io.hpp */
#pragma once

#include <expected>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "callable.hpp"
#include "class.hpp"
#include "error.hpp"
#include "instance.hpp"
#include "value.hpp"

namespace dara::backend {

struct FileStream {
	std::fstream stream;
	bool closed = false;

	explicit FileStream(const std::string& path, std::ios::openmode mode)
	    : stream(path, mode) {}

	~FileStream() { close(); }

	void close() {
		if (!closed && stream.is_open()) {
			stream.close();
		}
		closed = true;
	}

	bool is_open() const { return !closed && stream.is_open(); }
};

class BuiltinIoOpen : public Callable {
   public:
	explicit BuiltinIoOpen(std::shared_ptr<Class> file_class)
	    : file_class(std::move(file_class)) {}

	//size_t arity() const override { return static_cast<size_t>(-1); }
	size_t arity() const override { return VARIADIC_ARITY; }

	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;

	std::string to_string() const override { return "<native fn io_open>"; }

   private:
	std::shared_ptr<Class> file_class;
};

class BuiltinFileRead : public Callable {
   public:
	explicit BuiltinFileRead(std::shared_ptr<FileStream> fs)
	    : file_stream(std::move(fs)) {}

	size_t arity() const override {
		//
        //std::cout << "__BiultinFileRead__" << '\n';
        //return static_cast<size_t>(2);
        return VARIADIC_ARITY;
	}

	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;

	std::string to_string() const override { return "<native fn file_read>"; }

   private:
	std::shared_ptr<FileStream> file_stream;
};

class BuiltinFileWrite : public Callable {
   public:
	explicit BuiltinFileWrite(std::shared_ptr<FileStream> fs)
	    : file_stream(std::move(fs)) {}

	size_t arity() const override { return static_cast<size_t>(2); }

	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;

	std::string to_string() const override { return "<native fn file_write>"; }

   private:
	std::shared_ptr<FileStream> file_stream;
};

class BuiltinFileClose : public Callable {
   public:
	explicit BuiltinFileClose(std::shared_ptr<FileStream> fs)
	    : file_stream(std::move(fs)) {}

	size_t arity() const override { return static_cast<size_t>(1); }

	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;

	std::string to_string() const override { return "<native fn file_close>"; }

   private:
	std::shared_ptr<FileStream> file_stream;
};

void define_io_class(Interpreter& interpreter);

}  // namespace dara::backend
