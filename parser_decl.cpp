/* parser_decl.cpp */

#include <expected>
#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>

#include "ast.hpp"
#include "combinator.hpp"
#include "error.hpp"
#include "lexer.hpp"
#include "logger.hpp"
#include "parser.hpp"
#include "source.hpp"

using namespace dara::combinator;
using namespace dara::lexer;
using namespace dara::ast;
using namespace dara::log;
using namespace dara::core;

#define PRINT_LINE() \
	std::cout << "Line: " << __LINE__ << " (in " << __FILE__ << ")" << std::endl

namespace dara::frontend {

std::expected<std::unique_ptr<Decl>, dara::error::SyntaxError>
Parser::var_decl() {
	this->s->skip_whitespace();

	// auto space_res = this->s->skip_whitespace();
	// if (!space_res) {
	//	return std::unexpected(space_res.error());
	// }

	// int line = this->s->line;
	// int col = this->s->col;

	size_t start = s->get_current();
	// variable name
	auto var_res = identifier(s);

	if (!var_res) return std::unexpected(var_res.error());

	if (!sym('=')(this->s))
		return std::unexpected(
		    this->s->make_error("expected '=' after variable"));

	auto expr_res = this->expr();
	if (!expr_res) {
		return std::unexpected(expr_res.error());
	}

	/*
	if (this->function_depth > 0 &&
	    // std::holds_alternative<dara::FunctionExpr>(expr_res.value()->value))
	{ std::holds_alternative<FunctionExpr>((*expr_res)->value)) { return
	std::unexpected(this->s->make_error( "cannnot assign a function to a
	variable insdie a local scope "));
	}
	*/

	if (!Semicolon(this->s)) {
		// PRINT_LINE();
		return std::unexpected(this->s->make_error(
		    "expected ';' at the end of let statement."));  //(*)
	}

	size_t end = s->get_current();
	return std::make_unique<Decl>(
	    Decl{.value = VarDecl{.name = var_res.value(),
	                          .initializer = std::move(expr_res.value())},
	         .span = Span{start, end}});
}

std::expected<std::unique_ptr<Decl>, dara::error::SyntaxError>
Parser::fn_decl() {
	this->s->skip_whitespace();
	// auto space_res = this->s->skip_whitespace();
	// if (!space_res) {
	//	return std::unexpected(space_res.error());
	// }

	// global check //
	/*
	if (this->function_depth > 0) {
	    return std::unexpected(this->s->make_error(
	        "Named function declaration are only allowed at the top
	level"));
	}
	*/

	size_t start = s->get_current();
	size_t end = start + 1;

	auto name_res = identifier(this->s);
	end = s->get_current();

	if (!name_res) {
		// return std::unexpected(this->s->make_error("Expected function name",
		// Span{start,end}));
		return std::unexpected(this->s->make_error("Expected function name"));
	}
	// std::string name = name_res.value();
	dara::ast::Identifier name = name_res.value();

	if (!LParen(this->s)) {
		return std::unexpected(
		    this->s->make_error("Expected '(' after funtion name"));
	}

	// std::vector<std::string> parameters;
	std::vector<dara::ast::Identifier> parameters;

	if (!RParen(this->s)) {
		do {
			auto param_res = identifier(this->s);
			if (!param_res) {
				return std::unexpected(param_res.error());
			}
			parameters.push_back(param_res.value());
		} while (Comma(this->s));

		if (!RParen(this->s)) {
			return std::unexpected(
			    this->s->make_error("Expected ')' after parameter"));
		}
	}

	if (!LBrace(this->s)) {
		return std::unexpected(
		    this->s->make_error("Expected '{' after parameter"));
	}

	std::vector<std::unique_ptr<Decl>> body;

	//FunctionDepthGuard guard(this->function_depth, this->loop_depth);
    auto lambda_guard = this->enter_lambda_body();

	while (!RBrace(this->s) && !this->s->isEnd()) {
		auto decl_res = this->decl();

		if (!decl_res) {
			return std::unexpected(decl_res.error());
		}
		body.push_back(std::move(decl_res.value()));
	}

	end = s->get_current();

	auto function_expr = std::make_unique<Expr>();
	function_expr->value = FunctionExpr{std::move(parameters), std::move(body)};
	function_expr->span = dara::core::Span{start, end};

	return std::make_unique<Decl>(
	    Decl{.value = VarDecl{std::move(name), std::move(function_expr)},
	         .span = Span{start, end}});
}

std::optional<std::string> parse_overloadable_operator(dara::core::Source* s) {
	//static const std::vector<std::string> ops = {
	//    ">>", "<<", "==", "!=", "<=", ">=", "..", "+",
	//    "-",  "*",  "/",  "^",  "|",  "<",  ">"};
	static const std::vector<std::string> ops = {
	    ">>", "<<", "==", "!=", "<=", ">=", "..", "+",
	    "-",  "*",  "/",  "^",  /*"|",*/  "<",  ">"};

	for (const auto& op : ops) {
		dara::core::Source backup = *s;
		if (dara::lexer::sym(op)(s)) {
			return op;
		}
		*s = backup;
	}
	return std::nullopt;
}

// class_decl in parser_decl
// __class_decl__//
std::expected<std::unique_ptr<Decl>, dara::error::SyntaxError>
Parser::class_decl() {
	this->s->skip_whitespace();
	size_t start = s->get_current();
	size_t end = start + 1;

	auto name_res = identifier(this->s);
	if (!name_res) {
		return std::unexpected(this->s->make_error("Expected class name"));
	}

	// dara::ast::Identifier class_name = name_res.value();
	// std::unique_ptr<Expr> super = nullptr;

	// __class_decl__Extend__
	dara::ast::Identifier class_name = name_res.value();
	std::unique_ptr<Expr> super = nullptr;

	if (Extends(this->s)) {
		size_t super_start = s->get_current();
		auto super_name_res = identifier(this->s);
		if (!super_name_res) {
			return std::unexpected(this->s->make_error(
			    //"Expected super class name after 'extends'", Span{start,
			    // end}));
			    "Expected super class name after 'extends'"));
		}
		size_t super_end = s->get_current();
		auto var_expr = std::make_unique<Expr>();
		var_expr->value = VarExpr{.name = super_name_res.value()};
		var_expr->span = Span{super_start, super_end};
		super = std::move(var_expr);
	}

	// __class_decl__mixin__
	std::vector<std::unique_ptr<Expr>> mixins;
	if (With(this->s)) {
		do {
			size_t mix_start = s->get_current();
			auto mixin_res = identifier(this->s);
			end = s->get_current();
			if (!mixin_res) {
				return std::unexpected(this->s->make_error(
				    "Expected mixin name after 'with'", Span{start, end}));
			}
			size_t mix_end = s->get_current();
			auto var_expr = std::make_unique<Expr>();
			var_expr->value = VarExpr{.name = mixin_res.value()};
			var_expr->span = Span{mix_start, mix_end};
			mixins.push_back(std::move(var_expr));

		} while (Comma(this->s));
	}

	if (!LBrace(this->s)) {
		return std::unexpected(
		    this->s->make_error("Expected '{' before class body"));
	}

	// __class_decl__fields__
	std::vector<FieldDecl> fields;
	std::vector<FieldDecl> static_fields;
	std::vector<MethodDecl> methods;
	std::vector<MethodDecl> static_methods;

	while (!RBrace(this->s) && !this->s->isEnd()) {
		this->s->skip_whitespace();
		size_t member_start = s->get_current();
		// Identifier field_name;
		//  bool is_static = false;
		// bool is_static_field = false;

		if (Let(this->s)) {
			this->s->skip_whitespace();
			auto field_name_res = identifier(this->s);

			if (!field_name_res) {
				return std::unexpected(
				    this->s->make_error("Expected field name after 'let'"));
			}

			const std::string& field_name = field_name_res->lexeme;
			for (const auto& existing_f : fields) {
				if (existing_f.name.lexeme == field_name_res->lexeme) {
					return std::unexpected(this->s->make_error(
					    "duplicate field '" + field_name_res->lexeme +
					    "' in class '" + class_name.lexeme + "'"));
				}
			}
			for (const auto& existing_m : methods) {
				if (existing_m.name.lexeme == field_name_res->lexeme) {
					return std::unexpected(this->s->make_error(
					    "field '" + field_name_res->lexeme +
					    "' conflicts wtih method off the same name in class '" +
					    class_name.lexeme + "'"));
				}
			}

			this->s->skip_whitespace();
			// dara::ast::Expr
			std::unique_ptr<Expr> initializer = nullptr;
			if (Assign(this->s)) {
				this->s->skip_whitespace();
				auto expr_res = this->expr();
				if (!expr_res) {
					return std::unexpected(expr_res.error());
				}
				initializer = std::move(expr_res.value());
			}
			if (!Semicolon(this->s)) {
				return std::unexpected(this->s->make_error(
				    "expected ';' at the end of let statement in class"));
			}
			size_t field_end = s->get_current();

			// field_name = field_name_res.value();

			// auto field_stmt_node = std::make_unique<Decl>();
			// size_t method_end = s->get_current();

			// field_stmt_node =
			// FunctionExpr{std::move(parameters), std::move(body)};
			// dara::ast::FieldDecl{.name = std::move(field_name_res->lexeme),
			//                      .initializer = std::move(initializer)};
			// field_stmt_node->span = Span{method_start, method_end};

			// fields.push_back(field_stmt_node.value());

			fields.push_back(dara::ast::FieldDecl{
			    // static_fields.push_back(dara::ast::FieldDecl{
			    .name = std::move(field_name_res.value()),
			    .initializer = std::move(initializer),
			    .span = Span{member_start, field_end, this->s->get_id()}});

			// auto fn_expr_node = std::make_unique<Expr>();
			// fn_expr_node->value =
			//     FunctionExpr{std::move(parameters), std::move(body)};
			// fn_expr_node->span = Span{method_start, method_end};
			continue;
		}

		//__class_decl__static_field_and_method__

		Identifier method_name;
		// bool is_static_method = false;
		bool is_static_method = false;

		//
		//

		if (Static(this->s)) {
			is_static_method = true;
			this->s->skip_whitespace();

			if (Let(this->s)) {
				this->s->skip_whitespace();
				auto static_field_name_res = identifier(this->s);
				if (!static_field_name_res) {
					return std::unexpected(this->s->make_error(
					    "expected field name after 'static let'"));
				}
				const std::string& static_field_name =
				    static_field_name_res->lexeme;
				for (const auto& existing_sf : static_fields) {
					if (existing_sf.name.lexeme == static_field_name) {
						return std::unexpected(this->s->make_error(
						    "duplicate static field '" + static_field_name +
						    "' in class '" + class_name.lexeme + "'"));
					}
				}
				for (const auto& existing_sm : static_methods) {
					if (existing_sm.name.lexeme == static_field_name) {
						return std::unexpected(this->s->make_error(
						    "static field '" + static_field_name +
						    "' conflicts with static method of the same name "
						    "in class '" +
						    class_name.lexeme + "'"));
					}
				}

				this->s->skip_whitespace();
				if (!Assign(this->s)) {
					return std::unexpected(
					    this->s->make_error("expected '=' and initializer for "
					                        "'static let' field '" +
					                        static_field_name + "' in class '" +
					                        class_name.lexeme + "'"));
				}

				this->s->skip_whitespace();
				auto expr_res = this->expr();
				if (!expr_res) {
					return std::unexpected(expr_res.error());
				}

				if (!Semicolon(this->s)) {
					return std::unexpected(this->s->make_error(
					    "expected ';' at the end of let statement in class"));
				}
				size_t static_field_end = s->get_current();

				// fields.push_back(dara::ast::FieldDecl{
				static_fields.push_back(dara::ast::FieldDecl{
				    .name = std::move(static_field_name_res.value()),
				    .initializer = std::move(expr_res.value()),
				    .span = Span{member_start, static_field_end,
				                 this->s->get_id()}});

				continue;
			}
		}

		// Identifier method_name;
		// bool is_static_method = false;
		//   __B-2__
		if (Static(this->s)) {
			is_static_method = true;
			this->s->skip_whitespace();
			if (!Function(this->s)) {
				return std::unexpected(this->s->make_error(
				    "Expected 'fn' before method declaration"));
			}

			// method_name_res
			auto method_name_res = identifier(this->s);
			if (!method_name_res) {
				return std::unexpected(this->s->make_error(
				    "Expected method name after 'static fn'"));
			}

			method_name = method_name_res.value();
		} else if (Function(this->s)) {
			// __C-1__
			auto method_name_res = identifier(this->s);
			if (!method_name_res) {
				return std::unexpected(
				    this->s->make_error("Expected mathod name after 'fn'"));
			}

			// std::string method_name = method_name_res.value();
			method_name = method_name_res.value();

			// 1201
			if (method_name.lexeme == "operator") {
				if (is_static_method) {
					return std::unexpected(this->s->make_error(
					    "Operator overload cannnot be static"));
				}
				auto op_opt = parse_overloadable_operator(this->s);
				if (!op_opt) {
					return std::unexpected(this->s->make_error(
					    "expected overloadable operator after 'operator'"));
				}
				method_name.lexeme = "operator" + *op_opt;
				method_name.span.end = this->s->get_current();
			}

		} else {
			// __C-2__ Constructor without fn
			auto method_name_res = identifier(this->s);
			if (!method_name_res) {
				return std::unexpected(this->s->make_error(
				    "Expected 'fn', 'static', or constructor declaration"));
			}
			method_name = method_name_res.value();

			// if (method_name != class_name) {
			if (method_name.lexeme != class_name.lexeme) {
				return std::unexpected(this->s->make_error(
				    "Missing 'fn' for method, or constructor name '" +
				    method_name.lexeme + "' does not match class name '" +
				    class_name.lexeme + "'"));
			}
		}

		// check conflicts
		// if (is_static) {
		if (is_static_method) {
			for (const auto& existing_static_field : static_fields) {
				if (existing_static_field.name.lexeme == method_name.lexeme) {
					return std::unexpected(this->s->make_error(
					    "static method '" + method_name.lexeme +
					    "' confilicts with static field of the same name in "
					    "class '" +
					    class_name.lexeme + "'"));
				}
			}
			for (const auto& existing_static_method : static_methods) {
				if (existing_static_method.name.lexeme == method_name.lexeme) {
					return std::unexpected(this->s->make_error(
					    "duplicate static method '" + method_name.lexeme +
					    "in class '" + class_name.lexeme + "'"));
				}
			}
		} else if (method_name.lexeme != class_name.lexeme) {
			for (const auto& existing_field : fields) {
				if (existing_field.name.lexeme == method_name.lexeme) {
					return std::unexpected(this->s->make_error(
					    "method '" + method_name.lexeme +
					    "' confilicts with field of the same name in "
					    "class '" +
					    class_name.lexeme + "'"));
				}
			}
			for (const auto& existing_method : methods) {
				if (existing_method.name.lexeme == method_name.lexeme) {
					return std::unexpected(this->s->make_error(
					    "duplicate static method '" + method_name.lexeme +
					    "in class '" + class_name.lexeme + "'"));
				}
			}
		}
		// -----
		// parse method parameter and body {...}
		// -----
		if (!LParen(this->s)) {
			return std::unexpected(
			    this->s->make_error("Expected '(' after method name"));
		}

		// std::vector<std::string> parameters;
		std::vector<dara::ast::Identifier> parameters;
		if (!RParen(this->s)) {
			do {
				auto param_res = identifier(this->s);
				if (!param_res) {
					return std::unexpected(param_res.error());
				}
				parameters.push_back(param_res.value());
			} while (Comma(this->s));
			if (!RParen(this->s)) {
				return std::unexpected(
				    this->s->make_error("Expected ')' after	parameter"));
			}
		}

		//FunctionDepthGuard guard(this->function_depth, this->loop_depth);
        auto lambda_guard = this->enter_lambda_body();

		auto block_res = this->block_stmt();
		if (!block_res) {
			return std::unexpected(block_res.error());
		}

		//  2. 返ってきた Stmt から BlockStmt の中身 (vector<Decl>)
		//  を抽出する
		auto* stmt_ptr = block_res.value().get();
		// std::variant から BlockStmt を取り出す
		auto& block_stmt = std::get<BlockStmt>(stmt_ptr->value);
		// declarations をメソッドの body としてムーブする
		std::vector<std::unique_ptr<Decl>> body =
		    std::move(block_stmt.declarations);

		size_t method_end = s->get_current();
		Span member_span{member_start, method_end, this->s->get_id()};

		auto fn_expr_node = std::make_unique<Expr>();
		fn_expr_node->value =
		    FunctionExpr{std::move(parameters), std::move(body)};
		// fn_expr_node->span = Span{method_start, method_end};
		fn_expr_node->span = member_span;

		// method regist phase
		// if (is_static) {
		if (is_static_method) {
			static_methods.push_back(
			    MethodDecl{.name = std::move(method_name),
			               .function = std::move(fn_expr_node),
			               .span = member_span});
		} else {
			methods.push_back(MethodDecl{.name = std::move(method_name),
			                             .function = std::move(fn_expr_node),
			                             .span = member_span});
		}
	}
	auto class_decl_node =
	    ClassDecl{.name = std::move(class_name),
	              .super = std::move(super),
	              .mixins = std::move(mixins),
	              .fields = std::move(fields),                // fix
	              .static_fields = std::move(static_fields),  // fix
	              .methods = std::move(methods),
	              .static_methods = std::move(static_methods)};

	end = s->get_current();
	// Decl にラップして、std::expected (Result) として返す
	return std::make_unique<Decl>(
	    Decl{.value = std::move(class_decl_node),
	         .span = Span{start, end, this->s->get_id()}});
}

std::expected<std::unique_ptr<Decl>, dara::error::SyntaxError>
Parser::enum_decl() {
	this->s->skip_whitespace();
	size_t start = this->s->get_current();

	auto name_res = identifier(this->s);
	if (!name_res) {
		return std::unexpected(this->s->make_error("Expected enum name"));
	}
	dara::ast::Identifier enum_name = name_res.value();

	if (!LBrace(this->s)) {
		return std::unexpected(
		    this->s->make_error("Expected'{' before enum body"));
	}

	std::vector<dara::ast::Identifier> members;
	std::unordered_set<std::string> seen;

	if (!RBrace(this->s)) {
		while (true) {
			auto member_res = identifier(this->s);
			if (!member_res) {
				return std::unexpected(
				    this->s->make_error("Expected enum member name"));
			}
			if (seen.contains(member_res->lexeme)) {
				return std::unexpected(this->s->make_error(
				    "duplicate enum member '" + member_res->lexeme +
				    "' in enum '" + enum_name.lexeme));
				;
			}
            seen.insert(member_res->lexeme);
            members.push_back(std::move(member_res.value()));
			if (RBrace(this->s)) {
				break;
			}
			if (!Comma(this->s)) {
				return std::unexpected(this->s->make_error(
				    "expected '.' orr '}' in enum declaration"));
			}
			if (RBrace(this->s)) {
				break;
			}
		}
	}
	size_t end = this->s->get_current();
	return std::make_unique<Decl>(Decl{
	    .value =
	        EnumDecl{.name = std::move(enum_name), .members = move(members)},
	    .span = Span{start, end, this->s->get_id()}});
}

/*
Parser::class_decl() {
    this->s->skip_whitespace();
    // Source backup = *(this->s);

    size_t start = s->get_current();
    size_t end = start + 1;

    auto name_res = identifier(this->s);
    if (!name_res) {
        return std::unexpected(this->s->make_error("Expected class
name"));
    }

    // std::string class_name = name_res.value();
    dara::ast::Identifier class_name = name_res.value();
    std::unique_ptr<Expr> super = nullptr;

    if (Extends(this->s)) {
        size_t super_start = s->get_current();
        auto super_name_res = identifier(this->s);
        if (!super_name_res) {
            return std::unexpected(this->s->make_error(
                //"Expected super class name after 'extends'",
Span{start,
                // end}));
                "Expected super class name after 'extends'"));
        }
        size_t super_end = s->get_current();
        auto var_expr = std::make_unique<Expr>();
        var_expr->value = VarExpr{.name = super_name_res.value()};
        var_expr->span = Span{super_start, super_end};
        super = std::move(var_expr);
    }

    std::vector<std::unique_ptr<Expr>> mixins;

    if (With(this->s)) {
        do {
            size_t mix_start = s->get_current();
            auto mixin_res = identifier(this->s);
            end = s->get_current();
            if (!mixin_res) {
                return std::unexpected(this->s->make_error(
                    "Expected mixin name after 'with'", Span{start,
end}));
            }
            size_t mix_end = s->get_current();
            auto var_expr = std::make_unique<Expr>();
            var_expr->value = VarExpr{.name = mixin_res.value()};
            var_expr->span = Span{mix_start, mix_end};
            mixins.push_back(std::move(var_expr));

        } while (Comma(this->s));
    }

    if (!LBrace(this->s)) {
        return std::unexpected(
            this->s->make_error("Expected '{' before class body"));
    }

    std::vector<FieldDecl> fields;
    std::vector<FieldDecl> static_fields;
    std::vector<MethodDecl> methods;
    std::vector<MethodDecl> static_methods;

    std::unordered_set<std::string> instance_member_names;
    std::unordered_set<std::string> static_member_names;

    // this->s->skip_whitespace();
    while (!RBrace(this->s) && !this->s->isEnd()) {
        this->s->skip_whitespace();
        // size_t method_start = s->get_current();
        size_t member_start = s->get_current();
        // std::string method_name;
        // Identifier method_name;
        Identifier field_name;
        // bool is_static = false;

        bool is_static_field = false;

        if (Static(this->s)) {
            is_static_field = true;
            this->s->skip_whitespace();
            if (!Let(this->s)) {
                return std::unexpected(this->s->make_error(
                    "Expected 'let' before method declaration"));
            }

            // method_name_res
            auto static_field_name_res = identifier(this->s);
            if (!static_field_name_res) {
                return std::unexpected(this->s->make_error(
                    "Expected method name after 'static let'"));
            }
            size_t field_end = s->get_current();

            // field_name = static_field_name_res.value();
            static_fields.push_back(dara::ast::FieldDecl{
                .name = std::move(static_field_name_res.value()),
                //.initializer = std::move(initializer),
                .span = Span{member_start, field_end,
this->s->get_id()}});
            static_member_names.insert(static_field_name_res.value());

        } else if (Let(this->s)) {
            this->s->skip_whitespace();
            auto field_name_res = identifier(this->s);

            if (!field_name_res) {
                return std::unexpected(
                    this->s->make_error("Expected field name after
'let'"));
            }

            for (const auto& existing_f : fields) {
                if (existing_f.name.lexeme == field_name_res->lexeme) {
                    return std::unexpected(this->s->make_error(
                        "duplicate field '" + field_name_res->lexeme +
                        "' in class '" + class_name.lexeme + "'"));
                }
            }
            for (const auto& existing_m : methods) {
                if (existing_m.name.lexeme == field_name_res->lexeme) {
                    return std::unexpected(this->s->make_error(
                        "field '" + field_name_res->lexeme +
                        "' conflicts wtih method off the same name in
class
'" + class_name.lexeme + "'"));
                }
            }

            this->s->skip_whitespace();
            // dara::ast::Expr
            std::unique_ptr<Expr> initializer = nullptr;
            if (Assign(this->s)) {
                this->s->skip_whitespace();
                auto expr_res = this->expr();
                if (!expr_res) {
                    return std::unexpected(expr_res.error());
                }
                initializer = std::move(expr_res.value());
            }
            if (!Semicolon(this->s)) {
                return std::unexpected(this->s->make_error(
                    "expected ';' at the end of let statement in
class"));
            }
            size_t field_end = s->get_current();

            field_name = field_name_res.value();

            // auto field_stmt_node = std::make_unique<Decl>();
            // size_t method_end = s->get_current();

            // field_stmt_node =
            // FunctionExpr{std::move(parameters), std::move(body)};
            // dara::ast::FieldDecl{.name =
            std::move(field_name_res->lexeme),
                //                      .initializer =
                //                      std::move(initializer)};
                // field_stmt_node->span = Span{method_start,
method_end};

                // fields.push_back(field_stmt_node.value());

                fields.push_back(dara::ast::FieldDecl{
                    .name = std::move(field_name_res.value()),
                    .initializer = std::move(initializer),
                    .span =
                        Span{member_start, field_end,
this->s->get_id()}});

            // auto fn_expr_node = std::make_unique<Expr>();
            // fn_expr_node->value =
            //     FunctionExpr{std::move(parameters), std::move(body)};
            // fn_expr_node->span = Span{method_start, method_end};
            continue;
        }

        Identifier method_name;
        bool is_static_method = false;

        if (Static(this->s)) {
            is_static_method = true;
            this->s->skip_whitespace();
            if (!Function(this->s)) {
                return std::unexpected(this->s->make_error(
                    "Expected 'fn' before method declaration"));
            }

            // method_name_res
            auto method_name_res = identifier(this->s);
            if (!method_name_res) {
                return std::unexpected(this->s->make_error(
                    "Expected method name after 'static fn'"));
            }

            method_name = method_name_res.value();
        } else if (Function(this->s)) {
            auto method_name_res = identifier(this->s);
            if (!method_name_res) {
                return std::unexpected(
                    this->s->make_error("Expected mathod name after
'fn'"));
            }

            // std::string method_name = method_name_res.value();
            method_name = method_name_res.value();
        } else {
            auto method_name_res = identifier(this->s);
            if (!method_name_res) {
                return std::unexpected(this->s->make_error(
                    "Expected 'fn', 'static', or constructor
declaration"));
            }
            method_name = method_name_res.value();

            // if (method_name != class_name) {
            if (method_name.lexeme != class_name.lexeme) {
                return std::unexpected(this->s->make_error(
                    "Missing 'fn' for method, or constructor name '" +
                    method_name.lexeme + "' does not match class name '"
+ class_name.lexeme + "'"));
            }
        }

        if (!is_static && method_name.lexeme != class_name.lexeme) {
            for (const auto& existing_f : fields) {
                if (existing_f.name.lexeme == method_name.lexeme) {
                    return std::unexpected(this->s->make_error(
                        "method '" + method_name.lexeme +
                        "' confilict with field of the same name in
class "
                        "'" +
                        class_name.lexeme + "'"));
                }
            }
        }

        if (!LParen(this->s)) {
            return std::unexpected(
                this->s->make_error("Expected '(' after method name"));
        }

        // std::vector<std::string> parameters;
        std::vector<dara::ast::Identifier> parameters;
        if (!RParen(this->s)) {
            do {
                auto param_res = identifier(this->s);
                if (!param_res) {
                    return std::unexpected(param_res.error());
                }
                parameters.push_back(param_res.value());
            } while (Comma(this->s));
            if (!RParen(this->s)) {
                return std::unexpected(
                    this->s->make_error("Expected ')' after
parameter"));
            }
        }

        FunctionDepthGuard guard(this->function_depth,
this->loop_depth);

        //  1. 実績のある block_stmt() に '{ ... }' のパースを丸投げする
        // auto block_res = this->brace_stmt();
        auto block_res = this->block_stmt();
        if (!block_res) {
            return std::unexpected(block_res.error());
        }

        //  2. 返ってきた Stmt から BlockStmt の中身 (vector<Decl>)
        //  を抽出する
        auto* stmt_ptr = block_res.value().get();
        // std::variant から BlockStmt を取り出す
        auto& block_stmt = std::get<BlockStmt>(stmt_ptr->value);
        // declarations をメソッドの body としてムーブする
        std::vector<std::unique_ptr<Decl>> body =
            std::move(block_stmt.declarations);

        size_t method_end = s->get_current();
        Span member_span{member_start, method_end, this->s->get_id()};

        auto fn_expr_node = std::make_unique<Expr>();
        fn_expr_node->value =
            FunctionExpr{std::move(parameters), std::move(body)};
        // fn_expr_node->span = Span{method_start, method_end};
        fn_expr_node->span = member_span;

        // method regist phase
        if (is_static) {
            static_methods.push_back(
                MethodDecl{.name = std::move(method_name),
                           .function = std::move(fn_expr_node),
                           .span = member_span});
        } else {
            methods.push_back(
                MethodDecl{.name = std::move(method_name),
                           .function = std::move(fn_expr_node),
                           .span = member_span});
        }
        // this->s->skip_whitespace();
    }

    auto class_decl_node =
        ClassDecl{.name = std::move(class_name),
                  .super = std::move(super),
                  .mixins = std::move(mixins),
                  .fields = std::move(fields),  // fix
                  .methods = std::move(methods),
                  .static_methods = std::move(static_methods)};

    end = s->get_current();
    // Decl にラップして、std::expected (Result) として返す
    return std::make_unique<Decl>(
        Decl{.value = std::move(class_decl_node),
             .span = Span{start, end, this->s->get_id()}});
}
*/

// __decl__
std::expected<std::unique_ptr<Decl>, dara::error::SyntaxError> Parser::decl() {
	this->s->skip_whitespace();  //(**)
	// auto space_res = this->s->skip_whitespace();
	// if (!space_res) {
	//	return std::unexpected(space_res.error());
	// }

	TraceGuard trace("parse_decl");
	Source backup = *s;

	size_t start = s->get_current();

	if (Class(this->s)) {
		return this->class_decl();
	}
	*(this->s) = backup;

	if (Enum(this->s)) {
		return this->enum_decl();
	}
	*(this->s) = backup;

	if (Function(this->s)) {
		return this->fn_decl();
	}

	*(this->s) = backup;

	if (Let(this->s)) {
		return this->var_decl();
	}

	*(this->s) = backup;

	auto stmt_res = this->stmt();
	if (!stmt_res) {
		return std::unexpected(stmt_res.error());
	}

	size_t end = s->get_current();
	// int line = (*stmt_res)->line;
	// int col = (*stmt_res)->col;

	return std::make_unique<Decl>(
	    Decl{.value = TopLevelStmt{std::move(stmt_res.value())},
	         .span = Span{start, end}});
	//.line = line,
	//.col = col});
}

std::expected<Program, dara::error::SyntaxError> Parser::program() {
	std::vector<std::unique_ptr<Decl>> declarations;

	while (true) {
		this->s->skip_whitespace();
		// auto space_res = this->s->skip_whitespace();
		// if (!space_res) {
		//	return std::unexpected(space_res.error());
		// }

		// spaces(this->s);

		if (this->s->isEnd()) break;

		auto decl_res = this->decl();
		if (!decl_res) {
			return std::unexpected(decl_res.error());
		}
		declarations.push_back(std::move(decl_res.value()));
	}

	return Program{std::move(declarations)};
}

}  // namespace dara::frontend
//}  // namespace dara::frontend
/*
std::expected<dara::Program, dara::error::SyntaxError>
__parse_program(Source* s) { std::vector<std::unique_ptr<dara::Decl>>
declarations;

    while (true) {
        while (!s->isEnd()) {
            // if (auto c_res = spaces(s)) {
            auto c_res = s->peek();
            if (!c_res || isSpace(c_res.value())) {
                s->next();
            } else {
                break;
            }
        }
        auto decl_res = parse_decl(s);
        if (!decl_res) {
            return std::unexpected(decl_res.error());
        }
        declarations.push_back(std::move(decl_res.value()));
    }

    return dara::Program{std::move(declarations)};
}

std::expected<dara::Program, dara::error::SyntaxError>
_parse_program(Source* s) { std::vector<std::unique_ptr<dara::Decl>>
declarations;

    while (!s->isEnd()) {
        auto decl_res = parse_decl(s);
        if (!decl_res) {
            return std::unexpected(decl_res.error());
        }
        declarations.push_back(std::move(decl_res.value()));
    }

    return dara::Program{std::move(declarations)};
}
*/
/* parse_program */
/*
std::expected<std::unique_ptr<dara::Decl>, dara::error::SyntaxError>
_parse_program(Source* s) { std::vector<std::unique_ptr<dara::Decl>>
declarations;

    while (!s->isEnd()) {
        auto decl_res = parse_decl(s);

        if (!decl_res) {
            return std::unexpected(decl_res.error());
        }

        declarations.push_back(std::move(decl_res.value()));
    }

    return std::make_unique<dara::Decl>(
        dara::Decl{
dara::Program{std::move(declarations)}, 1, 1});
}
*/
