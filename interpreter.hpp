/* interpreter.hpp */
#pragma once
#include <filesystem>
#include <functional>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <optional>
#include <utility>
#include <vector>

#include "ast.hpp"
#include "error.hpp"
#include "value.hpp"
// #include "declaration.hpp"
#include "builtin.hpp"
#include "environment.hpp"
#include "io.hpp"
#include "debug.hpp"

// template <typename T>
// using Result = std::expected<T, dara::error::InterpreterError>;

namespace dara::backend {

// std::string to_string(const Value& val);

class Interpreter {
   public:
    DebugContext debug;
    //dara::core::SourceManager source_manager;
	//using BreakpointHandler = std::function<void(Interpreter&)>;
	struct OutputGuard {
		Interpreter* interpreter;
		std::ostream* previous_out;

		OutputGuard(Interpreter* interp, std::ostream& new_out)
		    : interpreter(interp), previous_out(interp->out) {
			interpreter->out = &new_out;
		}
		~OutputGuard() { interpreter->out = previous_out; }
	};
	dara::backend::Allocator get_allocator() { return this->alloc; }

	Interpreter(const Interpreter&) = delete;
	Interpreter& operator=(const Interpreter&) = delete;
	Interpreter(Interpreter&&) = delete;
	Interpreter& operator=(Interpreter&&) = delete;

	// Interpreter(Interpreter&&) = default;  //(***)
	~Interpreter() {
		if (this->env) {
			// std::cout << "[DEBUG] Interpreter is dying..." << std::endl;
			this->env->clear();
		}
		if (this->globals) {
			this->globals->clear();
		}
		for (auto& m_env : this->module_envs) {
			if (m_env) m_env->clear();
		}
		this->module_cache.clear();
		this->module_envs.clear();
		this->globals.reset();
	}
	std::unordered_map<std::string, std::shared_ptr<dara::backend::Instance>>
	    module_cache;
	std::vector<dara::ast::Program> module_asts;
	std::vector<std::filesystem::path> dir_stack;
	dara::core::SourceManager source_manager;
	dara::ast::Result<Value> load_module(const std::string& path);
	dara::ast::Result<Value> eval(const dara::ast::Expr* expr) {
		return visit_expr(expr);
	}
	dara::ast::Result<void> exec(const dara::ast::Program* program) {
		return visit_program(program);
	}
	dara::ast::Result<void> exec(const dara::ast::Decl* decl) {
		return visit_decl(decl);
	}
	dara::ast::Result<void> visit_program(const dara::ast::Program* program);
	dara::ast::Result<void> visit_decl(const dara::ast::Decl* decl);
	dara::ast::Result<void> visit_stmt(const dara::ast::Stmt* expr);
	dara::ast::Result<Value> visit_expr(const dara::ast::Expr* expr);

	// explicit Interpreter(std::ostream& out_stream = std::cout)
	explicit Interpreter(std::ostream& out_stream = std::cout)
	    : arena(),
	      alloc(&arena),
	      out(&out_stream),

	      globals(std::allocate_shared<Environment>( alloc, nullptr)),
	      env(globals) { /* (*) */
		this->define_native_classes();
		this->define_native_functions();
		this->define_io_class();

		/*
		this->env->define(
		    "clock",
		    Value{.data =
		std::make_shared<dara::backend::BuiltinClock>()});

		this->env->define(
		    "len",
		    Value{.data = std::make_shared<dara::backend::BuiltinLen>()});

		this->env->define(
		    "type",
		    Value{.data =
		std::make_shared<dara::backend::BuiltinType>()});

		this->env->define(
		    "assert",
		    Value{.data =
		                   std::make_shared<dara::backend::BuiltinAssert>()});
		this->env->define(
		    "props",
		    Value{.data =
		std::make_shared<dara::backend::BuiltinProps>()}); this->env->define(
		    "id",
		    Value{.data = std::make_shared<dara::backend::BuiltinId>()});
		this->env->define(
		    "is_a",
		    Value{.data =
		std::make_shared<dara::backend::BuiltinIs_A>()}); this->env->define(
		    "is_proper",
		    Value{.data =
		                   std::make_shared<dara::backend::BuiltinIs_Proper>()});
		*/
	}

	std::string format_error(const dara::error::InterpreterError& err) {
		if (dara::core::Source* src =
		        this->source_manager.get_source(err.span.id)) {
			return err.to_string(*src);
		}
		return "Interpreter Error: " + err.message;
	}

    //
	//void set_breakpoint_handler(BreakpointHandler handler) {
	//	this->breakpoint_handler = std::move(handler);
	//}

	///
	//void set_last_call_span(dara::core::Span span) {
	//    this->last_call_span = span;
	//}
	///
	//void set_last_call_span(std::optional<dara::core::Span> span) {
	//	this->last_call_span = span;
	//}

	// dara::core::Span get_last_call_span() { return
	// this->last_call_span.value(); }
	//std::optional<dara::core::Span> get_last_call_span() {
	//	return this->last_call_span;
	//}

    /*
	std::string format_breakpoint_location() {
		if (!this->last_call_span.has_value()) {
			return "<unknown>";
		}
		const auto& span = *this->last_call_span;
		dara::core::Source* src = this->source_manager.get_source(span.id);
		if (src == nullptr) {
			return "<unknown>";
		}

		std::string_view content(src->code);
		size_t limit =
		    std::min(static_cast<size_t>(span.start), content.size());
		size_t line = 1;
		for (size_t i = 0; i < limit; ++i) {
			if (content[i] == '\n') {
				++line;
			}
		}
		return std::format("{}:{}", src->name, line);
	}
    */

	//void trigger_breakpoint() {
	//	if (this->breakpoint_handler) {
	//		this->breakpoint_handler(*this);
	//	}
	//}

	std::optional<Value> get_variable_for_test(const std::string& name) {
		// return this->env.get()->get(name);
		return this->env->get(name);
	}
	std::optional<Value> get_variable(const std::string& name) {
		// return this->env.get()->get(name);
		return this->env->get(name);
	}
	std::shared_ptr<Environment> get_environment() { return this->env; }

	void set_environment(std::shared_ptr<Environment> env) { this->env = env; }

	uint16_t get_id() { return this->id; }  //(***)

	bool is_truthy(const Value& val);
	Value ensure_value_semantics(const Value& original_val);

   private:
	std::pmr::monotonic_buffer_resource arena;
	dara::backend::Allocator alloc;
	// std::ostream& out;
	std::ostream* out;

	// std::shared_ptr<Environment> env = std::make_shared<Environment>();
	// std::shared_ptr<Environment> globals = std::make_shared<Environment>();
	std::shared_ptr<Environment> globals;
	// std::shared_ptr<Environment> env = globals;
	std::shared_ptr<Environment> env;
	std::vector<std::shared_ptr<Environment>> module_envs;
	//BreakpointHandler breakpoint_handler;
	uint16_t id = 0;  //(****)
	//std::optional<dara::core::Span> last_call_span;

	dara::ast::Result<void> execute_for_iteration(const std::string& var_name,
	                                              const Value& val,
	                                              dara::ast::Stmt* body);

	dara::ast::Result<Value> eval_infix(dara::lexer::InfixOperator,
	                                    const Value&, const Value&, /* 1 */
	                                    const dara::ast::Expr*);
	dara::ast::Result<Value> eval_prefix(dara::lexer::PrefixOperator,
	                                     const Value&,
	                                     const dara::ast::Expr*); /* 2 */
	dara::ast::Result<Value> eval_postfix(dara::lexer::PostfixOperator,
	                                      const Value&,
	                                      const dara::ast::Expr*); /* 3 */
	dara::ast::Result<Value> eval_mixfix(dara::lexer::MixfixOperator,
	                                     const Value&,
	                                     const dara::ast::Expr*); /* 4 */
	int factorial(int n);

/*
	dara::ast::Result<Value> invoke_callable(
	    const Value& callee, const std::vector<Value>& arguments,
	    const dara::core::Span& span);
*/
	void define_native_classes() {
		std::unordered_map<std::string, Value> object_methods;
		// auto object_class = std::make_shared<dara::runtime::Class>(
		//     "Object", std::move(object_methods));
		// this->env->define("Object", Value{object_class});

		// std::unordered_map<std::string, Value> object_methods;

		// object_methods["type"] = Value{.data =
		// std::make_shared<BuiltinType>()};
		/*
		object_methods["type"] =
		    Value{.data = std::allocate_shared<BuiltinType>(this->alloc)};
		object_methods["props"] =
		    // Value{.data = std::make_shared<BuiltinProps>()};
		    Value{.data = std::allocate_shared<BuiltinProps>(this->alloc)};
		//object_methods["id"] = Value{.data = std::make_shared<BuiltinId>()};
		object_methods["id"] =
		    Value{.data = std::allocate_shared<BuiltinId>(this->alloc)};
		*/
		// auto object_class = std::make_shared<dara::backend::Class>(  //***
		auto object_class = std::allocate_shared<dara::backend::Class>(  //***
		    this->alloc, "Object", nullptr,
		    std::vector<std::shared_ptr<dara::backend::Class>>{},
		    std::move(object_methods));

		// auto object_class = std::make_shared<dara::runtime::Class>("Object",
		// std::move(object_methods));
		// this->env->define("Object", Value{object_class});
		this->globals->define("Object", Value{object_class});

		// define_io_class();
	}

	void define_native_functions() {
		this->globals->define(
		    "type",
		    Value{.data = std::allocate_shared<BuiltinType>(this->alloc)});
		this->globals->define(
		    "id", Value{.data = std::allocate_shared<BuiltinId>(this->alloc)});
		this->globals->define(
		    "props",
		    Value{.data = std::allocate_shared<BuiltinProps>(this->alloc)});

		//
		// this->env->define(
		this->globals->define(
		    "clock",
		    // Value{.data = std::make_shared<dara::backend::BuiltinClock>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinClock>(
		              this->alloc)});

		this->globals->define(
		    //"clock2",
		    "date",
		    // Value{.data = std::make_shared<dara::backend::BuiltinClock>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinDate>(
		              this->alloc)});

		this->globals->define(
		    "time",
		    // Value{.data = std::make_shared<dara::backend::BuiltinClock>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinTime>(
		              this->alloc)});

		this->globals->define(
		    "now",
		    // Value{.data = std::make_shared<dara::backend::BuiltinClock>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinNow>(
		              this->alloc)});

		// this->env->define(
		this->globals->define(
		    "len",
		    // Value{.data = std::make_shared<dara::backend::BuiltinLen>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinLen>(
		              this->alloc)});

		// this->env->define(
		this->globals->define(
		    "type",
		    // Value{.data = std::make_shared<dara::backend::BuiltinType>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinType>(
		              this->alloc)});

		// this->env->define(
		this->globals->define(
		    "assert",
		    // Value{.data = std::make_shared<dara::backend::BuiltinAssert>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinAssert>(
		              this->alloc)});
		// this->env->define(
		this->globals->define(
		    "props",
		    // Value{.data = std::make_shared<dara::backend::BuiltinProps>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinProps>(
		              this->alloc)});
		// this->env->define(
		this->globals->define(
		    //"id", Value{.data =
		    // std::make_shared<dara::backend::BuiltinId>()});
		    "id", Value{.data = std::allocate_shared<dara::backend::BuiltinId>(
		                    this->alloc)});
		// this->env->define(
		this->globals->define(
		    "is_a",
		    // Value{.data = std::make_shared<dara::backend::BuiltinIs_A>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinIs_A>(
		              this->alloc)});
		// this->env->define(
		this->globals->define(
		    "is_proper",
		    // Value{.data =
		    // std::make_shared<dara::backend::BuiltinIs_Proper>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinIs_Proper>(
		              this->alloc)});
		this->globals->define(
		    "require",
		    // Value{.data =
		    // std::make_shared<dara::backend::BuiltinRequire>()});
		    Value{.data = std::allocate_shared<dara::backend::BuiltinRequire>(
		              this->alloc)});
		this->globals->define(
		    "zip",
		    Value{.data = std::allocate_shared<dara::backend::BuiltinZip>(
		              this->alloc)});
		this->globals->define(
		    "breakpoint",
		    Value{.data =
		              std::allocate_shared<dara::backend::BuiltinBreakPoint>(
		                  this->alloc)});
	}

	// void define_io_class(Interpreter& interpreter) {
	// void define_io_class();

	void define_io_class() {
		std::shared_ptr<Class> object_class = nullptr;
		if (auto obj_opt = this->globals->get("Object")) {
			if (auto* cls_ptr =
			        std::get_if<std::shared_ptr<Class>>(&obj_opt->data)) {
				object_class = *cls_ptr;
			}
		}

		// const auto alloc = this->get_allocator();
		const auto alloc = this->get_allocator();
		std::unordered_map<std::string, Value> file_members;
		auto file_class = std::allocate_shared<Class>(
		    alloc, "File", nullptr, std::vector<std::shared_ptr<Class>>{},
		    std::move(file_members));

		std::unordered_map<std::string, Value> io_members;
		auto io_class = std::allocate_shared<Class>(
		    alloc, "IO", nullptr, std::vector<std::shared_ptr<Class>>{},
		    std::move(io_members));

		std::shared_ptr<Callable> open_fn =
		    std::allocate_shared<BuiltinIoOpen>(alloc, file_class);
		io_class->set_static("open", Value{.data = std::move(open_fn)});

		// interpreter.get_environment()->define("File",
		// this->get_environment()->define("File",
		this->globals->define("File", Value{.data = file_class});
		this->globals->define("IO", Value{.data = io_class});
		// interpreter.get_environment()->define("IO", Value{.data = io_class});
	}

	// bool is_truthy(const Value& val);
	struct EnvironmentGuard {
		Interpreter* interpreter;
		std::shared_ptr<Environment> previous_env;

		EnvironmentGuard(Interpreter* interp,
		                 std::shared_ptr<Environment> new_env)
		    : interpreter(interp), previous_env(interp->env) {
			interpreter->env = new_env;  // 切り替え
		}

		~EnvironmentGuard() {
			interpreter->env = previous_env;  // デストラクタで必ず復元！
		}
	};
};

}  // namespace dara::backend
