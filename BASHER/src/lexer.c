#include "lexer.h"

static void append_char(char **buffer, size_t *len, size_t *cap, char c) {
    if (*len + 1 >= *cap) {
        size_t new_cap = *cap == 0 ? 16 : *cap * 2;
        char *new_buf = realloc(*buffer, new_cap);
        if (!new_buf) {
            free(*buffer);
            *buffer = NULL;
            return;
        }
        *buffer = new_buf;
        *cap = new_cap;
    }
    (*buffer)[(*len)++] = c;
    (*buffer)[*len] = '\0';
}

static char *collect_word(const char **p, bool *error) {
    char *buf = NULL;
    size_t len = 0, cap = 0;
    const char *s = *p;

    while (*s != '\0') {
        if ((*s == ' ' || *s == '\t' || *s == '\n' || *s == '|' || *s == '&' || *s == ';' || *s == '(' || *s == ')' || *s == '<' || *s == '>')) {
            break;
        }
        if (*s == '\\') {
            s++;
            if (*s == '\0') {
                append_char(&buf, &len, &cap, '\\');
                break;
            }
            append_char(&buf, &len, &cap, *s);
            s++;
            continue;
        }
        if (*s == '\'') {
            s++;
            while (*s && *s != '\'') {
                append_char(&buf, &len, &cap, *s);
                s++;
            }
            if (*s == '\0') {
                *error = true;
                free(buf);
                return NULL;
            }
            s++;
            continue;
        }
        if (*s == '"') {
            s++;
            while (*s && *s != '"') {
                if (*s == '\\') {
                    s++;
                    if (*s == '\0') {
                        *error = true;
                        free(buf);
                        return NULL;
                    }
                    if (*s == '"' || *s == '\\' || *s == '\n') {
                        append_char(&buf, &len, &cap, *s);
                        s++;
                        continue;
                    }
                    append_char(&buf, &len, &cap, '\\');
                    append_char(&buf, &len, &cap, *s);
                    s++;
                    continue;
                }
                append_char(&buf, &len, &cap, *s);
                s++;
            }
            if (*s == '\0') {
                *error = true;
                free(buf);
                return NULL;
            }
            s++;
            continue;
        }
        append_char(&buf, &len, &cap, *s);
        s++;
    }

    *p = s;
    return buf;
}

int lex_line(const char *input, Token **tokens_out, int *count_out) {
    Token *tokens = NULL;
    int count = 0, cap = 0;
    const char *p = input;

    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\r') {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        if (*p == '#') {
            while (*p && *p != '\n') {
                p++;
            }
            continue;
        }
        if (*p == '\n') {
            p++;
            if (count == cap) {
                Token *tmp = realloc(tokens, (cap + 8) * sizeof(Token));
                if (!tmp && cap != 0) {
                    free_tokens(tokens, count);
                    return -1;
                }
                tokens = tmp;
                cap += 8;
            }
            tokens[count].type = TOK_OPERATOR;
            tokens[count].value = strdup(";");
            count++;
            continue;
        }

        if (strncmp(p, "&&", 2) == 0 || strncmp(p, "||", 2) == 0 || strncmp(p, ">>", 2) == 0) {
            const char *op = (*p == '&') ? "&&" : ((*p == '|') ? "||" : ">>");
            if (count == cap) {
                Token *tmp = realloc(tokens, (cap + 8) * sizeof(Token));
                if (!tmp && cap != 0) {
                    free_tokens(tokens, count);
                    return -1;
                }
                tokens = tmp;
                cap += 8;
            }
            tokens[count].type = TOK_OPERATOR;
            tokens[count].value = strdup(op);
            count++;
            p += 2;
            continue;
        }

        if (*p == '|' || *p == '&' || *p == ';' || *p == '(' || *p == ')' || *p == '<' || *p == '>') {
            char op[3] = {0};
            op[0] = *p;
            if (count == cap) {
                Token *tmp = realloc(tokens, (cap + 8) * sizeof(Token));
                if (!tmp && cap != 0) {
                    free_tokens(tokens, count);
                    return -1;
                }
                tokens = tmp;
                cap += 8;
            }
            tokens[count].type = TOK_OPERATOR;
            tokens[count].value = strdup(op);
            count++;
            p++;
            continue;
        }

        bool error = false;
        char *word = collect_word(&p, &error);
        if (error || word == NULL) {
            free_tokens(tokens, count);
            return -1;
        }
        if (word[0] == '\0') {
            free(word);
            continue;
        }
        if (count == cap) {
            Token *tmp = realloc(tokens, (cap + 8) * sizeof(Token));
            if (!tmp && cap != 0) {
                free_tokens(tokens, count);
                free(word);
                return -1;
            }
            tokens = tmp;
            cap += 8;
        }
        tokens[count].type = TOK_WORD;
        tokens[count].value = word;
        count++;
    }

    if (count == cap) {
        Token *tmp = realloc(tokens, (cap + 8) * sizeof(Token));
        if (!tmp && cap != 0) {
            free_tokens(tokens, count);
            return -1;
        }
        tokens = tmp;
        cap += 8;
    }
    tokens[count].type = TOK_EOF;
    tokens[count].value = strdup("EOF");
    count++;

    *tokens_out = tokens;
    *count_out = count;
    return 0;
}

void free_tokens(Token *tokens, int count) {
    if (!tokens) {
        return;
    }
    for (int i = 0; i < count; i++) {
        free(tokens[i].value);
    }
    free(tokens);
}
