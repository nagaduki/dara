/* environment.hpp */

#pragma once
#include <iostream>
// #include <map>
#include <memory>
#include <memory_resource>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <utility>
// #include "interpreter.hpp"
// #include "environment.hpp"
#include "ast.hpp"
#include "value.hpp"

class Environment {
   public:
	using allocator_type = dara::backend::Allocator;

   private:
	// std::unordered_map<std::string, dara::backend::Value> variables;
	// std::pmr::unordered_map<std::string, dara::backend::Value> variables;
	dara::backend::PmrStringMap<dara::backend::Value> variables;
	std::shared_ptr<Environment> enclosing;

   public:
	// Environment() : enclosing(nullptr) {};
	explicit Environment(
	    std::allocator_arg_t, dara::backend::Allocator alloc,
	    std::shared_ptr<Environment> enclosing = nullptr)  //(***)
	    : variables(alloc), enclosing(std::move(enclosing)) {}
	// void define(const std::string& name, const dara::backend::Value& value) {
	void define(const std::string_view name,
	            const dara::backend::Value& value) {
		// this->variables[name] = value;
		if (auto it = this->variables.find(name); it != this->variables.end()) {
			it->second = value;
			return;
		}
		auto alloc = this->variables.get_allocator();
		this->variables.emplace(dara::backend::String(name, alloc), value);
	};
	// std::optional<dara::backend::Value> get(const std::string& name) {
	std::optional<dara::backend::Value> get(const std::string_view name) {
		// if (this->variables.contains(name)) {
		//	return variables[name];
		// }
		if (auto it = this->variables.find(name); it != this->variables.end()) {
			return it->second;
		}
		if (enclosing != nullptr) {
			return enclosing->get(name);
		}
		return std::nullopt;
	}

	// bool assign(const std::string& name, const dara::backend::Value& value) {
	bool assign(const std::string_view name,
	            const dara::backend::Value& value) {
		// if (this->variables.contains(name)) {
		//	this->variables[name] = value;
		//	return true;
		// }
		if (auto it = this->variables.find(name); it != this->variables.end()) {
			it->second = value;
			return true;
		}

		if (enclosing != nullptr) {
			return enclosing->assign(name, value);
		}

		return false;
	}

	/*
	std::unordered_map<std::string, dara::backend::Value> get_all_values() {
	    std::unordered_map<std::string, dara::backend::Value> variables;
	    for (const auto& [name, val] : this->variables) {
	        if (this->variables.contains(name)) {
	            variables[name]=val;
	        }
	    }
	    return variables;
	}
	*/
	// std::unordered_map<std::string, dara::backend::Value> get_all_values()
	// const {
	//const std::pmr::unordered_map<std::string, dara::backend::Value>&
	const dara::backend::PmrStringMap<dara::backend::Value>&
	get_all_values() const noexcept {
		return this->variables;
	}

	std::shared_ptr<Environment> get_enclosing() const noexcept {
		return this->enclosing;
	}

	// void dump() const {
	void dump(std::ostream& os = std::cout) const {
		std::cout << "=== Environment Dump ===" << std::endl;
		for (const auto& [name, val] : variables) {
			std::cout << " " << name << " : " << dara::backend::to_string(val);
			std::cout << std::endl;
		}
		std::cout << "========================" << std::endl;
	}

	void clear() { variables.clear(); }

	static std::shared_ptr<Environment> create(
	    dara::backend::Allocator alloc,
	    std::shared_ptr<Environment> enclosing = nullptr) {
		return std::allocate_shared<Environment>(alloc, std::move(enclosing));
	}
};
