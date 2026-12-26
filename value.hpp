/* value.hpp */
#pragma once

#include <concepts>
#include <cstddef>
#include <functional>
#include <memory>
#include <memory_resource>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
// #include "callable.hpp"
#include "lexer.hpp"
#include "value.hpp"
// #include "class.hpp"
// #include "instance.hpp"

// namespace dara::backend {
//    class Callable;
// }

struct Tuple;

namespace dara::backend {
class Class;
class Instance;
class Callable;
struct EnumDef;
struct EnumValue;
}  // namespace dara::backend

/*
namespace backend {
class Callable;
}
*/

namespace dara::backend {

struct Value;
struct Tuple;

// using allocator_type = std::pmr::polymorphic_allocator<Value>;

// using Allocator = std::pmr::polymorphic_allocator<std::byte>;
// using allocator_type = Allocator;
using Allocator = std::pmr::polymorphic_allocator<std::byte>;
using allocator_type = std::pmr::polymorphic_allocator<std::byte>;

// using String = std::pmr::basic_string<char>;
using String = std::pmr::string;

//using Array = std::pmr::vector<Value>;
//using Map = std::pmr::unordered_map<std::pmr::string, Value>;
//using Map = PmrStringMap<Value>; //(***)
// using Tuple = std::pmr::vector<Value>;

inline std::shared_ptr<const String> make_shared_string(
    Allocator alloc, std::string_view sv = {}) {
	return std::allocate_shared<const String>(alloc, sv);
}

template <std::same_as<String> S>
inline std::shared_ptr<const String> make_shared_string(Allocator alloc,
                                                        S&& str) {
	return std::allocate_shared<const String>(alloc, std::move(str));
}

std::string to_string(const Value& val);

// std::string to_string(const Value& val);

// std::string clone(std::vector<dara::backend::Value>::allocator_type alloc);

//using Array = std::pmr::vector<Value>;
//using Map = std::pmr::unordered_map<std::pmr::string, Value>;

struct Range {
	int start;
	int end;
	bool operator==(const Range& other) const {
		return (this->start == other.start) && (this->end == other.end);
	}
};

struct TransparentStringHash {
	using is_transparent = void;
	size_t operator()(std::string_view sv) const noexcept {
		return std::hash<std::string_view>{}(sv);
	}
};

struct TransparentStringEqual {
	using is_transparent = void;

	bool operator()(std::string_view lhs, std::string_view rhs) const noexcept {
		return lhs == rhs;
	}
};

template <typename V>
using PmrStringMap = std::pmr::unordered_map<String, V, TransparentStringHash,
                                             TransparentStringEqual>;

using PmrStringSet = std::pmr::unordered_set<String, TransparentStringHash,
                                             TransparentStringEqual>;

using Array = std::pmr::vector<Value>;
//using Map = std::pmr::unordered_map<std::pmr::string, Value>;
//using Map = std::pmr::unordered_map<std::pmr::string, Value>;
using Map = PmrStringMap<Value>;

using ValueData =
    std::variant<char, int, double, bool, Range,
                 // std::string,
                 // String,
                 std::shared_ptr<const String>,
                 //
                 std::shared_ptr<Tuple>,
                 // Array,
                 std::shared_ptr<Array>, std::shared_ptr<Map>,
                 //
                 std::shared_ptr<Callable>, std::shared_ptr<Class>,
                 std::shared_ptr<Instance>, std::shared_ptr<EnumDef>,
                 std::shared_ptr<EnumValue>,
                 //
                 std::monostate>;

struct Value {
	// ValueData value;
	ValueData data;
	// std::string to_string() const;
	// bool operator==(const Value& other) const {
	//	return this->data == other.data;
	//}
	bool operator==(const Value& other) const;

	template <typename T>
	bool operator==(const T& other) const {
		// if (const T* val = std::get_if<T>(&data)) {
		//	return *val == other;
		// }
		if constexpr (std::convertible_to<const T&, std::string_view>) {
			if (const auto* ptr =
			        std::get_if<std::shared_ptr<const String>>(&data)) {
				return (*ptr != nullptr) &&
				       (std::string_view(**ptr) == std::string_view(other));
			}
			return false;
		} else {
			if (const T* val = std::get_if<T>(&data)) {
				return *val == other;
			}
		}
		return false;
	}

	//Value clone(allocator_type alloc) const;
	Value clone(Allocator alloc) const;
	//Value _clone(allocator_type alloc) const;
};

}  // namespace dara::backend
