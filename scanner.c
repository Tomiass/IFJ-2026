/**
 * @file scanner.c
 * @brief Lexical analysis
 * @author Miroslav Mázik (xmazikm00)
 * 
 * @todo fix error handling
 * @todo keyword detection
 */

 #include "scanner.h"

 FILE *source_file = NULL;

 void scanner_get_token(Token *token)
 {
    if (token == NULL)
    {
        return; //error
    }

    if (source_file == NULL)
    {
        return; //error
    }

    //set default values for token
    scanner_token_init(token);
    
    //ends scanner proccess
    bool scanner_active = true;
    
    //initial scanner state
    ScannerState scanner_state = SCANNER_STATE_START;

    while(scanner_active)
    {
        char c = fgetc(source_file);

        switch (scanner_state)
        {
        case SCANNER_STATE_START:
            /* code */
            if (isdigit(c) || c == '-')
            {
                scanner_state = SCANNER_STATE_INT_OR_DOUBLE;
                break;
            }
            else if (c == '.')
            {
                scanner_state = SCANNER_STATE_DOUBLE;
                break;
            }
            else if (isalpha(c) || c == '_')
            {
                scanner_state = SCANNER_STATE_STRING_OR_KEYWORD;
                break;
            }
            else if (c == '\\')
            {
                scanner_state = SCANNER_STATE_ESCAPE_SEQ;
                break;
            }
            else if (c == '(')
            {
                char next_c = fgetc(source_file);
                if (next_c == ')')
                {
                    scanner_state = SCANNER_STATE_UNIT;
                    break;
                }
                else
                {
                    ungetc(next_c, source_file);
                    scanner_state = SCANNER_STATE_BRACKET_L;
                    break;
                }
            }
            else if (c == '/')          //commmentary or operator
            { 
                char next_c = fgetc(source_file);
                if (next_c == '/')
                {
                    scanner_state = SCANNER_STATE_COMMENTARY_LINE;
                    break;
                }
                else if (next_c == '*')
                {
                    scanner_state = SCANNER_STATE_COMMENTARY;
                    break;
                }
                else if (isdigit(c))
                {
                    scanner_state = SCANNER_STATE_OPERATOR;
                }
                else if (next_c == '.')
                {
                    char next_next_c = fgetc(source_file);
                    if(isdigit(next_next_c))
                    {
                        scanner_state = SCANNER_STATE_OPERATOR;
                    }
                    else scanner_state = SCANNER_STATE_FALSE;
                    ungetc(next_next_c, source_file);
                }
                ungetc(next_c, source_file);
                break;
            }
            else if (c == '"')
            {
                char next_c = fgetc(source_file);
                if (isalpha(next_c) || isdigit(next_c) || next_c == '_' || next_c == '\\' || next_c == ' ')
                {
                    scanner_state = SCANNER_STATE_STRING_IN_APOSTROPHES;
                    ungetc(next_c, source_file);
                    break;
                }
                else if (next_c == '"')
                {
                    char next_next_c = fgetc(source_file);
                    if (next_next_c == '"')
                    {
                        scanner_state = SCANNER_STATE_STRING_BLOCK;
                        break;
                    }
                    else scanner_state = SCANNER_STATE_FALSE;       //mozno prazdny string (doriesit neskor)
                    ungetc(next_next_c, source_file);
                }
                else scanner_state = SCANNER_STATE_FALSE;
                ungetc(next_c, source_file);
                break;
            }
            else if (is_operator(c, source_file))
            {
                scanner_state = SCANNER_STATE_OPERATOR;
                break;
            }
            else scanner_state = SCANNER_STATE_FALSE;
            break;
        
        case SCANNER_STATE_ESCAPE_SEQ:
            /*code*/
            if (c == '\\')
            {
                scanner_state = SCANNER_STATE_ESCAPE_BACKSLASH;
                break;
            }
            else if (c == 'n')
            {
                scanner_state = SCANNER_STATE_ESCAPE_NEWLINE;
                break;
            }
            else if (c == 't')
            {
                scanner_state = SCANNER_STATE_ESCAPE_TAB;
                break;
            }
            else if (c == '"')
            {
                scanner_state = SCANNER_STATE_ESCAPE_APOSTROPHE;
                break;
            }
            else if (c == 'r')
            {
                scanner_state = SCANNER_STATE_ESCAPE_R;
                break;
            }
            else scanner_state = SCANNER_STATE_FALSE;
            break;
        
        case SCANNER_STATE_INT_OR_DOUBLE:
            /* code */
            if (c == ' ')
            {
                scanner_state = SCANNER_STATE_INT;
                // TODO: assign token final values
                token->type = TOKEN_TYPE_INT;
                scanner_active = false;
                break;
            }
            else if (c == '.')
            {
                scanner_state = SCANNER_STATE_DOUBLE;
                break;
            }
            else if (!isdigit(c) || c != '_')
            {
                scanner_state =  SCANNER_STATE_FALSE;
                break;
            }
            break;
        
        case SCANNER_STATE_DOUBLE:
            if (c == 'd' || c == 'D' || c == ' ')
            {
                // TODO: assign token final values
                token->type = TOKEN_TYPE_DOUBLE;
                scanner_active = false;
                break;
            }
            else if (c == 'e' || c == 'E')
            {
                scanner_state = SCANNER_STATE_DOUBLE_EXP;
                break;
            }
            else if (!isdigit(c) || c != '_')
            {
                scanner_state = SCANNER_STATE_FALSE;
                break;
            }
            break;
            
        case SCANNER_STATE_STRING_OR_KEYWORD:
        
            // TODO: check for keywords

            if (c == ' ' || c == ':' || c == ')' || c == '(')
            {
                scanner_state = SCANNER_STATE_IDENTIFIER;
                break;
            }
            else if (!isdigit(c) || !isalpha(c) || c != '_')
            {
                scanner_state = SCANNER_STATE_FALSE;
                break;
            }
            break;

        default:
            break;
        }
    }

 }

 bool is_operator(char c, FILE *source_file)
 {
    if (c == '+' || c == '-' || c == '/' || c == '*')
    {
        return true;
    }
    else if (c == '=' || c == '!')
    {
        char next_c = fgetc(source_file);
        if (next_c == '=' || (c == '=' && (isdigit(next_c) || next_c == '.')))
        {
            ungetc(next_c, source_file);
            return true;
        }
        else
        {
            ungetc(next_c, source_file);
            return false;
        }
    }
    else if (c == '<' || c == '>')
    {
        char next_c = fgetc(source_file);
        if (next_c == '=')
        {
            ungetc(next_c, source_file);
            return true;
        }
        else
        {
            ungetc(next_c, source_file);
            return false;
        }
    }
    else return false;
 }

 void scanner_token_init(Token *token)
 {
    token->type = TOKEN_TYPE_EMPTY;
    token->keyword = KEYWORD_EMPTY;
    token->string = "";
 }