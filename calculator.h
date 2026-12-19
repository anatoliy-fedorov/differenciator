#pragma once

#include <memory>
#include <string>
#include "diff_conf.h"

namespace calculator {

constexpr int input_limit = 256;

class Parser {
    using Node = std::unique_ptr<tree_node_t, decltype(&delete_node)>;
    struct Invalid {};
    const char* cursor;

    static Node own(tree_node_t* node) {
        if (!node) throw Invalid{};
        return Node(node, delete_node);
    }

    static Node operation(operands op, Node left, Node right) {
        auto parent = own(create_op(op, left.get(), right.get()));
        left.release();
        right.release();
        return parent;
    }

    char peek() {
        while (*cursor == ' ' || *cursor == '\t') ++cursor;
        return *cursor;
    }

    bool take(char token) {
        if (peek() != token) return false;
        ++cursor;
        return true;
    }

    Node parentheses() {
        if (!take('(')) throw Invalid{};
        auto child = expression(1);
        if (!take(')')) throw Invalid{};
        return child;
    }

    Node primary() {
        if (take('+')) return expression(3);
        if (take('-')) return operation(ED_SUB, own(_NUM(0)), expression(3));
        if (peek() == '(') return parentheses();
        if (strncmp(cursor, "ln", 2) == 0) {
            cursor += 2;
            return operation(ED_LOG, parentheses(), Node(nullptr, delete_node));
        }

        if (!strchr("0123456789.", *cursor) || !*cursor ||
            (*cursor == '0' && (cursor[1] == 'x' || cursor[1] == 'X'))) throw Invalid{};
        char* end = nullptr;
        double number = strtod(cursor, &end);
        if (cursor == end || !isfinite(number)) throw Invalid{};
        cursor = end;
        return own(_NUM(number));
    }

    // Power binds more tightly than a leading sign and groups from the right.
    Node expression(int minimum) {
        auto left = primary();
        for (;;) {
            int precedence;
            operands op;
            switch (peek()) {
                case '+': precedence = 1; op = ED_ADD; break;
                case '-': precedence = 1; op = ED_SUB; break;
                case '*': precedence = 2; op = ED_MUL; break;
                case '/': precedence = 2; op = ED_DIV; break;
                case '^': precedence = 3; op = ED_DEG; break;
                default: return left;
            }
            if (precedence < minimum) return left;
            ++cursor;
            auto right = expression(precedence + (op != ED_DEG));
            left = operation(op, std::move(left), std::move(right));
        }
    }

public:
    bool calculate(std::string input, double& answer) {
        if (input.size() > input_limit) return false;
        for (char& ch : input) if (ch == ',') ch = '.';
        cursor = input.c_str();
        try {
            auto root = expression(1);
            if (peek()) return false;
            tree_t tree = {};
            tree.root_node = root.get();
            return start_calculation(&tree, &answer) == ET_NO_ERRORS && isfinite(answer);
        } catch (Invalid&) {
            return false;
        }
    }
};

} // namespace calculator
