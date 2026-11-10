// authors: Tomáš Teplan (xteplat00), Miroslav Mázik (xmazikm00)

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "scanner.h"
#include "dynstring.h"
#include "error.h"
#include "common.h"

FILE* source_file = NULL;

static int current_line = 1;

static int scanner_fgetc(void)
{
    int c = fgetc(source_file);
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
    if (c == '\n') {
        current_line--;
    }
    ungetc(c, source_file);
}

static void scanner_token_init(Token* token)
{
    token->type = TOKEN_TYPE_EMPTY;
    token->keyword = KEYWORD_EMPTY;
    token->string = "";
    token->line = current_line;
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
        }
        else{
            error_exit(ERR_LEXICAL, "line %d: '!' without '=' after it", current_line);
        }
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

void scanner_get_token(Token* token)
{
    if (token == NULL) {
        return; // error
    }

    if (source_file == NULL) {
        return; // error
    }

    // set default values for token
    scanner_token_init(token);

    // ends scanner proccess
    bool scanner_active = true;
    bool start_of_line = true;

    // initial scanner state
    ScannerState scanner_state = SCANNER_STATE_START;

    while (scanner_active) {
        int c = scanner_fgetc();

        switch (scanner_state) {
        case SCANNER_STATE_START:
            if (c == EOF) {
                token->type = TOKEN_TYPE_EOF;
                scanner_active = false;
                break;
            }

            else if (isdigit(c)) {
                start_of_line = false;
                scanner_ungetc(c);
                scanner_state = SCANNER_STATE_INT_OR_DOUBLE;
                break;
            } else if (c == '.') {
                start_of_line = false;
                scanner_ungetc(c);
                scanner_state = SCANNER_STATE_INT_OR_DOUBLE;
                break;
            } else if (c == '\n') {
                start_of_line = true;
                break;
            } else if (c == '\t') // lexical error 1
            {
                if (start_of_line)
                    error_exit(ERR_LEXICAL, "line %d: tab in indentation", current_line);
                break;
            } else if (c == ' ') {
                break;
            } else {
                // start of the line reset
            }
            if (isalpha(c) || c == '_') {
                start_of_line = false;
                scanner_ungetc(c);
                scanner_state = SCANNER_STATE_IDENTIFIER;
                break;
            } else if (is_operator(c, token)) // operators
            {
                start_of_line = false;
                scanner_active = false;
                break;
            } else if (c == ':') {
                start_of_line = false;
                token->type = TOKEN_TYPE_COLON;
                scanner_active = false;
                break;
            } else if (c == ';') {
                start_of_line = false;
                token->type = TOKEN_TYPE_SEMICOLON;
                scanner_active = false;
                break;
            } else if (c == '@') {
                start_of_line = false;
                token->type = TOKEN_TYPE_AT;
                scanner_active = false;
                break;
             } else if (c == ',') {
                start_of_line = false;
                token->type = TOKEN_TYPE_COMMA;
                scanner_active = false;
                break;
            } else if (c == '(') {
                start_of_line = false;
                token->type = TOKEN_TYPE_LPAREN;
                scanner_active = false;
                break;
            } else if (c == ')') {
                start_of_line = false;
                token->type = TOKEN_TYPE_RPAREN;
                scanner_active = false;
                break;
            } else if (c == '/') // commmentary or operator
            {
                start_of_line = false;
                int next_c = scanner_fgetc();
                if (next_c == '/') {
                    while ((c = scanner_fgetc()) != '\n' && c != EOF) {
                        // jenom ignoruje obsah komentare
                        // fprintf(stderr, "Skip");
                    }
                    if (c == '\n') {
                        start_of_line = true;
                    }
                    continue;
                }

                else if (next_c == '*') {
                    int before_c = 0;
                    bool is_closed = false;

                    while ((c = scanner_fgetc()) != EOF) {
                        if (c == '\n') {
                            start_of_line = true;
                        }

                        if (before_c == '*' && c == '/') {
                            is_closed = true;
                            break;
                        }
                        before_c = c;
                    }
                    if (!is_closed)
                        error_exit(ERR_LEXICAL, "line %d: block comment not closed", current_line);
                    continue;

                } else // neni komentar, pouze deleni
                {
                    scanner_ungetc(next_c);
                    token->type = TOKEN_TYPE_DIV;
                    scanner_active = false;
                    break;
                }
            }

            else if (c == '*') {
                start_of_line = false;
                token->type = TOKEN_TYPE_MUL;
                scanner_active = false;
                break;
            } else if (c == '"') {
                start_of_line = false;
                scanner_ungetc(c);
                int next_c = scanner_fgetc();
                if (next_c == '"') {
                    scanner_ungetc(next_c);
                    int next_next_c = scanner_fgetc();
                    if (next_next_c == '"') {
                        scanner_ungetc(c);
                        scanner_state = SCANNER_STATE_STRING_BLOCK; // 3 uvozovky => string block

                    } else {
                        scanner_ungetc(next_next_c); // 2 uvozovky
                        scanner_ungetc(next_c);
                        scanner_state = SCANNER_STATE_STRING_IN_APOSTROPHES;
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

            if (is_keyword(token, word))
                free(word); // automaticky nastavi data tokenu

            scanner_state = SCANNER_STATE_FALSE;
            scanner_active = false;
            break;
        }
        case SCANNER_STATE_STRING_BLOCK: {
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
            if (before_before_c != 0)
                append_char_to_string(&str2, before_before_c);
            if (before_c != 0)
                append_char_to_string(&str2, before_c);

            if (!is_closed) // spatne ukonceni
            {
                free(str2);
                // lex chyba 1
                scanner_active = false;
                break;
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
