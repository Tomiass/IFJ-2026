// IFJ26 compiler
// authors: Tomáš Teplan xteplat00, Vladyslav Bandurka xbanduv02

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "dynstring.h"
#include "error.h"
#include "scanner.h"

#define MAX_INDENT_STACK_SIZE 256
#define BUFFER_MAX 2

FILE* source_file = NULL;

static Token peek_token;
static bool peeked = false;
static int current_line = 1;
static bool line_is_empty = true;
static bool at_line_start = true;
static int paren_count = 0;

static int indent_stack[MAX_INDENT_STACK_SIZE] = { 0 };
static int indents_count = 1;
static int dedents_remaining = 0;

// to check comment only lines
static int char_buffer[BUFFER_MAX];
static int char_buffer_count = 0;

static int indent_top(void)
{
    return indent_stack[indents_count - 1];
}

static void indent_push(int indent)
{
    if (indents_count == MAX_INDENT_STACK_SIZE) {
        error_exit(ERR_INTERNAL, "line %d: indent stack size %d reached", current_line, MAX_INDENT_STACK_SIZE);
    }

    indent_stack[indents_count++] = indent;
}

static void indent_pop(void)
{
    if (indents_count <= 1) {
        error_exit(ERR_INTERNAL, "line %d: indent stack popped base", current_line);
    }

    indents_count--;
}

static int scanner_fgetc(void)
{
    int c = (char_buffer_count > 0) ? char_buffer[--char_buffer_count] : fgetc(source_file);
    if (c == '\n') {
        current_line++;
    }
    return c;
}

static void scanner_ungetc(int c)
{
    if (c == EOF) {
        return;
    }
    if (char_buffer_count == BUFFER_MAX) {
        error_exit(ERR_INTERNAL, "line %d: char buffer is full", current_line);
    }
    if (c == '\n') {
        current_line--;
    }
    char_buffer[char_buffer_count++] = c;
}

static void scanner_token_init(Token* token)
{
    token->type = TOKEN_TYPE_EMPTY;
    token->keyword = KEYWORD_EMPTY;
    token->string = NULL;
    token->line = current_line;
}

static size_t consume_digits(const char** ptr)
{
    const char* str = *ptr;
    size_t digit_count = 0;

    while (isdigit((unsigned char)*str)) {
        digit_count++;
        str++;

        if (*str == '_' && isdigit((unsigned char)str[1])) {
            str++;
        }
    }

    *ptr = str;
    return digit_count;
}

static bool is_valid_number(const char* str, bool is_double)
{
    bool starts_with_zero = (*str == '0');
    size_t int_digits = consume_digits(&str);

    if (!is_double && starts_with_zero && int_digits > 1) {
        return false;
    }

    if (*str == '.') {
        str++;
        if (consume_digits(&str) == 0) {
            return false;
        }
    } else if (int_digits == 0) {
        return false;
    }

    if (*str == 'e' || *str == 'E') {
        str++;
        if (*str == '+' || *str == '-') {
            str++;
        }
        if (consume_digits(&str) == 0) {
            return false;
        }
    }

    if (*str == 'd' || *str == 'D') {
        str++;
    }

    return *str == '\0';
}

static bool is_keyword(Token* token, char* string)
{

    if (strcmp(string, "do") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_DO;
        return true;
    }
    if (strcmp(string, "def") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_DEF;
        return true;
    }
    if (strcmp(string, "Double") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_DOUBLE;
        return true;
    }
    if (strcmp(string, "else") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_ELSE;
        return true;
    }
    if (strcmp(string, "if") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_IF;
        return true;
    }
    if (strcmp(string, "import") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_IMPORT;
        return true;
    }
    if (strcmp(string, "Int") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_INT;
        return true;
    }
    if (strcmp(string, "return") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_RETURN;
        return true;
    }
    if (strcmp(string, "String") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_STRING;
        return true;
    }
    if (strcmp(string, "then") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_THEN;
        return true;
    }
    if (strcmp(string, "Unit") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_UNIT;
        return true;
    }
    if (strcmp(string, "val") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_VAL;
        return true;
    }
    if (strcmp(string, "var") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_VAR;
        return true;
    }
    if (strcmp(string, "while") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_WHILE;
        return true;
    }
    if (strcmp(string, "Boolean") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_BOOL;
        return true;
    }
    if (strcmp(string, "case") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_CASE;
        return true;
    }
    if (strcmp(string, "class") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_CLASS;
        return true;
    }
    if (strcmp(string, "extension") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_EXTENSION;
        return true;
    }
    if (strcmp(string, "for") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_FOR;
        return true;
    }
    if (strcmp(string, "List") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_LIST;
        return true;
    }
    if (strcmp(string, "match") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_MATCH;
        return true;
    }
    if (strcmp(string, "type") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_TYPE;
        return true;
    }
    if (strcmp(string, "true") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_TRUE;
        return true;
    }
    if (strcmp(string, "false") == 0) {
        token->type = TOKEN_TYPE_KEYWORD;
        token->keyword = KEYWORD_FALSE;
        return true;
    }
    token->type = TOKEN_TYPE_IDENTIFIER;
    token->string = string;
    return false;
}

static bool is_operator(int c, Token* token)
{

    switch (c) {

    case '+':
        token->type = TOKEN_TYPE_PLUS;
        return true;
    case '-':
        token->type = TOKEN_TYPE_MINUS;
        return true;
        /* case '*':
             token->type = TOKEN_TYPE_MUL;
                 return true;
           case '/':
             token->type = TOKEN_TYPE_DIV;
             return true;*/
    case '=': {
        int next_c = scanner_fgetc();
        if (next_c == '=')
            token->type = TOKEN_TYPE_EQ;
        else {
            scanner_ungetc(next_c);
            token->type = TOKEN_TYPE_ASSIGN;
        }
        return true;
    }
    case '!': {
        int next_c = scanner_fgetc();
        if (next_c == '=') {
            token->type = TOKEN_TYPE_NEQ;
        } else {
            scanner_ungetc(next_c);
            token->type = TOKEN_TYPE_NOT;
        }
        return true;
    }
    case '&': {
        if (scanner_fgetc() != '&') {
            error_exit(ERR_LEXICAL, "line %d: only && is allowed", current_line);
        }
        token->type = TOKEN_TYPE_AND;
        return true;
    }
    case '|': {
        if (scanner_fgetc() != '|') {
            error_exit(ERR_LEXICAL, "line %d: only || is allowed", current_line);
        }
        token->type = TOKEN_TYPE_OR;
        return true;
    }
    case '<': {
        int next_c = scanner_fgetc();
        if (next_c == '=') {
            token->type = TOKEN_TYPE_LTE;
        } else {
            scanner_ungetc(next_c);
            token->type = TOKEN_TYPE_LT;
        }
        return true;
    }
    case '>': {
        int next_c = scanner_fgetc();
        if (next_c == '=') {
            token->type = TOKEN_TYPE_GTE;
        } else {
            scanner_ungetc(next_c);
            token->type = TOKEN_TYPE_GT;
        }
        return true;
    }
    default:
        return false;
    }
}

// returns true if new line in comment
static bool skip_block_comment(void)
{
    int before_c = 0;
    int depth = 1;
    bool has_newline = false;
    int c;

    while ((c = scanner_fgetc()) != EOF) {
        if (c == '\n') {
            has_newline = true;
        }
        if (before_c == '/' && c == '*') {
            depth++;
            before_c = 0;
            continue;
        }
        if (before_c == '*' && c == '/') {
            depth--;
            before_c = 0;
            if (depth == 0) {
                return has_newline;
            }
            continue;
        }
        before_c = c;
    }
    error_exit(ERR_LEXICAL, "line %d: block comment not closed", current_line);
    return false;
}

static void expect_end_of_line_after_comment(void)
{
    int c = scanner_fgetc();
    while (true) {
        while (c == ' ' || c == '\t') {
            c = scanner_fgetc();
        }
        if (c != '/') {
            break;
        }
        int next_c = scanner_fgetc();
        if (next_c == '/') {
            while ((c = scanner_fgetc()) != '\n' && c != EOF) { }
            break;
        }
        if (next_c != '*') {
            break;
        }
        skip_block_comment();
        c = scanner_fgetc();
    }
    if (c != '\n' && c != EOF) {
        error_exit(ERR_LEXICAL, "line %d: token after a block comment with new line", current_line);
    }
    scanner_ungetc(c);
}

// if real, sets token_type to indent/dedent
static bool is_real_line(int* c, TokenType* token_type)
{
    int indent = 0;
    bool t_seen = false;
    *token_type = TOKEN_TYPE_EMPTY;

    while (*c == ' ' || *c == '\t') {
        if (*c == ' ') {
            indent++;
        } else {
            t_seen = true;
        }
        *c = scanner_fgetc();
    }

    while (*c == '/') {
        int next_c = scanner_fgetc();
        if (next_c == '/') {
            while ((*c = scanner_fgetc()) != '\n' && *c != EOF) { }
            return false;
        }
        if (next_c != '*') {
            scanner_ungetc(next_c);
            break;
        }
        if (skip_block_comment()) {
            expect_end_of_line_after_comment();
        }
        *c = scanner_fgetc();
        while (*c == ' ' || *c == '\t') {
            *c = scanner_fgetc();
        }
    }

    if (*c == '\n' || *c == EOF) {
        return false;
    }

    if (t_seen) {
        error_exit(ERR_LEXICAL, "line %d: \\t in indentation", current_line);
    }

    // a continuation line inside parentheses must be indented deeper than its logical line; a closing ')' may stay level
    if (paren_count > 0) {
        if (indent < indent_top() || (indent == indent_top() && *c != ')')) {
            error_exit(ERR_LEXICAL, "line %d: expected a deeper indent inside parentheses", current_line);
        }
        return true;
    }

    if (indent > indent_top()) {
        indent_push(indent);
        *token_type = TOKEN_TYPE_INDENT;
    } else if (indent < indent_top()) {
        int dedents = 0;
        while (indent_top() > indent) {
            indent_pop();
            dedents++;
        }

        if (indent_top() != indent) {
            error_exit(ERR_LEXICAL, "line %d: no matching indent(%d) on stack", current_line, indent);
        }

        dedents_remaining = dedents - 1;
        *token_type = TOKEN_TYPE_DEDENT;
    }
    return true;
}

static void scan_token(Token* token)
{
    if (token == NULL) {
        error_exit(ERR_INTERNAL, "no token in scanner");
    }

    if (source_file == NULL) {
        error_exit(ERR_INTERNAL, "no input file in scanner");
    }

    // set default values for token
    scanner_token_init(token);

    if (dedents_remaining > 0) {
        dedents_remaining--;
        token->type = TOKEN_TYPE_DEDENT;
        return;
    }

    // ends scanner proccess
    bool scanner_active = true;

    // initial scanner state
    ScannerState scanner_state = SCANNER_STATE_START;

    while (scanner_active) {
        int c = scanner_fgetc();

        switch (scanner_state) {
        case SCANNER_STATE_START:
            if (c == EOF) {
                if (!line_is_empty) {
                    token->type = TOKEN_TYPE_EOL;
                    line_is_empty = true;
                } else if (indent_top() > 0) {
                    int dedents = 0;
                    while (indent_top() > 0) {
                        indent_pop();
                        dedents++;
                    }
                    dedents_remaining = dedents - 1;
                    token->type = TOKEN_TYPE_DEDENT;
                } else {
                    token->type = TOKEN_TYPE_EOF;
                }
                scanner_active = false;
                break;
            }

            if (at_line_start) {
                TokenType indent_type;
                if (!is_real_line(&c, &indent_type)) {
                    break;
                }

                at_line_start = false;
                scanner_ungetc(c);

                if (indent_type != TOKEN_TYPE_EMPTY) {
                    token->type = indent_type;
                    scanner_active = false;
                }
                break;
            }

            if (c == ' ' || c == '\t') {
                break;
            } else if (c == '\n') {
                if (paren_count == 0 && !line_is_empty) {
                    token->type = TOKEN_TYPE_EOL;
                    line_is_empty = true;
                    scanner_active = false;
                }
                at_line_start = true;
                break;
            } else if (isdigit(c)) {
                line_is_empty = false;
                scanner_ungetc(c);
                scanner_state = SCANNER_STATE_INT_OR_DOUBLE;
                break;
            } else if (c == '.') {
                line_is_empty = false;
                int next_c = scanner_fgetc();
                scanner_ungetc(next_c);
                if (!isdigit(next_c)) {
                    token->type = TOKEN_TYPE_DOT;
                    scanner_active = false;
                    break;
                }
                scanner_ungetc(c);
                scanner_state = SCANNER_STATE_INT_OR_DOUBLE;
                break;
            }
            if (isalpha(c) || c == '_') {
                line_is_empty = false;
                scanner_ungetc(c);
                scanner_state = SCANNER_STATE_IDENTIFIER;
                break;
            } else if (is_operator(c, token)) // operators
            {
                line_is_empty = false;
                scanner_active = false;
                break;
            } else if (c == ':') {
                line_is_empty = false;
                token->type = TOKEN_TYPE_COLON;
                scanner_active = false;
                break;
            } else if (c == ';') {
                line_is_empty = false;
                token->type = TOKEN_TYPE_SEMICOLON;
                scanner_active = false;
                break;
            } else if (c == '@') {
                line_is_empty = false;
                token->type = TOKEN_TYPE_AT;
                int next_c = scanner_fgetc();
                scanner_ungetc(next_c);
                if (isalpha(next_c) || next_c == '_') {
                    char* word = safe_malloc(1);
                    word[0] = '\0';
                    while ((c = scanner_fgetc()) != EOF && (isalnum(c) || c == '_')) {
                        append_char_to_string(&word, c);
                    }
                    scanner_ungetc(c);
                    token->string = word;
                }
                scanner_active = false;
                break;
            } else if (c == ',') {
                line_is_empty = false;
                token->type = TOKEN_TYPE_COMMA;
                scanner_active = false;
                break;
            } else if (c == '(') {
                line_is_empty = false;
                token->type = TOKEN_TYPE_LPAREN;
                paren_count++;
                scanner_active = false;
                break;
            } else if (c == ')') {
                line_is_empty = false;
                token->type = TOKEN_TYPE_RPAREN;
                if (paren_count > 0) {
                    paren_count--;
                }
                scanner_active = false;
                break;
            } else if (c == '/') // commmentary or operator
            {
                int next_c = scanner_fgetc();
                if (next_c == '/') {
                    while ((c = scanner_fgetc()) != '\n' && c != EOF) {
                        // jenom ignoruje obsah komentare
                    }
                    scanner_ungetc(c);
                    continue;
                }

                else if (next_c == '*') {
                    if (skip_block_comment()) {
                        expect_end_of_line_after_comment();
                    }
                    continue;

                } else // neni komentar, pouze deleni
                {
                    line_is_empty = false;
                    scanner_ungetc(next_c);
                    token->type = TOKEN_TYPE_DIV;
                    scanner_active = false;
                    break;
                }
            }

            else if (c == '*') {
                line_is_empty = false;
                token->type = TOKEN_TYPE_MUL;
                scanner_active = false;
                break;
            } else if (c == '"') {
                line_is_empty = false;
                int next_c = scanner_fgetc();
                if (next_c == '"') {
                    int next_next_c = scanner_fgetc();
                    if (next_next_c == '"') {
                        scanner_state = SCANNER_STATE_STRING_BLOCK; // 3 uvozovky => string block
                    } else {
                        scanner_ungetc(next_next_c); // 2 uvozovky
                        char* str = safe_malloc(1);
                        str[0] = '\0';
                        token->type = TOKEN_TYPE_STRING;
                        token->string = str;
                        scanner_active = false;
                    }

                } else // jedna uvozovka
                {
                    scanner_ungetc(next_c);
                    scanner_state = SCANNER_STATE_STRING_IN_APOSTROPHES;
                }
                break;
            } else {
                error_exit(ERR_LEXICAL, "line %d: unknown char '%c'", current_line, c);
            }
            break;

        case SCANNER_STATE_STRING_IN_APOSTROPHES: {
            scanner_ungetc(c);
            char* str = safe_malloc(1);
            str[0] = '\0';

            while ((c = scanner_fgetc()) != EOF) {
                if (c == '"') {
                    token->type = TOKEN_TYPE_STRING;
                    token->string = str;
                    scanner_active = false;
                    break;
                } else if (c == '\n') {
                    free(str);

                    scanner_active = false;
                    error_exit(ERR_LEXICAL, "line %d: new line inside of a string", current_line);
                } else if (c == '\\') {
                    int next_c = scanner_fgetc();

                    if (next_c == '\\') {
                        append_char_to_string(&str, '\\');
                        continue;
                    } else if (next_c == '"') {
                        append_char_to_string(&str, '\"');
                        continue;
                    }

                    else if (next_c == 't') {
                        append_char_to_string(&str, '\t');
                        continue;
                    } else if (next_c == 'n') {
                        append_char_to_string(&str, '\n');
                        continue;
                    } else if (next_c == 'r') {
                        append_char_to_string(&str, '\r');
                        continue;
                    } else {

                        free(str);
                        scanner_active = false;
                        error_exit(ERR_LEXICAL, "line %d: unknown symbol after '\\'", current_line);
                        break;
                    }
                }
                append_char_to_string(&str, c); // normalni char
            }
            if (c == EOF) {

                free(str);
                scanner_active = false;
                error_exit(ERR_LEXICAL, "line %d: unfinished string", current_line);
            }

            break;
        }
        case SCANNER_STATE_INT_OR_DOUBLE: {
            bool is_double = false;
            char* num = safe_malloc(1);
            num[0] = '\0';

            scanner_ungetc(c);

            while ((c = scanner_fgetc()) != EOF) {
                if (isdigit(c) || c == '_') {

                    append_char_to_string(&num, c);
                } else if (c == 'd' || c == 'D') {
                    is_double = true;
                    append_char_to_string(&num, c);
                } else if (c == '.') {
                    int next_c = scanner_fgetc();
                    scanner_ungetc(next_c);

                    if (isalpha(next_c) && next_c != 'e' && next_c != 'E') {
                        scanner_ungetc(c);
                        break;
                    }

                    is_double = true;
                    append_char_to_string(&num, c);

                } else if (c == 'e' || c == 'E') {
                    is_double = true;
                    append_char_to_string(&num, c);

                    int next_c = scanner_fgetc();
                    if (next_c == '+' || next_c == '-' || (isdigit(next_c))) // znamenko
                    {
                        append_char_to_string(&num, next_c);
                    } else
                        scanner_ungetc(next_c);
                } else {
                    scanner_ungetc(c);
                    break;
                }
            }
            if (!is_valid_number(num, is_double)) {
                free(num);
                scanner_active = false;
                error_exit(ERR_LEXICAL, "line %d: wrong number format", current_line);
            }
            if (is_double) {
                token->type = TOKEN_TYPE_DOUBLE;
            } else
                token->type = TOKEN_TYPE_INT;

            token->string = num;
            scanner_active = false;

            break;
        }

        case SCANNER_STATE_IDENTIFIER: {

            char* word = safe_malloc(1);
            word[0] = '\0';

            scanner_ungetc(c); // priprava pro while

            while ((c = scanner_fgetc()) != EOF && (isalnum(c) || c == '_')) {
                append_char_to_string(&word, c);
            }
            scanner_ungetc(c); // vrartime \0

            if (strcmp(word, "_") == 0) {
                error_exit(ERR_LEXICAL, "line %d: '_' can't be an identifier", current_line);
            }

            if (is_keyword(token, word)) {
                free(word); // automaticky nastavi data tokenu
            }

            scanner_state = SCANNER_STATE_FALSE;
            scanner_active = false;
            break;
        }
        case SCANNER_STATE_STRING_BLOCK: {
            scanner_ungetc(c);
            char* str2 = safe_malloc(1);
            str2[0] = '\0';

            char before_c = 0;
            char before_before_c = 0;
            bool is_closed = false;

            while ((c = scanner_fgetc()) != EOF) {
                if (c == '"' && before_c == '"' && before_before_c == '"') {
                    is_closed = true;
                    break;
                }
                if (before_before_c != 0)
                    append_char_to_string(&str2, before_before_c);
                before_before_c = before_c; // automaticky si to posune bez dalsiho scanner_fgetc
                before_c = c;
            }
            if (!is_closed) // spatne ukonceni
            {
                free(str2);
                error_exit(ERR_LEXICAL, "line %d: unfinished string", current_line);
            }
            token->type = TOKEN_TYPE_STRING_BLOCK;
            token->string = str2;
            scanner_active = false;
            break;
        }

        default:
            break;
        }
    }
    token->line = current_line;
}

const Token* scanner_peek_token(void)
{
    if (!peeked) {
        scan_token(&peek_token);
        peeked = true;
    }
    return &peek_token;
}

void scanner_get_token(Token* token)
{
    if (peeked) {
        *token = peek_token;
        peeked = false;
    } else {
        scan_token(token);
    }
}

void token_free(Token* token)
{
    free(token->string);
    token->string = NULL;
}
