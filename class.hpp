/* class.hpp */
#pragma once
#include <cstddef>
#include <memory>
#include <memory_resource>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "ast.hpp"
#include "callable.hpp"
#include "value.hpp"

namespace dara::backend {

class Instance;

class OverloadedConstructor {
   public:
	using allocator_type = Allocator;

   private:
	std::pmr::unordered_map<size_t, std::shared_ptr<Function>> constructors;

   public:
	OverloadedConstructor() = default;
	explicit OverloadedConstructor(allocator_type alloc)
	    : constructors(alloc) {}

	OverloadedConstructor(const OverloadedConstructor& other,
	                      allocator_type alloc)
	    : constructors(other.constructors, alloc) {}
	OverloadedConstructor(OverloadedConstructor&& other, allocator_type alloc)
	    : constructors(std::move(other.constructors), alloc) {}

	OverloadedConstructor(const OverloadedConstructor&) = default;
	OverloadedConstructor& operator=(const OverloadedConstructor&) = default;
	OverloadedConstructor(OverloadedConstructor&&) = default;
	OverloadedConstructor& operator=(OverloadedConstructor&&) = default;

	bool add(std::shared_ptr<Function> ctor) {
		size_t arity = ctor->arity();
		if (constructors.contains(arity)) {
			return false;
		}
		constructors.emplace(arity, std::move(ctor));
		return true;
	}
	bool empty() const noexcept { return constructors.empty(); }

	std::shared_ptr<Function> find(size_t arity) const {
		auto it = constructors.find(arity);
		if (it != constructors.end()) {
			return it->second;
		}
		return nullptr;
	}
	// OverloadedConstructor(OverloadedConstructor&& other, allocator_type
	// alloc)
	//     : constructors(std::move(other.constructors), alloc) {}

	// OverloadedConstructor(const OverloadedConstructor&) = default;
	// OverloadedConstructor& operator=(const OverloadedConstructor&) = default;
	// OverloadedConstructor(OverloadedConstructor&&) = default;
	// OverloadedConstructor& operator=(OverloadedConstructor&&) = default;

	/*
	bool add(std::shared_ptr<Function> ctor) {
	    size_t arity = ctor->arity();
	    if (constructors.contains(arity)) {
	        return false;
	    }
	    constructors.emplace(arity, std::move(ctor));
	    return true;
	}
	bool empty() const noexcept { return constructors.empty(); }

	std::shared_ptr<Function> find(size_t arity) const {
	    auto it = constructors.find(arity);
	    if (it != constructors.end()) {
	        return it->second;
	    }
	    return nullptr;
	}
	*/
};

class Class : public std::enable_shared_from_this<Class>
//              ,public dara::backend::Callable {
{
   public:
	using allocator_type = Allocator;
	// std::string name;
	std::pmr::string name;
	std::shared_ptr<Class> super;
	// std::vector<std::shared_ptr<Class>> mixins;
	std::pmr::vector<std::shared_ptr<Class>> mixins;
	// std::unordered_map<std::string, Value> methods;
	// std::unordered_map<std::string, Value> members;
	PmrStringMap<Value> members;
	// std::unordered_map<std::string, Value> static_methods;
	PmrStringMap<Value> static_members;
	// std::unordered_map<std::string, Value> static_members;
	// std::unordered_set<std::string> static_fields;
	PmrStringSet static_fields;
	//

	// java like class
	OverloadedConstructor constructors;
	// std::unordered_set<std::string> fields;
	std::pmr::vector<std::pair<std::pmr::string, const dara::ast::Expr*>>
	    field_initializers;

	Class(std::allocator_arg_t, allocator_type alloc, std::string_view name,
	      // std::string name,
	      std::shared_ptr<Class> super,
	      const std::vector<std::shared_ptr<Class>>& mixins,
	      // std::unordered_map<std::string, Value> methods,
	      // std::unordered_set<std::string> fields = {},
	      std::unordered_map<std::string, Value> members,
	      // std::unordered_map<std::string, Value> static_methods = {},
	      std::unordered_map<std::string, Value> static_members = {},
	      const std::unordered_set<std::string>& static_fields = {},
	      OverloadedConstructor constructors = {},

	      const std::vector<std::pair<std::string, const dara::ast::Expr*>>&
	          field_initializers = {});
	/*
	: name(std::move(name)),
	  super(std::move(super)),
	  mixins(std::move(mixins)),
	  // methods(std::move(methods)),
	  members(std::move(members)),
	  static_members(std::move(static_members)),
	  static_fields(std::move(static_fields)),
	  constructors(std::move(constructors)),
	  field_initializers(std::move(field_initializers)) {}
	*/

	std::string_view name_view() const noexcept { return this->name; }

	// size_t arity() const override;
	size_t arity() const;

	dara::ast::Result<Value> call(
	    dara::backend::Interpreter& interpreter,
	    // const std::vector<Value>& arguments) override;
	    const std::vector<Value>& arguments);
	// std::string to_string() const override;
	std::string to_string() const;

	/*
	Class(std::string name, std::unordered_map<std::string, Value> methods)
	    : name(std::move(name)), methods(std::move(methods)) {}
	*/

	std::shared_ptr<Instance> instantiate();
	dara::ast::Result<Value> get(Interpreter& interpreter,
	                             // const std::string& name);
	                             const std::string_view name);
	// std::optional<Value> find_method(const std::string& name);

	void set_static(const std::string_view name, Value value);
	bool has_static_field(const std::string_view field_name) const;
	bool has_static_method(const std::string_view method_name) const;
	//
	// java like class
	Value find_method(const std::string_view method_name) const;
	bool has_field(const std::string_view field_name) const;
	bool has_method(const std::string_view method_name) const;
	dara::ast::Result<void> validate_field_assign(
	    // const std::string& field_name, const dara::core::Span& span) const;
	    const std::string_view field_name) const;
	dara::ast::Result<void> validate_static_field_assign(
	    // const std::string& field_name, const dara::core::Span& span) const;
	    const std::string_view field_name) const;

	// dara::ast::Result<void> init_default_fields(
	dara::ast::Result<void> init_fields(
	    Interpreter& interpreter,
	    const std::shared_ptr<Instance>& instance) const;
};

}  // namespace dara::backend
