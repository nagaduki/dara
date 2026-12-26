/* repl.cpp */
#include "repl.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <format>
#include <iostream>
#include <string_view>
#include <unordered_set>

#include "error.hpp"
#include "instance.hpp"
#include "linenoise.hpp"
#include "parser.hpp"
#include "printer.hpp"
#include "utils.hpp"

namespace dara::frontend {

using namespace dara::ast;
using namespace dara::core;

bool is_blank(const std::string& s) {
	return std::all_of(s.begin(), s.end(),
	                   [](unsigned char c) { return std::isspace(c) != 0; });
}

bool is_builtin_entry(const std::string& scope_name, const std::string_view name,
                      const dara::backend::Value& val) {
	//
	if (scope_name != "global") {
		return false;
	}
	static const std::unordered_set<std::string_view> builtin_classes = {
	//static const dara::backend::PmrStringSet builtin_classes = {
	    "Object", "IO", "File"};

	if (std::holds_alternative<std::shared_ptr<dara::backend::Class>>(
	        val.data) &&
	    builtin_classes.contains(name)) {
		return true;
	}
	if (const auto* callable =
	        std::get_if<std::shared_ptr<dara::backend::Callable>>(&val.data)) {
		if (*callable && (*callable)->to_string().starts_with("<native fn")) {
			return true;
		}
	}
	return false;
}

std::string format_value_for_env(const dara::backend::Value& val) {
	if (const auto* inst_ptr =
	        std::get_if<std::shared_ptr<dara::backend::Instance>>(&val.data)) {
		if (!(*inst_ptr)) {
			return "<null instance>";
		}
		auto cls = (*inst_ptr)->get_class();
		// std::string cls_name = cls ? cls->name : "anonymous";
		//std::string_view cls_name = cls ? cls->name : "anonymous";
		std::string_view cls_name = cls ? cls->name_view() : "anonymous";


		const auto& fields = (*inst_ptr)->get_fields();
		if (fields.empty()) {
			return std::format("<instance of {}>", cls_name);
		}
		std::vector<std::pair<std::string, std::string>> sorted_fields;
		sorted_fields.reserve(fields.size());
		for (const auto& [fname, fval] : fields) {
			// sorted_fields.emplace_back(fname,
			// dara::backend::to_string(fval));
			sorted_fields.emplace_back(std::string(fname.data(), fname.size()),
			                           dara::backend::to_string(fval));
		}
		std::sort(
		    sorted_fields.begin(), sorted_fields.end(),
		    [](const auto& a, const auto& b) { return a.first < b.first; });
		std::string res = std::format("<instance of {} {{ ", cls_name);
		for (size_t i = 0; i < sorted_fields.size(); ++i) {
			if (i > 0) res += ", ";
			res += sorted_fields[i].first + ": " + sorted_fields[i].second;
		}
		res += " }>";
		return res;
	}
	return dara::backend::to_string(val);
}

void print_scopes(const std::vector<ScopeSnapshot>& scopes, std::ostream& out) {
	for (const auto& scope : scopes) {
		out << "=== " << scope.scope_name << " ===\n";
		if (scope.entries.empty()) {
			out << " (empty)\n";
		} else {
			for (const auto& [name, val_str] : scope.entries) {
				out << " " << name << " : " << val_str << "\n";
			}
		}
	}
}

ReplCore::ReplCore(dara::backend::Interpreter& interpreter,
                   std::string exit_command, bool enable_graphviz)
    : interpreter(interpreter),
      exit_command(std::move(exit_command)),
      enable_graphviz(linenoise::enableRawMode) {}

// std::vector<ScopeSnapshot> ReplCore::inspect_scopes() const {
std::vector<ScopeSnapshot> ReplCore::inspect_scopes(
    bool include_builtins) const {
	std::vector<ScopeSnapshot> snapshots;
	auto current = this->interpreter.get_environment();
	size_t depth = 0;

	while (current != nullptr) {
		ScopeSnapshot snap;
		if (current->get_enclosing() == nullptr) {
			snap.scope_name = "global";
		} else if (depth == 0) {
			snap.scope_name = "local";
		} else {
			snap.scope_name = std::format("enclosing[{}]", depth);
		}

		const auto& vars = current->get_all_values();
		snap.entries.reserve(vars.size());
		for (const auto& [name, val] : vars) {
			if (!include_builtins &&
			    is_builtin_entry(snap.scope_name, name, val)) {
				continue;
			}

			// snap.entries.emplace_back(name, dara::backend::to_string(val));
			//snap.entries.emplace_back(name, format_value_for_env(val));
			snap.entries.emplace_back(std::string(name.data(), name.size()), format_value_for_env(val));
		}
		std::sort(
		    snap.entries.begin(), snap.entries.end(),
		    [](const auto& a, const auto& b) { return a.first < b.first; });
		snapshots.push_back(std::move(snap));
		current = current->get_enclosing();
		++depth;
	}
	return snapshots;
}

StepResult ReplCore::step(const std::string& input, std::ostream& out,
                          std::ostream& err) {
	if (is_blank(input)) {
		return {StepAction::Continue, true};
	}

	if (input == this->exit_command || input == "quit") {
		return {StepAction::Exit, true};
	}

	if (input == ":env") {
		print_scopes(this->inspect_scopes(false), out);
		return {StepAction::Continue, true};
	}
	if (input == ":env all") {
		print_scopes(this->inspect_scopes(true), out);
		return {StepAction::Continue, true};
	}

	dara::backend::Interpreter::OutputGuard out_guard(&this->interpreter, out);
	std::string source_name = std::format("<repl:{}>", this->line_no++);
	uint16_t file_id =
	    this->interpreter.source_manager.load_file(source_name, input);

	Source* s = this->interpreter.source_manager.get_source(file_id);

	try {
		//
		Parser parser(s);
		auto program_res = parser.program();
		if (!program_res) {
			err << program_res.error().to_string(*s) << "\n";
			return {StepAction::Continue, false};
		}
		this->interpreter.module_asts.push_back(std::move(program_res.value()));
		const Program& program = this->interpreter.module_asts.back();

		if (program.declarations.empty()) {
			return {StepAction::Continue, true};
		}

		if (this->enable_graphviz) {
			DotPrinter dotprinter;
			std::string dot_result = dotprinter.print(&program);
			if (auto save_res = save_to_file("./main_repl.dot", dot_result);
			    !save_res) {
				err << "failed to save dot file Error: " << save_res.error()
				    << "\n";
			}
			if (!convert_dot_to_png(dot_result, "./main_repl.png")) {
				err << "failed to convert png file Error\n";
			}
		}
		for (const auto& decl : program.declarations) {
			auto val = this->interpreter.exec(decl.get());
			if (!val) {
				err << this->interpreter.format_error(val.error()) << "\n";
				return {StepAction::Continue, true};
			}
		}
		return {StepAction::Continue, true};
	} catch (const dara::error::FatalSyntaxError& e) {
		err << e.to_string(*s) << "\n";
		return {StepAction::Continue, false};
	} catch (const std::exception& e) {
		err << "Fatal Error: " << e.what() << "\n";
		return {StepAction::Continue, false};
	}
}

void run_cli_repl(dara::backend::Interpreter& interpreter,
                  const ReplOptions& options) {
	//
	linenoise::SetHistoryMaxLen(100);

	if (!options.banner.empty()) {
		std::cout << options.banner;
	}

	ReplCore core(interpreter, options.exit_command, options.enable_graphviz);

	while (true) {
		std::string input;
		bool eof = linenoise::Readline(options.prompt.c_str(), input);
		if (eof) {
			break;
		}
		if (is_blank(input)) {
			continue;
		}
		if (input != options.exit_command && input != "quit") {
			linenoise::AddHistory(input.c_str());
		}
		StepResult res = core.step(input, std::cout, std::cerr);
		if (res.action == StepAction::Exit) {
			break;
		}
		if (res.ok && options.show_status) {
			std::cout << "status : success\n";
		}
	}
}

/*
bool eval_repl_input(dara::backend::Interpreter& interpreter,
                     const std::string& input, const std::string&
source_name, bool enable_graphviz) { uint16_t file_id =
interpreter.source_manager.load_file(source_name, input);
    // 1121
    Source* s = interpreter.source_manager.get_source(file_id);

    try {
        Parser parser(s);
        auto program_res = parser.program();
        if (!program_res) {
            std::cerr << program_res.error().to_string(*s) << "\n";
            return false;
        }

        interpreter.module_asts.push_back(std::move(program_res.value()));
        const Program& program = interpreter.module_asts.back();

        if (program.declarations.empty()) {
            return true;
        }

        if () {
        }
    }
}
*/
}  // namespace dara::frontend
