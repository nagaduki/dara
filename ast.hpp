/* ast.hpp */
#pragma once

#include <expected>
#include <functional>
#include <memory>
#include <string>
#include <variant>
#include <vector>
// #include "lexer.hpp"
#include "error.hpp"
#include "operator.hpp"
#include "span.hpp"

/* Parser phase */
/* expression */

// namespace dara {
//
using namespace dara::core;

namespace dara::ast {

struct Identifier {
	std::string lexeme;
	dara::core::Span span;
};

class Expr;

struct IntExpr {
	int value;
};
struct DoubleExpr {
	double value;
};
struct CharExpr {
	char value;
};
struct StringExpr {
	std::string value;
};
struct BoolExpr {
	bool value;
};

struct NilExpr {};

/* 変数を扱うExpr */
/*
struct AssignExpr {
    std::string name;
};
*/

struct VarExpr {
	Identifier name;
	// std::string name;
	//  std::string value;
};

/* mix expr */
struct CallExpr {
	std::unique_ptr<Expr> callee;
	std::vector<std::unique_ptr<Expr>> arguments;
};

struct ArrayExpr {
	std::vector<std::unique_ptr<Expr>> elements;
};

struct TupleExpr {
	std::vector<std::unique_ptr<Expr>> elements;
};

struct IndexExpr {
	// std::unique_ptr<Expr> array;
	std::unique_ptr<Expr> target;
	std::unique_ptr<Expr> index;
};

struct MapExpr {
	// std::vector<std::pair<std::pmr::string, std::unique_ptr<Expr>>> elements;
	std::vector<std::pair<std::string, std::unique_ptr<Expr>>> elements;
};

// match statement ver 2 
using LiteralValue = std::variant<bool, double, int, std::string, char, std::monostate>;

struct Pattern;

struct WildcardPattern {};

struct LiteralPattern {
    LiteralValue value;
};

struct VarPattern {
    dara::ast::Identifier name;
};

struct PathPattern {
    std::vector<dara::ast::Identifier> segments;
};

struct TuplePattern {
    std::vector<std::unique_ptr<Pattern>> elements;
};

using PatternValue = std::variant<WildcardPattern, LiteralPattern, VarPattern, PathPattern, TuplePattern>;

struct Pattern {
    PatternValue value;
    dara::core::Span span;
};

struct MatchArm {
    //PatternValue value;
    //dara::core::Span span;
    std::unique_ptr<Pattern> pattern;
    std::unique_ptr<Expr> guard;
    std::unique_ptr<Expr> body;
    dara::core::Span span;
};

struct MatchExpr {
    std::unique_ptr<Expr> target;
    std::vector<MatchArm> arms;
};

// match statement 
/*
struct Pattern;

struct WildcardPattern {};

struct LiteralPattern {
    std::unique_ptr<Expr> value; // 1, -1, 3.14, "ABC", true, 'a'
};

struct VarPattern {
    dara::ast::Identifier name; // 1, -1, 3.14, "ABC", true, 'a'
};

struct EnumMemberPattern {
    dara::ast::Identifier enum_name;
    dara::ast::Identifier member_name;
};

struct TuplePattern {
    std::vector<std::unique_ptr<Pattern>> elements;
};

using PatternValue = std::variant<WildcardPattern, LiteralPattern, VarPattern, EnumMemberPattern, TuplePattern>;

struct Pattern {
    PatternValue value;
    dara::core::Span span;
};

struct MatchArm {
    std::unique_ptr<Pattern> pattern;
    std::unique_ptr<Expr> guard;
    std::unique_ptr<Expr> body;
    dara::core::Span span;
};

struct MatchExpr {
    std::unique_ptr<Expr> target;
    std::vector<MatchArm> arms;
};
*/


struct ThisExpr {};

struct GetExpr {
   public:
	std::unique_ptr<Expr> object;
	// std::string name;
	dara::ast::Identifier name;
};

struct MethodDecl {
	// std::string name;
	dara::ast::Identifier name;
	std::unique_ptr<Expr> function;
	dara::core::Span span;
};

struct FieldDecl {
	// std::string name;
	dara::ast::Identifier name;
	std::unique_ptr<Expr> initializer;
	dara::core::Span span;
};

struct Decl;

struct FunctionExpr {
	// dara::ast::Identifier name;
	// std::vector<std::string> parameters;
	std::vector<dara::ast::Identifier> parameters;
	std::vector<std::unique_ptr<Decl>> body;
};

struct ClassDecl {
	// std::string name;
	dara::ast::Identifier name;
	std::unique_ptr<Expr> super;
	std::vector<std::unique_ptr<Expr>> mixins;
	std::vector<FieldDecl> fields;
	std::vector<FieldDecl> static_fields;
	std::vector<MethodDecl> methods;
	std::vector<MethodDecl> static_methods;
};

/*
struct IdentifierExpr {
    std::string name;
};
*/

/* 変数宣言はVarDecl */

/* expression */
/* operator */
struct InfixOpExpr {
	// dara::lexer::InfixOperator op;
	dara::core::InfixOperator op;
	std::unique_ptr<Expr> lhs;
	std::unique_ptr<Expr> rhs;
};

struct PrefixOpExpr {
	// dara::lexer::PrefixOperator op;
	dara::core::PrefixOperator op;
	std::unique_ptr<Expr> rhs;
};
struct PostfixOpExpr {
	// dara::lexer::PostfixOperator op;
	dara::core::PostfixOperator op;
	std::unique_ptr<Expr> lhs;
};

struct LogicalOpExpr {
	// dara::lexer::LogicalOperator op;
	dara::core::LogicalOperator op;
	std::unique_ptr<Expr> lhs;
	std::unique_ptr<Expr> rhs;
};

// enum class dara::lexer::MixfixOperator { Call, Index, Property }; // (***)

struct MixfixTrait {
	int lbp;  // Metafixは右辺(rbp)を持たず、専用の関数で消費するためlbpのみでOK
};

struct MixfixRule {
	// dara::lexer::MixfixOperator op;
	dara::core::MixfixOperator op;
	MixfixTrait trait;
};

// struct MixOpExpr {
//	MixOperator op;
// };

/* node 相当 */
// struct AssignExpr {
//	std::string name;
//	std::unique_ptr<Expr> value;
// };

using ExprValue =
    std::variant<IntExpr, DoubleExpr, CharExpr, StringExpr, BoolExpr, NilExpr,
                 // IdentifierExpr,
                 // AssignExpr,
                 ArrayExpr, TupleExpr, MapExpr, IndexExpr, GetExpr, ThisExpr,
                 //
                 CallExpr, FunctionExpr,
                 // VarExpr, InfixOpExpr, PrefixOpExpr, PostfixOpExpr>;
                 VarExpr, InfixOpExpr, PrefixOpExpr, PostfixOpExpr,
                 LogicalOpExpr, MatchExpr>;

class Expr {
   public:
	ExprValue value;
	// int line;
	// int col;
	Span span;
	std::string to_string() const;  // 実装は .cpp へ
	// std::string to_string();  // 実装は .cpp へ
   private:
};

using ExprPtr = std::unique_ptr<Expr>;
using InfixBuilder = ExprValue(ExprPtr l, ExprPtr r);

struct InfixTrait {
	int lbp;
	int rbp;
	InfixBuilder* make;
};

struct InfixRule {
	// dara::lexer::InfixOperator op;
	dara::core::InfixOperator op;
	InfixTrait trait;
};

using PrefixBuilder = ExprValue(ExprPtr r);

struct PrefixTrait {
	int rbp;
	PrefixBuilder* make;
};

struct PrefixRule {
	// dara::lexer::PrefixOperator op;
	dara::core::PrefixOperator op;
	PrefixTrait trait;
};

using PostfixBuilder = ExprValue(ExprPtr r);

struct PostfixTrait {
	int lbp;
	PostfixBuilder* make;
};

struct PostfixRule {
	// dara::lexer::PostfixOperator op;
	dara::core::PostfixOperator op;
	PostfixTrait trait;
};

/*
struct ExprStmt {
    std::unique_ptr<Expr> expr;
};
*/

/*
struct NilValue {

}
*/

/* leaf 相当 */
/*
using ValueData = std::variant<char, int, std::string, bool, std::monostate>;
struct Value {
    // ValueData value;
    ValueData data;
    // std::string to_string() const;
    template <typename T>
    bool operator==(const T& other) const {
        if (const T* val = std::get_if<T>(&data)) {
            return *val == other;
        }
        return false;
    }
};
*/
/* statement phase */
struct ExprStmt {
	std::unique_ptr<Expr> expr;
};

/* デバッグ用のprint */
struct PrintStmt {
	std::unique_ptr<Expr> expr;
};

struct AssignStmt {
	// std::string name;
	Identifier name;
	std::unique_ptr<Expr> value;
};

struct SetStmt {
	std::unique_ptr<Expr> object;
	// std::string name;
	dara::ast::Identifier name;
	std::unique_ptr<Expr> value;
};

struct CompoundAssignStmt {
	// std::string name;
	dara::ast::Identifier name;
	// dara::lexer::InfixOperator op;
	dara::core::InfixOperator op;
	std::unique_ptr<Expr> value;
};

struct CompoundSetStmt {
	std::unique_ptr<Expr> object;
	// std::string name;
	dara::ast::Identifier name;
	// dara::lexer::InfixOperator op;
	dara::core::InfixOperator op;
	std::unique_ptr<Expr> value;
};

struct Stmt;
struct Decl;

struct BlockStmt {
	// std::vector<std::unique_ptr<Stmt>> statement;
	std::vector<std::unique_ptr<Decl>> declarations;
};

/* Program */
struct Program {
	std::vector<std::unique_ptr<Decl>> declarations;
};

struct IfStmt {
	std::unique_ptr<Expr> condition;
	std::unique_ptr<Stmt> then_branch;
	std::unique_ptr<Stmt> else_branch;
};

struct WhileStmt {
	std::unique_ptr<Expr> condition;
	std::unique_ptr<Stmt> body;
};

struct IncStmt {
	// std::string name;
	Identifier name;
};

struct DecStmt {
	// std::string name;
	Identifier name;
};

struct ReturnStmt {
	std::unique_ptr<Expr> value;
};

struct BreakStmt {};
struct ContinueStmt {};
// struct SwitchStmt {};

struct ForInStmt {
	// std::string loop_variable;  // 例: "i"
	dara::ast::Identifier loop_variable;  // 例: "i"
	std::unique_ptr<Expr> iterable;
	std::unique_ptr<Stmt> body;
};

using StmtValue = std::variant<ExprStmt, BlockStmt, IfStmt,
                               //
                               WhileStmt, ForInStmt,
                               //
                               ReturnStmt,
                               // SwtichStmt,
                               IncStmt, DecStmt,
                               //
                               BreakStmt, ContinueStmt,
                               //
                               CompoundAssignStmt, AssignStmt,
                               //
                               CompoundSetStmt, SetStmt, PrintStmt>;

struct Stmt {
	StmtValue value;
	// int line;
	// int col;
	Span span;
};

/* declaration phase */

/* Interpreter phase */

template <typename T>
using Result = std::expected<T, dara::error::InterpreterError>;

/// \brief 変数宣言の文を扱う構造体
/// \details nameとinitializerの２つのmemberをもつ

struct VarDecl {
	// std::string name;
	Identifier name;
	std::unique_ptr<Expr> initializer;
};

// no work
struct FunctionDecl;

struct ClassDecl;

struct TopLevelStmt {
	std::unique_ptr<Stmt> stmt;
};

struct EnumDecl {
	dara::ast::Identifier name;
	std::vector<dara::ast::Identifier> members;
};

/* 今後はIfDecl, WhileDecl, ForDeclと増える */
using DeclValue = std::variant<VarDecl, EnumDecl,
                               // ImportDecl,
                               MethodDecl, ClassDecl,

                               // InterfaxceDecl,
                               // TraitDecl,
                               // TypeAliasDecl,
                               TopLevelStmt>;

struct Decl {
	DeclValue value;
	// int line;
	// int col;
	Span span;
};

// std::string to_string(const dara::Value& val);

}  // namespace dara::ast
