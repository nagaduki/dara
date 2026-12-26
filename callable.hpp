/* callable.hpp */
#pragma once

#include <expected>
#include <memory>
#include <string>
#include <vector>
#include <optional>

#include "ast.hpp"
//::::::::::::::::::::::::::::::::::::::::::::::::::#include "controlflow.hpp"
#include "environment.hpp"
#include "value.hpp"
#include "controlflow.hpp"

// class dara::error::InterpreterError;
// class InterpreterError; //(*)

namespace dara::backend {

inline constexpr size_t VARIADIC_ARITY = static_cast<size_t>(-1);

class Interpreter;

class Callable {
   public:
	virtual ~Callable() = default;
	virtual size_t arity() const = 0;

	virtual std::expected<dara::backend::Value, dara::error::InterpreterError>
	call(Interpreter& interpreter,
	     const std::vector<dara::backend::Value>& argument) = 0;
	virtual std::string to_string() const = 0;
};

class Function : public Callable {
   private:
	bool is_bound = false;
	const dara::ast::FunctionExpr* declaration;

	std::shared_ptr<Environment> closure;

   public:
	Function(const dara::ast::FunctionExpr* declaration,
	         std::shared_ptr<Environment> closure)
	    : declaration(declaration), closure(closure) {}

	size_t arity() const override { return declaration->parameters.size(); }
	bool get_is_bound() const noexcept { return this->is_bound; }
    //1107

	dara::ast::Result<dara::backend::Value> call(
	    Interpreter& interpreter,
	    const std::vector<dara::backend::Value>& arguments) override;

	std::shared_ptr<Function> bind(
	    Interpreter& interpreter,
	    std::shared_ptr<dara::backend::Instance> instance);
	/*
	std::shared_ptr<Function> bind(
	    std::shared_ptr<dara::backend::Instance> instance) {
	    //auto env = std::make_shared<Environment>(this->closure); //(**)
	    auto env =
	std::allocate_shared<Environment>(interpreter.get_allocator(),
	interpreter.get_allocator(), this->closure); //(****) env->define("this",
	Value{instance});

	    return std::make_shared<Function>(this->declaration, env);
	}
	*/

	virtual std::string to_string() const { return "<Fn>"; }
};

class LambdaCallable : public Callable {
   private:
	using FunctionType = std::function<dara::ast::Result<dara::backend::Value>(
	    Interpreter&, const std::vector<dara::backend::Value>&)>;
	size_t m_arity;
	FunctionType m_function;

   public:
	LambdaCallable(size_t arity, FunctionType fn)
	    : m_arity(arity), m_function(std::move(fn)) {}
	size_t arity() const override { return m_arity; }
	dara::ast::Result<dara::backend::Value> call(
	    Interpreter& interpreter,
	    const std::vector<dara::backend::Value>& arguments) override {
		return m_function(interpreter, arguments);
	}
	std::string to_string() const override { return "<native bound method>"; }
};

/*
class OverloadedFunction : public Callable {
   private:
	std::string name;
	std::unordered_map<size_t, std::shared_ptr<Function>> overloads;

   public:
	explicit OverloadedFunction(std::string name) : name(std::move(name)) {}
	bool add_overload(std::shared_ptr<Function> fn) {
		size_t parameter_count = fn->arity();
		if (overloads.contains(parameter_count)) {
			return false;
		}
		overloads.emplace(parameter_count, std::move(fn));
		return true;
	}
	bool has_arity(size_t arity) const { return overloads.contains(arity); }
	size_t arity() const override { return static_cast<size_t>(-1); }
	dara::ast::Result<dara::backend::Value> call(
	    Interpreter& interpreter,
	    const std::vector<dara::backend::Value>& arguments) override;

	std::shared_ptr<OverloadedFunction> bind(
	    Interpreter& interpreter,
	    std::shared_ptr<dara::backend::Instance> instance);

	std::string to_string() const override { return "<Fn " + name + ">"; }
};
*/

dara::ast::Result<dara::backend::Value> invoke_callable(
    Interpreter& interpreter, const Value& callee,
    const std::vector<Value>& arguments, const dara::core::Span& span);

}  // namespace dara::backend
