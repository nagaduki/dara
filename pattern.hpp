/* pattern.hpp */
#pragma once

#include "ast.hpp"
#include "environment.hpp"
#include "value.hpp"

namespace dara::backend {
class Interpreter;

dara::ast::Result<bool> match_pattern(Interpreter& interp,
                                      const dara::ast::Pattern* pattern,
                                      const Value& target,
                                      std::shared_ptr<Environment> arm_env);

}  // namespace dara::backend
