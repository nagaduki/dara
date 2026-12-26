/* instance.hpp */
#pragma once
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "ast.hpp"
#include "class.hpp"
// #include "instance.hpp"

namespace dara::backend {
class Instance : public std::enable_shared_from_this<Instance> {
   private:
	std::shared_ptr<Class> cls;
	// std::unordered_map<std::string, Value> fields;
	// std::unordered_map<std::string, Value> fields;
	PmrStringMap<Value> fields;

   public:
	using allocator_type = Allocator;
	// explicit Instance(std::shared_ptr<Class> cls) : cls(std::move(cls)) {}
	Instance(std::shared_ptr<Class> cls, allocator_type alloc)
	    : cls(std::move(cls)), fields(alloc) {}
	dara::ast::Result<Value> get(Interpreter& interpreter,
	                             const std::string_view name);
	void set(const std::string_view name, Value value);
	std::vector<std::string> get_property_names() const;
	// bool has_fields(std::string& name) const;
	std::shared_ptr<Class> get_class() const;
	const auto& get_fields() const noexcept { return this->fields; };
};

}  // namespace dara::backend
