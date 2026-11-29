/* repl.hpp */
#pragma once

#include <iosfwd>
#include <string>
#include <utility>
#include <vector>

#include "interpreter.hpp"

namespace dara::frontend {

enum class StepAction { Continue, Exit };

struct StepResult {
	StepAction action = StepAction::Continue;
	bool ok = true;
};

struct ScopeSnapshot {
	std::string scope_name;
	std::vector<std::pair<std::string, std::string>> entries;
};

struct ReplOptions {
	std::string prompt = ">> ";
	std::string banner =
	    "--------------------------\n"
	    "welcome to Dara REPL\n"
	    "(Press Ctrl-D or type 'exit' to quit)\n"
	    "--------------------------\n";
	std::string exit_command = "exit";
	bool enable_graphviz = false;
	bool show_status = false;
};

class ReplCore {
   public:
	explicit ReplCore(dara::backend::Interpreter& interpreter,
	                  std::string exit_command = "exit",
	                  bool enable_graphviz = false);

	StepResult step(const std::string& input, std::ostream& out,
	                std::ostream& err);

	//std::vector<ScopeSnapshot> inspect_scopes() const;
	std::vector<ScopeSnapshot> inspect_scopes(bool include_builtins = false) const;

   private:
	dara::backend::Interpreter& interpreter;
	std::string exit_command;
	bool enable_graphviz;
	size_t line_no = 1;
};

bool eval_repl_input(dara::backend::Interpreter& interpreter,
                     const std::string& input,
                     const std::string& source_name = "<repl>",
                     bool enable_graphviz = false);

void run_repl_session(dara::backend::Interpreter& interpreter,
                      const ReplOptions& options = {});

void run_cli_repl(dara::backend::Interpreter& interpreter,
                      const ReplOptions& options = {});
}  // namespace dara::frontend
