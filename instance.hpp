#pragma once
#include <memory>

#include "ast.hpp"
#include "class.hpp"
#include "instance.hpp"

namespace dara::backend {
class Instance : public std::enable_shared_from_this<Instance> {
   private:
	std::shared_ptr<Class> cls;
	std::unordered_map<std::string, Value> fields;

   public:
	explicit Instance(std::shared_ptr<Class> cls) : cls(std::move(cls)) {}
	dara::ast::Result<Value> get(Interpreter& interpreter,
	                             const std::string& name);
	void set(const std::string& name, Value value);
	std::vector<std::string> get_property_names() const;
	// bool has_fields(std::string& name) const;
	std::shared_ptr<Class> get_class() const;
	const auto& get_fields() const noexcept { return this->fields; };
};

}  // namespace dara::backend
