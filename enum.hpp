/* enum.hpp */
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace dara::backend {

struct EnumDef;

struct EnumValue {
	std::shared_ptr<EnumDef> def;
	std::string name;
	int ordinal;

	EnumValue(std::shared_ptr<EnumDef> def, std::string name, int ordinal)
	    : def(std::move(def)), name(std::move(name)), ordinal(ordinal) {}
	bool operator==(const EnumValue& other) const {
		return (this->def == other.def) && (this->ordinal == other.ordinal);
	}
};

struct EnumDef : public std::enable_shared_from_this<EnumDef> {
	std::string name;
	std::vector<std::string> members;
	std::unordered_map<std::string, int> name_to_ordinal;

	EnumDef(std::string name, std::vector<std::string> members)
	    : name(std::move(name)), members(std::move(members)) {
		for (size_t i = 0; i < this->members.size(); ++i) {
			this->name_to_ordinal[this->members[i]] = static_cast<int>(i);
		}
	}
	std::optional<int> find_ordinal(const std::string& member_name) const {
		auto it = this->name_to_ordinal.find(member_name);
		if (it != this->name_to_ordinal.end()) {
			return it->second;
		}
		return std::nullopt;
	}
};

}  // namespace dara::backend
