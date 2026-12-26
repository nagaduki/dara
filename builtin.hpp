/* builtin.hpp */
#pragma once
#include <chrono>
#include <set>

#include "callable.hpp"
#include "class.hpp"
#include "error.hpp"
#include "instance.hpp"
#include "value.hpp"

namespace dara::backend {

class BuiltinClock : public Callable {
   public:
	size_t arity() const override { return 0; }
	std::string to_string() const override { return "<native fn clock>"; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
};

class BuiltinDate : public Callable {
   public:
	size_t arity() const override { return 0; }
	std::string to_string() const override { return "<native fn date>"; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
};

class BuiltinTime : public Callable {
   public:
	size_t arity() const override { return 0; }
	std::string to_string() const override { return "<native fn time>"; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
};

class BuiltinNow : public Callable {
   public:
	size_t arity() const override { return 0; }
	std::string to_string() const override { return "<native fn now>"; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
};

class BuiltinLen : public Callable {
   public:
	size_t arity() const override { return 1; }

	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;

	std::string to_string() const override { return "<native fn len>"; }
};

class BuiltinType : public Callable {
   public:
	size_t arity() const override { return 1; }

	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
	std::string to_string() const override { return "<native fn type>"; }
};

class BuiltinAssert : public Callable {
   public:
	size_t arity() const override { return 2; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
	std::string to_string() const override { return "<native fn assert>"; }
};

class BuiltinProps : public Callable {
   public:
	size_t arity() const override { return 1; }

	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
	std::string to_string() const override { return "<native fn props>"; }
};

class BuiltinId : public Callable {
   public:
	size_t arity() const override { return 1; }

	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
	std::string to_string() const override { return "<native fn id>"; }
};

class BuiltinIs_A : public Callable {
   public:
	size_t arity() const override { return 2; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
	std::string to_string() const override { return "<native fn is_a>"; }

   private:
	bool check_inheritance(std::shared_ptr<dara::backend::Class> current,
	                       std::shared_ptr<dara::backend::Class> target);
};

class BuiltinIs_Proper : public Callable {
   public:
	size_t arity() const override { return 2; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
	std::string to_string() const override { return "<native fn is_proper>"; }

   private:
	bool check_inheritance(std::shared_ptr<dara::backend::Class> current,
	                       std::shared_ptr<dara::backend::Class> target);
};

class BuiltinRequire : public Callable {
   public:
	size_t arity() const override { return 1; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
	std::string to_string() const override { return "<native fn require>"; }

   private:
	bool check_inheritance(std::shared_ptr<dara::backend::Class> current,
	                       std::shared_ptr<dara::backend::Class> target);
};

class BuiltinZip : public Callable {
   public:
	size_t arity() const override { return -1; }
	std::string to_string() const override { return "<native fn zip>"; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
};

class BuiltinBreakPoint : public Callable {
   public:
	size_t arity() const override { return 0; }
	std::string to_string() const override { return "<native fn breakpoint>"; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
};


// med
/*
class BuiltinCcr : public Callable {
   public:
	size_t arity() const override { return 4; }
	std::string to_string() const override { return "<native fn ccr>"; }
	std::expected<Value, dara::error::InterpreterError> call(
	    Interpreter& interpreter, const std::vector<Value>& arguments) override;
};
*/

}  // namespace dara::backend
