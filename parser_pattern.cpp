/* parser_pattern.cpp */
#include <cstddef>
#include <expected>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "ast.hpp"
#include "error.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "source.hpp"

using namespace dara::lexer;

namespace dara::frontend {

static std::optional<std::string> validate_pattern_bindings(
    const dara::ast::Pattern* pattern,
    std::unordered_set<std::string>& seen_names) {
	if (pattern == nullptr) {
		return std::nullopt;
	}
	if (const auto* var_pat =
	        std::get_if<dara::ast::VarPattern>(&pattern->value)) {
		if (seen_names.contains(var_pat->name.lexeme)) {
			return "duplicate pattern variable '" + var_pat->name.lexeme;
		}
		seen_names.insert(var_pat->name.lexeme);
		return std::nullopt;
	}
	if (const auto* tpl_pat =
	        std::get_if<dara::ast::TuplePattern>(&pattern->value)) {
		for (const auto& elem : tpl_pat->elements) {
			auto err = validate_pattern_bindings(elem.get(), seen_names);
			if (err.has_value()) {
				return err;
			}
		}
		return std::nullopt;
	}
	return std::nullopt;
}

std::expected<std::vector<dara::ast::Identifier>, dara::error::SyntaxError>
Parser::parse_path() {
	auto first_res = identifier(this->s);
	if (!first_res) {
		return std::unexpected(first_res.error());
	}
	std::vector<dara::ast::Identifier> segments;
	segments.push_back(std::move(first_res.value()));

	while (Dot(this->s)) {
		auto next_res = identifier(this->s);
		if (!next_res) {
			return std::unexpected(this->s->make_error(
			    "expected identifier after '.' in pattern path"));
		}
		segments.push_back(std::move(next_res.value()));
	}
	return segments;
}

std::expected<std::unique_ptr<dara::ast::Pattern>, dara::error::SyntaxError>
Parser::parse_pattern_node() {
	this->s->skip_whitespace();
	Source backup = *(this->s);
	size_t start = this->s->get_current();

	if (LParen(this->s)) {
		*(this->s) = backup;
		return this->parse_paren_or_tuple<std::unique_ptr<dara::ast::Pattern>>(
		    [this]() { return this->parse_pattern_node(); },
		    [](std::vector<std::unique_ptr<dara::ast::Pattern>> elements,
		       Span span) {
			    return std::make_unique<dara::ast::Pattern>(dara::ast::Pattern{
			        .value = TuplePattern{.elements = std::move(elements)},
			        .span = span});
		    });
	}
	*(this->s) = backup;

	if (!Arrow(this->s)) {
		*(this->s) = backup;

		if (sym("-")(this->s)) {
			auto lit_res = this->parse_literal();
			if (lit_res) {
				if (const auto* d_val = std::get_if<double>(&lit_res.value())) {
					size_t end = this->s->get_current();
					return std::make_unique<dara::ast::Pattern>(
					    dara::ast::Pattern{
					        .value = LiteralPattern{.value = LiteralValue{-(
					                                    *d_val)}},
					        .span = Span{start, end, this->s->get_id()}});
				}
				if (const auto* i_val = std::get_if<int>(&lit_res.value())) {
					size_t end = this->s->get_current();
					return std::make_unique<dara::ast::Pattern>(
					    dara::ast::Pattern{
					        .value = LiteralPattern{.value = LiteralValue{-(
					                                    *i_val)}},
					        .span = Span{start, end, this->s->get_id()}});
				}
			}
			*(this->s) = backup;
			return std::unexpected(this->s->make_error(
			    "expected numeric literal after '--' in pattern"));
		}
	}
	*(this->s) = backup;

	if (auto lit_res = this->parse_literal()) {
		size_t end = this->s->get_current();
		return std::make_unique<dara::ast::Pattern>(dara::ast::Pattern{
		    .value = LiteralPattern{.value = std::move(lit_res.value())},
		    .span = Span{start, end, this->s->get_id()}});
	}
	*(this->s) = backup;

	auto path_res = this->parse_path();
	if (path_res) {
		auto segments = std::move(path_res.value());
		size_t end = this->s->get_current();

		if (segments.size() == 1) {
			if (segments[0].lexeme == "_") {
				return std::make_unique<dara::ast::Pattern>(dara::ast::Pattern{
				    .value = WildcardPattern{},
				    .span = Span{start, end, this->s->get_id()}});
			}
			return std::make_unique<dara::ast::Pattern>(dara::ast::Pattern{
			    .value = VarPattern{.name = std::move(segments[0])},
			    .span = Span{start, end, this->s->get_id()}});
		}
		if (segments[0].lexeme == "_") {
			return std::unexpected(this->s->make_error(
			    "whilecard '_' cannnot be used as the root of a pattern path"));
		}

		return std::make_unique<dara::ast::Pattern>(dara::ast::Pattern{
		    .value = PathPattern{.segments = std::move(segments)},
		    .span = Span{start, end, this->s->get_id()}});
	}
	*(this->s) = backup;
	return std::unexpected(
	    this->s->make_error("expected pattern in match arm"));
}

std::expected<std::unique_ptr<dara::ast::Pattern>, dara::error::SyntaxError>
Parser::pattern() {
	auto pat_res = this->parse_pattern_node();
	if (!pat_res) {
		return std::unexpected(pat_res.error());
	}

	std::unordered_set<std::string> seen_names;
	auto dup_err = validate_pattern_bindings(pat_res.value().get(), seen_names);
	if (dup_err.has_value()) {
		return std::unexpected(this->s->make_error(dup_err.value()));
	}
	return pat_res;
}

}  // namespace dara::frontend
