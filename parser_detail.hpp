/* parser_detail.hpp */
#pragma once
#include <expected>
#include <utility>
#include <vector>

#include "error.hpp"
#include "lexer.hpp"
#include "source.hpp"

namespace dara::frontend::detail {

inline dara::core::Span make_span(const dara::core::Source* s,
                                  size_t start) noexcept {
	return dara::core::Span{start, s->get_current(), s->get_id()};
}

inline dara::core::Span make_span(const dara::core::Source* s, size_t start,
                                  size_t end) noexcept {
	return dara::core::Span{start, end, s->get_id()};
}

template <typename Node, typename ParseElem, typename MakeTuple>
std::expected<Node, dara::error::SyntaxError> parse_paren_or_tuple(
    dara::core::Source* s, ParseElem&& parse_elem, MakeTuple&& make_tuple) {
	s->skip_whitespace();
	size_t start = s->get_current();

	if (!dara::lexer::LParen(s)) {
		return std::unexpected(s->make_error("expected '('"));
	}

	if (dara::lexer::RParen(s)) {
		std::vector<Node> empty_elements;
		return make_tuple(std::move(empty_elements), make_span(s, start));
	}

	auto first_res = parse_elem();
	if (!first_res) {
		return std::unexpected(first_res.error());
	}

	if (!dara::lexer::Comma(s)) {
		if (!dara::lexer::RParen(s)) {
			return std::unexpected(s->make_error("expected ')'_"));
		}
		return std::move(first_res.value());
	}

	std::vector<Node> elements;
	elements.push_back(std::move(first_res.value()));

	if (!dara::lexer::RParen(s)) {
		while (true) {
			auto next_res = parse_elem();
			if (!next_res) {
				return std::unexpected(next_res.error());
			}
			elements.push_back(std::move(next_res.value()));

			if (dara::lexer::RParen(s)) {
				break;
			}
			if (!dara::lexer::Comma(s)) {
				return std::unexpected(s->make_error("expected '.' or ')'"));
			}
			if (dara::lexer::RParen(s)) {
				break;
			}
		}
	}
	return make_tuple(std::move(elements), make_span(s, start));
}

}  // namespace dara::frontend::detail
