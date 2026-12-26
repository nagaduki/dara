/* value.cpp */
// #pragma once
#include <format>
#include <functional>
#include <memory>
#include <memory_resource>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

#include "callable.hpp"
// #include "lexer.hpp"
#include "class.hpp"
#include "enum.hpp"
#include "instance.hpp"
#include "tuple.hpp"
#include "value.hpp"

#define PRINT_LINE() \
	std::cout << "Line: " << __LINE__ << " (in " << __FILE__ << ")" << std::endl

template <class... Ts>
struct overloaded : Ts... {
	using Ts::operator()...;
};

template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

// using EvalValue = std::variant<char, int, std::string>;
// using allocator_type = std::pmr::polymorphic_allocator<Value>;

// std::string clone(std::vector<Value>::allocator_type alloc) const {
//     return "";
// }

namespace dara::backend {

// using allocator_type = std::pmr::polymorphic_allocator<Value>;

std::string to_string(const Value& val) {
	return std::visit(
	    overloaded{
	        [](int v) { return std::to_string(v); },
	        [](double v) {
		        std::ostringstream oss;
		        oss << v;
		        return oss.str();
		        // return std::to_string(v);
	        },
	        //[](const std::string& v) { return v; },
	        //[](const String& v) -> std::string {
	        //    return "\"" + std::string(v.c_str()) + "\"";
	        //},
	        [](const std::shared_ptr<const String>& v) -> std::string {
		        if (!v) {
			        return "\"\"";
		        }
		        return std::format("\"{}\"", std::string_view(*v));
	        },
	        [](char v) { return std::string(1, v); },
	        [](bool v) {
		        if (v) {
			        return std::string("true");
		        } else {
			        return std::string("false");
		        }
	        },
	        [](std::monostate) { return std::string("nil"); },
	        /*
	       [](const std::vector<Value>& arr) -> std::string {
	           std::string s = "[";
	           for (size_t i = 0; i < arr.size(); ++i) {
	               s += dara::backend::to_string(arr[i]);  //(*)
	               if (i != arr.size() - 1) {
	                   s += ", ";
	               }
	           }
	           s += "]";
	           return s;
	       },
	        */
	        /*
	        [](const std::shared_ptr<dara::backend::Tuple>& tup)
	            -> std::string {
	            if (!tup) {
	                return "()";
	            }
	            std::string res = "(";
	            for (size_t i = 0; i < tup->size(); ++i) {
	                if (i > 0) {
	                    res += ",";
	                    res += to_string((*tup)[i]);
	                }
	            }
	            res += ")";
	            return res;
	        },
	        [](const Array& arr) -> std::string {
	            std::string res = "[";
	            for (size_t i = 0; i < arr.size(); ++i) {
	                res += dara::backend::to_string(arr[i]);  //(*)
	                if (i != arr.size() - 1) {
	                    res += ", ";
	                }
	            }
	            res += "]";
	            return res;
	        },
	        */
	        [](const std::shared_ptr<dara::backend::Array>& arr)
	            -> std::string {
		        if (!arr) {
			        return "[]";
		        }
		        std::string res = "[";
		        // std::vector<Value> vec =
		        // std::get<std::vector<Value>>(arr);

		        // arr->at() is Value
		        // arr is vector
		        for (size_t i = 0; i < arr->size(); ++i) {
			        res += dara::backend::to_string(arr->at(i));

			        if (i != arr->size() - 1) {
				        res += ", ";
			        }
		        }
		        res += "]";
		        return res;
	        },
	        [](const std::shared_ptr<dara::backend::Tuple>& tpl)
	            -> std::string {
		        if (!tpl) {
			        return "()";
		        }
		        std::string res = "(";
		        const size_t count = tpl->size();
		        for (size_t i = 0; i < count; ++i) {
			        if (i > 0) {
				        res += ", ";
			        }
			        res += to_string((*tpl)[i]);
		        }
		        if (count == 1) {
			        res += ", ";
		        }
		        res += ")";
		        return res;
	        },

	        // using Map = std::pmr::unordered_map<std::string, Value>;
	        [](const std::shared_ptr<dara::backend::Map>& map) -> std::string {
		        if (!map) {
			        return "nil";
		        }

		        std::string res = "{";
		        bool first = true;

		        for (const auto& [key, value] : *map) {
			        if (!first) {
				        res += ", ";
			        }
			        // res += "\"" + key + "\": ";
			        // res += dara::backend::to_string(value);
			        res += std::format("\"{}\": {}", std::string_view(key),
			                           dara::backend::to_string(value));
			        //"\"" + key + "\": " + std::to_string(value);
			        first = false;
		        }
		        res += "}";
		        return res;
	        },
	        /*
	        [](const std::shared_ptr<dara::backend::Tuple>& tpl)
	            -> std::string {
	            std::string res = "(";
	            for (size_t i = 0; i < tpl->size(); ++i) {
	                res += dara::backend::to_string(tpl->at(i));

	                if (i != tpl->size() - 1) {
	                    res += ", ";
	                }
	            }
	            res += ")";
	            return res;
	        },
	        */
	        [](std::shared_ptr<dara::backend::Callable> c) {
		        return c->to_string();
	        },
	        [](const dara::backend::Range& r) {
		        return std::to_string(r.start) + ".." + std::to_string(r.end);
	        },
	        [](const std::shared_ptr<dara::backend::Class>& cls)
	            -> std::string {
		        return cls ? cls->to_string() : "<null class>";
	        },
	        [](const std::shared_ptr<dara::backend::Instance>& inst)
	            -> std::string {
		        if (!inst) {
			        return "<null instance>";
		        }
		        auto cls = inst->get_class();
		        // return "<instance of " + (cls ? cls->name : "anonymous") +
		        // ">";
		        return std::format("<instance of {}>",
		                           cls ? cls->name_view() : "anonymous");
	        },
	        [](const std::shared_ptr<dara::backend::EnumDef>& enum_def)
	            -> std::string {
		        if (!enum_def) {
			        return "<null enum>";
		        }
		        return "<enum " + enum_def->name + ">";
	        },
	        [](const std::shared_ptr<dara::backend::EnumValue>& enum_val)
	            -> std::string {
		        if (!enum_val) {
			        return "<null enum value>";
		        }
		        if (enum_val->def) {
			        return enum_val->def->name + "." + enum_val->name;
		        }
		        return enum_val->name;
	        },

	        [](const auto&) { return std::string("unknown"); }}
	    // namespace dara::backend
	    // namespace dara::backend
	    // namespace dara::backend
	    ,
	    val.data);
}

/*
Value Value::_clone(allocator_type alloc) const {
    if (auto* arr_ptr = std::get_if<std::shared_ptr<Array>>(&this->data)) {
        // auto cloned_array = std::allocate_shared<Array>(alloc,
        // alloc);
        auto cloned_array = std::allocate_shared<Array>(alloc);

        for (const auto& elem : **arr_ptr) {
            cloned_array->push_back(elem.clone(alloc));
        }
        return Value{.data = cloned_array};
    }
    if (auto* arr_map = std::get_if<std::shared_ptr<Map>>(&this->data)) {
        //
        auto cloned_map = std::allocate_shared<Map>(alloc);

        // for (const auto& elem : **arr_map) {
        for (const auto& [key, value] : **arr_map) {
            // cloned_map->push_back(elem.clone(alloc));
            String cloned_key(key.c_str(), alloc);
            // Value self_val{.data = this->value};

            // return value.clone(alloc);
            // cloned_map[std::move(cloned_key)] =
            // std::move(value.clone(alloc));
            Value cloned_val = value.clone(alloc);
            (*cloned_map)[std::move(cloned_key)] = std::move(cloned_val);
        }
        return Value{.data = cloned_map};
    }

    return *this;
}
*/

// Value Value::clone(allocator_type alloc) const {
Value Value::clone(Allocator alloc) const {
	return std::visit(
	    overloaded{
	        [&alloc](const std::shared_ptr<Tuple>& tup) -> Value {
		        if (!tup) {
			        return Value{.data = std::shared_ptr<Tuple>(nullptr)};
		        }
		        std::pmr::vector<Value> cloned_elements(alloc);
		        cloned_elements.reserve(tup->size());
		        for (const auto& elem : tup->elements) {
			        cloned_elements.push_back(elem.clone(alloc));
		        }
		        return Value{.data = std::allocate_shared<Tuple>(
		                         alloc, std::move(cloned_elements))};
	        },
	        [&alloc](const std::shared_ptr<Array>& arr) -> Value {
		        if (!arr) {
			        return Value{.data = std::shared_ptr<Array>(nullptr)};
		        }
		        std::pmr::vector<Value> cloned_elements(alloc);
		        cloned_elements.reserve(arr->size());
		        // auto cloned_array =
		        // std::allocate_shared<Array>(alloc, alloc);
		        for (const auto& elem : *arr) {
			        cloned_elements.push_back(elem.clone(alloc));
		        }
		        return Value{.data = std::allocate_shared<Array>(
		                         alloc, std::move(cloned_elements))};
	        },
	        [&alloc](const std::shared_ptr<Map>& map) -> Value {
		        if (!map) {
			        return Value{.data = std::shared_ptr<Map>(nullptr)};
		        }
		        Map cloned_elements(alloc);
		        cloned_elements.reserve(map->size());
		        // auto cloned_array =
		        // std::allocate_shared<Array>(alloc, alloc);
		        for (const auto& [key, value] : *map) {
			        // String cloned_key(key.c_str(), alloc);
			        // Value cloned_val = value.clone(alloc);
			        //  cloned_elements->push_back(elem.clone(alloc));
			        // cloned_elements[std::move(cloned_key)] =
			        //     std::move(cloned_val);

			        cloned_elements.emplace(
			            String(std::string_view(key), alloc),
			            value.clone(alloc));
		        }
		        return Value{.data = std::allocate_shared<Map>(
		                         alloc, std::move(cloned_elements))};
	        },
	        [this](const auto&) -> Value { return *this; }},
	    this->data);
}

bool Value::operator==(const Value& other) const {
	if (this->data.index() != other.data.index()) {
		return false;
	}

	return std::visit(
	    [](const auto& lhs, const auto& rhs) -> bool {
		    using LType = std::decay_t<decltype(lhs)>;
		    using RType = std::decay_t<decltype(rhs)>;
		    if constexpr (std::is_same_v<LType, RType>) {
			    if constexpr (requires { *lhs == *rhs; }) {
				    if (!lhs || !rhs) {
					    // return *lhs == *rhs;
					    return lhs == rhs;
				    }
				    return *lhs == *rhs;
			    } else {
				    return lhs == rhs;
			    }
		    }
		    return false;
	    },
	    this->data, other.data);
}

}  // namespace dara::backend
