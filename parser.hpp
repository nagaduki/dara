/* parser.hpp */
#pragma once  // インクルードガードのモダンな書き方

#include <expected>
#include <memory>
#include <utility>  // 追加: std::pair のため
// #include <unordered_map>
#include "ast.hpp"
// #include "value.hpp"
//  #include "combinator.hpp"
// #include "controlflow.hpp"
#include "error.hpp"
#include "lexer.hpp"
// #include "logger.hpp"

namespace dara::frontend {

using namespace dara::ast;
using namespace dara::core;

class Parser {
   private:
	Source* s;
	// int function_depth = 0;
	int lambda_depth = 0;
	int loop_depth = 0;

	template <typename T>
	class [[nodiscard]] ScopedValue {
		T& target;
		T previous;

	   public:
		ScopedValue(T& target, T new_value)
		    : target(target),
		      previous(std::exchange(target, std::move(new_value))) {}
		~ScopedValue() { this->target = std::move(this->previous); }
		ScopedValue(const ScopedValue&) = delete;
		ScopedValue& operator=(const ScopedValue&) = delete;
		ScopedValue(ScopedValue&&) = delete;
		ScopedValue& operator=(const ScopedValue&&) = delete;
	};

	class [[nodiscard]] LambdaScopeGuard {
		ScopedValue<int> lambda_guard;
		ScopedValue<int> loop_guard;

	   public:
		LambdaScopeGuard(int& ld, int& loop_d)
		    : lambda_guard(ld, ld + 1), loop_guard(loop_d, 0) {}
	};

	ScopedValue<int> enter_loop() {
		return ScopedValue<int>(this->loop_depth, this->loop_depth + 1);
	}
	LambdaScopeGuard enter_lambda_body() {
		return LambdaScopeGuard(this->lambda_depth, this->loop_depth);
	}

    bool in_loop() const noexcept { return this->loop_depth > 0; }
    bool in_lambda() const noexcept { return this->lambda_depth > 0; }

	/*
	struct FunctionDepthGuard {
	    int& depth;
	    FunctionDepthGuard(int& d) : depth(d) { depth++; }
	    ~FunctionDepthGuard() { depth--; }
	};
	*/

	struct LoopDepthGuard {
		int& depth;
		LoopDepthGuard(int& d) : depth(d) { depth++; }
		~LoopDepthGuard() { depth--; }
	};

	/*
	struct FunctionDepthGuard {
	    int& function_depth;
	    int& loop_depth;
	    int prev_loop_depth;

	    FunctionDepthGuard(int& fd, int& ld)
	        : function_depth(fd), loop_depth(ld), prev_loop_depth(ld) {
	        function_depth++;
	        loop_depth = 0;
	    }
	    ~FunctionDepthGuard() {
	        function_depth--;
	        loop_depth = prev_loop_depth;
	    }
	};
	*/

	std::expected<dara::ast::LiteralValue, dara::error::SyntaxError>
	parse_literal();
	std::expected<std::vector<dara::ast::Identifier>, dara::error::SyntaxError>
	parse_path();
	std::expected<std::unique_ptr<dara::ast::Pattern>, dara::error::SyntaxError>
	parse_pattern_node();

	template <typename Node, typename ParseElem, typename MakeTuple>
	std::expected<Node, dara::error::SyntaxError> parse_paren_or_tuple(
	    ParseElem&& parse_elem, MakeTuple&& make_tuple) {
		this->s->skip_whitespace();
		size_t start = this->s->get_current();

		if (!dara::lexer::LParen(this->s)) {
			return std::unexpected(this->s->make_error("expected '('"));
		}

		if (dara::lexer::RParen(this->s)) {
			size_t end = this->s->get_current();
			std::vector<Node> empty_elements;
			return make_tuple(std::move(empty_elements),
			                  Span{start, end, this->s->get_id()});
		}
		auto first_res = parse_elem();
		if (!first_res) {
			return std::unexpected(first_res.error());
		}
		if (!dara::lexer::Comma(this->s)) {
			if (!dara::lexer::RParen(this->s)) {
				return std::unexpected(this->s->make_error("expected ')'"));
			}
			return std::move(first_res.value());
		}
		std::vector<Node> elements;
		elements.push_back(std::move(first_res.value()));

		if (!dara::lexer::RParen(this->s)) {
			while (true) {
				auto next_res = parse_elem();
				if (!next_res) {
					return std::unexpected(next_res.error());
				}
				elements.push_back(std::move(next_res.value()));

				if (dara::lexer::RParen(this->s)) {
					break;
				}
				if (!dara::lexer::Comma(this->s)) {
					return std::unexpected(
					    this->s->make_error("expected ',' or ')'"));
				}
				if (dara::lexer::RParen(this->s)) {
					break;
				}
			}
		}
		size_t end = this->s->get_current();
		return make_tuple(std::move(elements),
		                  dara::core::Span{start, end, this->s->get_id()});
	}

	// static const std::unordered_map<dara::lexer::InfixOperator,
	// InfixTrait> infix_map;

   public:
	// 1210
	Parser(Source* s) : s(s) {};
    /*
	std::pair<int, int> infix_binding_power(dara::lexer::InfixOperator op);
	int prefix_binding_power(dara::lexer::PrefixOperator op);
	int postfix_binding_power(dara::lexer::PostfixOperator op);
    */

	// Rule<dara::lexer::InfixOperator> infix_op();           //
	std::expected<dara::lexer::InfixOperator, dara::error::SyntaxError>
	infix_op();  //
	// Rule<dara::lexer::PrefixOperator> prefix_op();    //(**)
	std::expected<dara::lexer::PrefixOperator, dara::error::SyntaxError>
	prefix_op();  //
	// Rule<dara::lexer::PostfixOperator> postfix_op();  //(***)
	std::expected<dara::lexer::PostfixOperator, dara::error::SyntaxError>
	postfix_op();  //
	               //
	std::expected<dara::lexer::MixfixOperator, dara::error::SyntaxError>
	mixfix_op();  //

    /*
	std::unique_ptr<Expr> make_atom(int value);
	std::unique_ptr<Expr> make_atom(double value);
	std::unique_ptr<Expr> make_atom(char value);
	std::unique_ptr<Expr> make_atom(std::string value);
	std::unique_ptr<Expr> make_atom(bool value);
	std::unique_ptr<Expr> make_cons(dara::lexer::InfixOperator op,
	                                std::unique_ptr<Expr> lhs,
	                                std::unique_ptr<Expr> rhs);
	std::unique_ptr<Expr> make_cons(dara::lexer::PrefixOperator op,
	                                std::unique_ptr<Expr> rhs);
	std::unique_ptr<Expr> make_cons(dara::lexer::PostfixOperator op,
	                                std::unique_ptr<Expr> lhs);
    */
	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> apply_infix(
	    dara::lexer::InfixOperator op, std::unique_ptr<Expr> lhs,
	    std::unique_ptr<Expr> rhs, Source* s);

	/* parse series functions. */
	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> expr(
	    int min_bp = 0);

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError>
	prefix_expr();

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> mixfix_expr(
	    dara::lexer::MixfixOperator op, std::unique_ptr<Expr> lhs);

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> call_expr(
	    std::unique_ptr<Expr>);

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> index_expr(
	    std::unique_ptr<Expr>);

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> paren_expr();

	// std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError>
	// bracket_expr();
	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> array_expr();

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> map_expr();

//	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError>
//	dotdot_expr();

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> atom_expr();

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> fn_expr();

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> this_expr();

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> dot_expr(
	    std::unique_ptr<Expr> left);
	// std::expected<std::unique_ptr<dara::Expr>, dara::error::SyntaxError>
	// dot_expr();

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> nud();

	// pattern
//	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError>
//	identifier_expr();

	std::expected<std::unique_ptr<dara::ast::Pattern>,
	              dara::error::SyntaxError>
	pattern();  //(***)

	std::expected<std::unique_ptr<Expr>, dara::error::SyntaxError> match_expr();

	// statement
	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> stmt();

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> assign_stmt(
	    std::unique_ptr<Expr> lhs);

	//std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError>
	//add_assign_stmt(std::unique_ptr<Expr> lhs);

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError>
	compound_assign_stmt(std::unique_ptr<Expr> lhs,
	                     dara::lexer::InfixOperator op);

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> print_stmt();

	// std::expected<std::unique_ptr<dara::Stmt>, dara::error::SyntaxError>
	// assign_stmt();

	// std::expected<std::unique_ptr<dara::Stmt>, dara::error::SyntaxError>
	// expr_stmt();
	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> expr_stmt(
	    std::unique_ptr<Expr> expr);

	// std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError>
	// brace_stmt();
	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> block_stmt();

//	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> else_stmt();

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> if_stmt();

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> inc_stmt(
	    std::unique_ptr<Expr> expr);

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> dec_stmt(
	    std::unique_ptr<Expr> expr);

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError>
	return_stmt();

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> break_stmt();

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError>
	continue_stmt();

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> while_stmt();

	std::expected<std::unique_ptr<Stmt>, dara::error::SyntaxError> forin_stmt();

	std::expected<std::unique_ptr<Decl>, dara::error::SyntaxError> var_decl();

	std::expected<std::unique_ptr<Decl>, dara::error::SyntaxError> fn_decl();

	std::expected<std::unique_ptr<Decl>, dara::error::SyntaxError> class_decl();

	std::expected<std::unique_ptr<Decl>, dara::error::SyntaxError> enum_decl();

	std::expected<std::unique_ptr<Decl>, dara::error::SyntaxError> decl();

	std::expected<dara::ast::Program, dara::error::SyntaxError> program();
};

}  // namespace dara::frontend
