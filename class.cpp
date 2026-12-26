/* class.cpp */
#include "class.hpp"

#include <format>
#include <utility>
#include <variant>

#include "callable.hpp"
#include "error.hpp"
#include "instance.hpp"  //  ここで Instance の完全な定義を読み込む
#include "interpreter.hpp"

namespace dara::backend {

using namespace dara::ast;

size_t Class::arity() const { return static_cast<size_t>(-1); };

Class::Class(std::allocator_arg_t, allocator_type alloc, std::string_view name,
             std::shared_ptr<Class> super,
             const std::vector<std::shared_ptr<Class>>& mixins,
             std::unordered_map<std::string, Value> members,
             std::unordered_map<std::string, Value> static_members,
             const std::unordered_set<std::string>& static_fields,
             OverloadedConstructor constructors,
             const std::vector<std::pair<std::string, const dara::ast::Expr*>>&
                 field_initializers)
    : name(name, alloc),
      super(std::move(super)),
      mixins(mixins.begin(), mixins.end(), alloc),
      members(alloc),
      static_members(alloc),
      static_fields(alloc),
      constructors(std::move(constructors), alloc),
      field_initializers(alloc) {
	this->members.reserve(members.size());
	for (auto& [k, v] : members) {
		this->members.emplace(std::pmr::string(std::string_view(k), alloc),
		                      std::move(v));
	}
	this->static_members.reserve(static_members.size());
	for (auto& [k, v] : static_members) {
		this->static_members.emplace(
		    std::pmr::string(std::string_view(k), alloc), std::move(v));
	}

	this->static_fields.reserve(static_fields.size());
	for (const auto& f : static_fields) {
		this->static_fields.emplace(
		    std::pmr::string(std::string_view(f), alloc));
	}

	this->field_initializers.reserve(field_initializers.size());
	for (const auto& [field_name, init_expr] : field_initializers) {
		this->field_initializers.emplace_back(
		    std::pmr::string(std::string_view(field_name), alloc), init_expr);
	}
}
/*
size_t Class::arity() const {
    Value method_val = find_method(this->name);  //(**)
    // if (auto method_val =
const_cast<Class*>(this)->find_method(this->name))
    // {
    if (!std::holds_alternative<std::monostate>(method_val.data)) {
        if (auto* callable_ptr =
                std::get_if<std::shared_ptr<dara::backend::Callable>>(
                    &method_val.data)) {
            return (*callable_ptr)->arity();
        }
    }
    return 0;
}
*/

// java like class
/*
bool Class::has_field(const std::string& name) const {
    if (this->fields.contains(name)) {
        return true;
    }
    if (this->super && this->super->has_field(name)) {
        return true;
    }
    for (const auto& mixin : this->mixins) {
        if (mixin && mixin->has_field(name)) {
            return true;
        }
    }
    return false;
}
*/

// flat field
// bool Class::has_field(const std::string& name) const {
bool Class::has_field(const std::string_view name) const {
	// if (this->fields.contains(name)) {
	//	return true;
	// }

	// return this->fields.contains(name);

	auto it = this->members.find(name);
	return it != this->members.end() &&
	       std::holds_alternative<std::monostate>(it->second.data);
}

bool Class::has_method(const std::string_view name) const {
	auto it = this->members.find(name);
	return it != this->members.end() &&
	       !std::holds_alternative<std::monostate>(it->second.data);
}

/*
bool Class::has_method(const std::string& name) const {
    if (this->methods.contains(name)) {
        return true;
    }
    if (this->super && this->super->has_method(name)) {
        return true;
    }
    for (const auto& mixin : this->mixins) {
        if (mixin && mixin->has_method(name)) {
            return true;
        }
    }
    return false;
}
*/

Value Class::find_method(const std::string_view name) const {
	auto it = this->members.find(name);
	if (it != this->members.end() &&
	    !std::holds_alternative<std::monostate>(it->second.data)) {
		return it->second;
	}
	return Value{.data = std::monostate{}};
}

bool Class::has_static_field(const std::string_view name) const {
	return this->static_fields.contains(name);
}

bool Class::has_static_method(const std::string_view name) const {
	return this->static_members.contains(name) &&
	       !this->static_fields.contains(name);
}

void Class::set_static(const std::string_view name, Value value) {
	if (auto it = this->static_members.find(name);
	    it != this->static_members.end()) {
		it->second = std::move(value);
		return;
	}
	auto alloc = this->static_members.get_allocator();
	this->static_members.emplace(std::pmr::string(name, alloc),
	                             std::move(value));
}
// Result<void> Class::init_default_fields(
/*
Result<void> Class::init_fields(
    Interpreter& interpreter, const std::shared_ptr<Instance>& instance)
const { if (this->super) {
        // auto res = this->super->init_default_fields(interpreter,
instance); auto res = this->super->init_fields(interpreter, instance); if
(!res) { return res;
        }
    }
    // 1027
    for (const auto& mixin : this->mixins) {
        if (mixin) {
            // auto res = mixin->init_default_fields(interpreter, instance);
            auto res = mixin->init_fields(interpreter, instance);
            if (!res) {
                return res;
            }
        }
    }
    for (const auto& [field_name, init_expr] : this->field_initializers) {
        auto val_res = interpreter.visit_expr(init_expr);
        if (!val_res) {
            return std::unexpected(val_res.error());
        }
        instance->set(field_name,
                      interpreter.ensure_value_semantics(val_res.value()));
    }
    return {};
}
*/

Result<void> Class::init_fields(
    Interpreter& interpreter, const std::shared_ptr<Instance>& instance) const {
	for (const auto& [field_name, init_expr] : this->field_initializers) {
		auto val_res = interpreter.visit_expr(init_expr);
		if (!val_res) {
			return std::unexpected(val_res.error());
		}
		instance->set(field_name,
		              interpreter.ensure_value_semantics(val_res.value()));
	}
	return {};
}

/*
class ClassConstructor : public dara::backend::Callable {
private:
std::shared_ptr<Class> cls;

explicit ClassConstructor(std::shared_ptr<Class> cls)
    : cls(std::move(cls)) {}

size_t arity() const override {
    if (cls->methods.contains("initialize")) {
        auto method_val = cls->methods.at("initialize");
        if (auto* callable_ptr =
                std::get_if<std::shared_ptr<dara::backend::Callable>>(
                    &method_val.data)) {
            return (*callable_ptr)->arity();
        }
    }
    return 0;
}

Result<Value> call(dara::backend::Interpreter& interpreter,
                        const std::vector<Value>& arguments) override {
    auto instance = std::make_shared<Instance>(cls);

    if (cls->methods.contains("initialize")) {
        auto init_res = instance->get("initialize");
        if (!init_res) {
            return std::unexpected(init_res.error());
        }
        if (auto* callable_ptr =
                std::get_if<std::shared_ptr<dara::backend::Callable>>(
                    &init_res.value().data)) {
            auto call_res = (*callable_ptr)->call(interpreter, arguments);
            if (!call_res) {
                return std::unexpected(call_res.error());
            }
        }
    } else if (!arguments.empty()) {
        return std::unexpected(
            dara::error::InterpreterError("Expected 0 arguments but got " +
                             std::to_string(arguments.size())));
    }
    return Value{instance};
}

std::string to_string() const override {
    return "<constructor for " + cls->name + ">";
}
};
*/

// overloaded Constructor
Result<Value> Class::call(dara::backend::Interpreter& interpreter,
                          const std::vector<Value>& arguments) {
	// auto instance = std::make_shared<Instance>(shared_from_this());
	auto instance = std::allocate_shared<Instance>(interpreter.get_allocator(),
	                                               shared_from_this());
	// Value method_val = find_method(this->name);

	auto init_fields_res = this->init_fields(interpreter, instance);
	if (!init_fields_res) {
		return std::unexpected(init_fields_res.error());
	}
	if (this->constructors.empty()) {
		if (!arguments.empty()) {
			return std::unexpected(dara::error::InterpreterError(
			    std::format("Expected 0 arguments for class '{}', but got {}",
			                this->name_view(), arguments.size())));
		}
		return Value{instance};
	}

	/*
	// if (this->find_method(this->name)) {
	if (!std::holds_alternative<std::monostate>(method_val.data)) {
	    auto init_res = instance->get(interpreter, this->name);
	    if (!init_res) {
	        return std::unexpected(init_res.error());
	    }
	    if (auto* callable_ptr =
	            std::get_if<std::shared_ptr<dara::backend::Callable>>(
	                &init_res.value().data)) {
	        auto call_res = (*callable_ptr)->call(interpreter, arguments);
	        if (!call_res) {
	            return std::unexpected(call_res.error());
	        }
	    }
	} else if (!arguments.empty()) {
	    return std::unexpected(
	        dara::error::InterpreterError("Expected 0 arguments but got " +
	                                      std::to_string(arguments.size())));
	}
	*/
	auto ctor = this->constructors.find(arguments.size());
	if (!ctor) {
		return std::unexpected(dara::error::InterpreterError(std::format(
		    "no matching constructor for class '{}' taking {} arguments",
		    this->name_view(), arguments.size())));
	}
	auto bound_ctor = ctor->bind(interpreter, instance);
	auto call_res = bound_ctor->call(interpreter, arguments);
	if (!call_res) {
		return std::unexpected(call_res.error());
	}

	return Value{instance};
}

/* before overload
Result<Value> Class::call(dara::backend::Interpreter& interpreter,
                          const std::vector<Value>& arguments) {
    // auto instance = std::make_shared<Instance>(shared_from_this());
    auto instance =
std::allocate_shared<Instance>(interpreter.get_allocator(),
                                                   shared_from_this());
    Value method_val = find_method(this->name);  //(**)

    // if (this->find_method(this->name)) {
    if (!std::holds_alternative<std::monostate>(method_val.data)) {
        auto init_res = instance->get(interpreter, this->name);
        if (!init_res) {
            return std::unexpected(init_res.error());
        }
        if (auto* callable_ptr =
                std::get_if<std::shared_ptr<dara::backend::Callable>>(
                    &init_res.value().data)) {
            auto call_res = (*callable_ptr)->call(interpreter, arguments);
            if (!call_res) {
                return std::unexpected(call_res.error());
            }
        }
    } else if (!arguments.empty()) {
        return std::unexpected(
            dara::error::InterpreterError("Expected 0 arguments but got " +
                                          std::to_string(arguments.size())));
    }
    return Value{instance};
}
*/
/*
Result<Value> Class::call(dara::backend::Interpreter& interpreter,
                          const std::vector<Value>& arguments) {
    auto instance =
std::allocate_shared<Instance>(interpreter.get_allocator(),
                                                   shared_from_this());

    auto init_fields_res = this->init_default_fields(interpreter, instance);
    if (!init_fields_res) {
        return std::unexpected(init_fields_res.error());
    }

    Value method_val = find_method(this->name);

    // if (this->find_method(this->name)) {
    if (!std::holds_alternative<std::monostate>(method_val.data)) {
        auto init_res = instance->get(interpreter, this->name);
        if (!init_res) {
            return std::unexpected(init_res.error());
        }
        if (auto* callable_ptr =
                std::get_if<std::shared_ptr<dara::backend::Callable>>(
                    &init_res.value().data)) {
            auto call_res = (*callable_ptr)->call(interpreter, arguments);
            if (!call_res) {
                return std::unexpected(call_res.error());
            }
        }
    } else if (!arguments.empty()) {
        return std::unexpected(
            dara::error::InterpreterError("Expected 0 arguments but got " +
                                          std::to_string(arguments.size())));
    }
    return Value{instance};
}
*/
std::string Class::to_string() const {
	return std::format("<class {}>", this->name_view());
}
std::shared_ptr<Instance> Class::instantiate() {
	Allocator alloc = this->members.get_allocator();
	//return std::make_shared<Instance>(alloc, shared_from_this());
	return std::allocate_shared<Instance>(alloc, shared_from_this());
}

/*
Result<Value> Class::get(Interpreter& interpreter, const std::string& name)
{ if (this->static_methods.contains(name)) { return
Value{this->static_methods.at(name)};
    }
    return std::unexpected(
        dara::error::InterpreterError("Undefined static property '" + name +
                                      " on class '" + this->name + "'"));
}
*/
Result<Value> Class::get(Interpreter& interpreter, std::string_view name) {
	if (auto it = this->static_members.find(name);
	    it != this->static_members.end()) {
		// return Value{this->static_methods.at(name)};
		return it->second;
	}
	return std::unexpected(dara::error::InterpreterError(
	    std::format("__Undefined static property '{}' on class '{}'__", name,
	                this->name_view())));
}

// Result<void> Class::validate_field_assign(const std::string& name,
//                                           const dara::core::Span& span)
//                                           const
//                                           {
Result<void> Class::validate_field_assign(const std::string_view name) const {
	auto it = this->members.find(name);

	// __validate_field_assign__check_empty_members__
	if (it == this->members.end()) {
		// 1219
		return std::unexpected(dara::error::InterpreterError{
		    .message = std::format("undefined field '{}' on class '{}'", name,
		                           this->name_view())});
	}

	// __validate_field_assign__exit_but_method__
	if (!std::holds_alternative<std::monostate>(it->second.data)) {
		return std::unexpected(dara::error::InterpreterError{
		    .message =
		        std::format("cannot assign to method '{}' on class '", name)});
	}
	return {};
}

// Result<void> Class::validate_static_field_assign(
//     const std::string& field_name, const dara::core::Span& span) const {
Result<void> Class::validate_static_field_assign(
    const std::string_view field_name) const {
	if (this->static_fields.contains(field_name)) {
		return {};
	}

	// __validate_static_field_assign__chdck_static_method__
	if (this->static_members.contains(field_name)) {
		return std::unexpected(dara::error::InterpreterError{
		    .message = std::format(
		        "_cannot assign to static method '{}' on class '{}'",
		        field_name, this->name)});
	}
	return std::unexpected(dara::error::InterpreterError{
	    .message = std::format("__undefined static field '{}' on class '{}'__", field_name, this->name_view())});
}

/*
Result<Value> Class::get(const std::string& name) {
    if (name == "new") {
        auto constructor =
            std::make_shared<ClassConstructor>(shared_from_this());
        return Value{
            std::static_pointer_cast<dara::backend::Callable>(constructor)};
    }
    return std::unexpected(dara::error::InterpreterError("Undefined static
property '" + name + " on class '" + this->name +
                                            "'"));
}
*/

/*
// this is not flat version
// std::optional<Value> Class::find_method(const std::string& name) {
Value Class::find_method(const std::string& name) const {
    if (this->methods.contains(name)) {
        return this->methods.at(name);
    }

    if (this->super) {
        Value super_method = this->super->find_method(name);
        if (!std::holds_alternative<std::monostate>(super_method.data)) {
            return super_method;
        }
        // return this->super->find_method(name);
    }

    for (const auto& mixin : this->mixins) {
        Value mixin_method = mixin->find_method(name);

        if (!std::holds_alternative<std::monostate>(mixin_method.data)) {
            return mixin_method;
        }
        // if (auto res = mixin->find_method(name)) {
        //	return res;
        // }
    }

    // return std::nullopt;
    return Value{.data = std::monostate{}};
};
*/

}  // namespace dara::backend
