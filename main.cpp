/* main.cpp */
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "ast.hpp"
#include "interpreter.hpp"
#include "linenoise.hpp"
#include "logger.hpp"
#include "parser.hpp"
#include "printer.hpp"
#include "repl.hpp"
#include "utils.hpp"

#define PRINT_LINE() \
	std::cout << "Line: " << __LINE__ << " (in " << __FILE__ << ")" << std::endl

using namespace dara::ast;
using namespace dara::core;

void attach_default_debugger(dara::backend::Interpreter& interpreter) {
	interpreter.debug.set_breakpoint_handler([](dara::backend::Interpreter& interp) {
		dara::frontend::ReplOptions dbg_opts;
		dbg_opts.prompt = "(dara-dbg) >> ";
		dbg_opts.banner = std::format(
		    "--- breakpoint hit at {} (type 'continue' or Ctrl-D to resume) ---\n",
		    interp.debug.format_breakpoint_location(interp.source_manager));
		dbg_opts.exit_command = "continue";
		dbg_opts.enable_graphviz = false;
		dbg_opts.show_status = false;
		dara::frontend::run_cli_repl(interp, dbg_opts);
	});
}

void run_file(const char* file_path) {
	DotPrinter dotprinter;
	std::string file_name = "main_run";
	std::ifstream file(file_path);
	if (!file.is_open()) {
		std::cerr << "Could not open file: " << file_path << std::endl;
		std::exit(74);
	}

	std::stringstream buffer;
	buffer << file.rdbuf();
	std::string source_code = buffer.str();

	dara::backend::Interpreter interpreter;
	attach_default_debugger(interpreter);
	uint16_t file_id =
	    interpreter.source_manager.load_file(file_path, source_code);
	Source* s = interpreter.source_manager.get_source(file_id);

	// Source s(source_code.c_str()); //(***)
	// Source s(source_code.c_str(), std::string(file_path), 0);
	dara::frontend::Parser p(s);
	// dara::frontend::Parser p(&s);
	// dara::backend::Interpreter interpreter;
	interpreter.dir_stack.push_back(
	    std::filesystem::absolute(file_path).parent_path());

	try {
		auto program_res = p.program();
		if (!program_res) {
			// std::cerr << "syntax error: " << program_res.error().message
			// std::cerr << "syntax error: " <<
			// program_res.error().to_string(*s)
			std::cerr << program_res.error().to_string(*s) << "\n";
			return;
		} else {
			// std::cout << "syntax ok: " << file_path << std::endl;
		}
		Program program = std::move(program_res.value());

		std::string dot_result = dotprinter.print(&program);
		// tempolary off
		///
		// auto save_res =
		//     save_to_file(std::format("./{}.dot", file_name), dot_result);
		// if (!save_res) {
		//     std::cerr << "failed to save dot file Error: " <<
		//     save_res.error()
		//               << "\n";
		// } else {
		//     //
		//     //std::cout << "graphviz ok: " << file_path << std::endl;
		// }
		///
		if (!convert_dot_to_png(dot_result,
		                        std::format("./{}.png", file_name))) {
			std::cerr << "failed to convert png file Error: " << "\n";
		}

		for (const auto& decl : program.declarations) {
			auto val = interpreter.exec(decl.get());
			if (!val) {
				// std::cerr << "Interpreter Error: " << val.error().message
				// std::cerr << "Interpreter Error: " <<
				// val.error().to_string(s)
				uint16_t err_id = val.error().span.id;
				Source* err_source =
				    interpreter.source_manager.get_source(err_id);
				std::cerr << val.error().to_string(*err_source) << "\n";
				break;
			}
		}
	} catch (const dara::error::FatalSyntaxError& e) {
		std::cerr << e.to_string(*s) << std::endl;
		return std::exit(1);
	}
}

void run_repl() {
	dara::backend::Interpreter interpreter;
	interpreter.dir_stack.push_back(std::filesystem::current_path());
	attach_default_debugger(interpreter);
	dara::frontend::ReplOptions opts;
	opts.show_status = true;
	dara::frontend::run_cli_repl(interpreter, opts);
	std::cout << "bye.\n";
}

/*
void run_repl() {
    dara::backend::Interpreter interpreter;
    interpreter.dir_stack.push_back(std::filesystem::current_path());
    // DotPrinter printer;
    linenoise::SetHistoryMaxLen(100);
    std::string file_name = "main_repl";

    std::cout << "--------------------------\n";
    std::cout << "welcome to Dara REPL\n";
    std::cout << "(Press Ctrl-D or type 'exit' to quit)\n";
    std::cout << "--------------------------\n";

    std::string input;

    while (true) {
        DotPrinter dotprinter;
        std::string line;
        bool quit = linenoise::Readline(">> ", input);
        if (quit) {
            break;
        }
        if (!input.empty()) {
            linenoise::AddHistory(input.c_str());
        }
        if (input == "exit" || input == "quit") {
            break;
        }
        if (input.empty()) {
            continue;
        }

        try {
            Source s(input.c_str());
            dara::frontend::Parser parser(&s);
            // std::vector<std::unique_ptr<dara::Decl>> program_ast;
            Program program;
            // auto res = parse_expr(&s);

            //main loop
            while (!s.isEnd()) {
                s.skip_whitespace();

                // auto space_res = s.skip_whitespace();
                // if (!space_res) {
                //	std::cerr << "syntax error: " << space_res.error().message
                //	          << "\n";
                //	return;
                // }

                dara::lexer::spaces(&s);
                if (s.isEnd()) {
                    break;
                }

                ///
                //auto res = parser.decl();
                // auto res = parser.program();
                //if (!res.has_value()) {
                //    std::cerr << "Error: " << res.error().message << "\n";
                //    program.declarations.clear();
                //    // continue;
                //    break;
                //}
                //program.declarations.push_back(std::move(res.value()));
                ///

                auto program_res = parser.program();
                if (!program_res) {
                    std::cerr << "syntax error: " << program_res.error().message
                              << "\n";
                    return;
                }
                program = std::move(program_res.value());
            }
            if (program.declarations.empty()) {
                continue;
            }

            // std::string dot_result = dotprinter.print(program.declarations);
            std::string dot_result = dotprinter.print(&program);

            auto save_res =
                save_to_file(std::format("./{}.dot", file_name), dot_result);

            if (!save_res) {
                // MESSAGE("failed to save dot file.", save_res.error());
                std::cerr << "failed to save dot file Error: "
                          << save_res.error() << "\n";
            }

            if (!convert_dot_to_png(dot_result,
                                    std::format("./{}.png", file_name))) {
                std::cerr << "failed to convert png file Error: " << "\n";
            }

            for (const auto& decl : program.declarations) {
                auto val = interpreter.exec(decl.get());
                if (!val) {
                    // std::cerr << "Interpreter Error: " << val.error().message
                    std::cerr << val.error().message << "\n";
                    break;
                }
            }

            std::cout << "status : success\n";

        } catch (const std::exception& e) {
            // PRINT_LINE();
            std::cerr << "Fatal Error: " << e.what() << std::endl;
        }

        // auto val = interpreter.eval(res.value().get());
    }

    std::cout << "bye. \n";
}
*/

int main(int argc, char* argv[]) {
	// TraceGuard::enabled = true;
	if (argc == 1) {
		run_repl();
	} else if (argc == 2) {
		run_file(argv[1]);
	} else {
		std::cerr << "Usage: cppdara [script_file]" << std::endl;
		return 64;
	}
	return 0;
}
