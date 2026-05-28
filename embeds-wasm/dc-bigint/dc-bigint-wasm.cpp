// dc-bigint-wasm.cpp
//
// Emscripten shim around the unmodified CSE 111 asg1 dc-bigint. We
// expose a stack-machine REPL API to JavaScript:
//
//   dc_push(numString)   — parse a literal and push onto the stack
//   dc_op(opChar)        — perform binary op '+','-','*','/','%','^' on top 2
//   dc_dup()             — duplicate top of stack
//   dc_pop()             — discard top of stack
//   dc_clear()           — empty the stack
//   dc_size()            — stack depth
//   dc_get(i)            — get the i-th stack element as a decimal string
//   dc_top()             — get the top of stack as a decimal string (empty if size==0)
//
// All errors throw `ydc_error` (defined in util.h). We catch them inside
// the wasm shim and surface as a string via dc_last_error(). The JS
// driver displays this to the user without crashing the demo.

#include "bigint.h"
#include "iterstack.h"
#include "libfns.h"
#include "util.h"

#include <emscripten/emscripten.h>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

using bigint_stack = iterstack<bigint>;

// Single global stack — the demo only ever has one calculator session.
bigint_stack g_stack;

// Buffer for returning strings to JS. Re-used across calls; valid until
// the next call to a dc_* function that returns a string pointer.
std::string g_outBuf;

// Most-recent error message (cleared by dc_clear_error()).
std::string g_lastError;

std::string bigintToString(const bigint& b) {
    // bigint::print() writes the decimal representation to std::cout —
    // unlike `operator<<(ostream&, const bigint&)` which gives the debug
    // form 'bigint(+,5)'. We redirect cout into an ostringstream for
    // the duration of the call, restore it, and return the captured
    // text. (The original CLI relied on cout going to stdout.)
    std::ostringstream capture;
    auto* saved = std::cout.rdbuf(capture.rdbuf());
    b.print();
    std::cout.rdbuf(saved);
    return capture.str();
}

}  // namespace

extern "C" {

EMSCRIPTEN_KEEPALIVE
int dc_push(const char* literal) {
    g_lastError.clear();
    try {
        g_stack.push(bigint(std::string(literal)));
        return 1;
    } catch (const std::exception& e) {
        g_lastError = std::string("push failed: ") + e.what();
        return 0;
    } catch (...) {
        g_lastError = "push failed: unknown error";
        return 0;
    }
}

EMSCRIPTEN_KEEPALIVE
int dc_op(int op) {
    g_lastError.clear();
    if (g_stack.size() < 2) {
        g_lastError = "stack empty (need 2 operands)";
        return 0;
    }
    try {
        bigint right = g_stack.top();
        g_stack.pop();
        bigint left = g_stack.top();
        g_stack.pop();
        bigint result;
        switch ((char)op) {
            case '+': result = left + right; break;
            case '-': result = left - right; break;
            case '*': result = left * right; break;
            case '/': result = left / right; break;
            case '%': result = left % right; break;
            case '^': result = pow(left, right); break;
            default:
                // Push operands back and report.
                g_stack.push(left);
                g_stack.push(right);
                g_lastError = std::string("unknown operator: ") + (char)op;
                return 0;
        }
        g_stack.push(result);
        return 1;
    } catch (const std::exception& e) {
        g_lastError = std::string("op failed: ") + e.what();
        return 0;
    } catch (...) {
        g_lastError = "op failed: unknown error";
        return 0;
    }
}

EMSCRIPTEN_KEEPALIVE
int dc_dup(void) {
    g_lastError.clear();
    if (g_stack.size() < 1) {
        g_lastError = "stack empty";
        return 0;
    }
    bigint top = g_stack.top();
    g_stack.push(top);
    return 1;
}

EMSCRIPTEN_KEEPALIVE
int dc_pop(void) {
    g_lastError.clear();
    if (g_stack.size() < 1) {
        g_lastError = "stack empty";
        return 0;
    }
    g_stack.pop();
    return 1;
}

EMSCRIPTEN_KEEPALIVE
void dc_clear(void) {
    g_lastError.clear();
    g_stack.clear();
}

EMSCRIPTEN_KEEPALIVE
int dc_size(void) { return (int)g_stack.size(); }

/**
 * Returns the i-th stack element from the bottom (0 = bottom).
 * Returns "" if i is out of range.
 *
 * iterstack iterates from top to bottom by default in this codebase
 * (see iterstack.h). We expose the bottom-up order for natural
 * left-to-right rendering with the top on the right.
 */
EMSCRIPTEN_KEEPALIVE
const char* dc_get(int i) {
    g_lastError.clear();
    int sz = (int)g_stack.size();
    if (i < 0 || i >= sz) {
        g_outBuf.clear();
        return g_outBuf.c_str();
    }
    // Walk from the top (g_stack iterates top→bottom).
    int targetFromTop = sz - 1 - i;
    int idx = 0;
    for (auto it = g_stack.begin(); it != g_stack.end(); ++it, ++idx) {
        if (idx == targetFromTop) {
            g_outBuf = bigintToString(*it);
            return g_outBuf.c_str();
        }
    }
    g_outBuf.clear();
    return g_outBuf.c_str();
}

/**
 * Returns the top of the stack as a decimal string, or "" if empty.
 * Convenience for the JS driver after operations.
 */
EMSCRIPTEN_KEEPALIVE
const char* dc_top(void) {
    if (g_stack.size() < 1) {
        g_outBuf.clear();
        return g_outBuf.c_str();
    }
    g_outBuf = bigintToString(g_stack.top());
    return g_outBuf.c_str();
}

EMSCRIPTEN_KEEPALIVE
const char* dc_last_error(void) { return g_lastError.c_str(); }

EMSCRIPTEN_KEEPALIVE
void dc_clear_error(void) { g_lastError.clear(); }

}  // extern "C"
