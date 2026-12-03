#include "util.h"
#include "darray.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* $ ~ are handled later, at parser stage as word expansion */
/* need to recognize \ "" and '' */
/*
 Character	Name	                Purpose
 \	        Backslash	            Escapes the next character (with some exceptions)
 "	        Double quote	        Groups text into a word while allowing certain expansions
 '	        Single quote	        Treats enclosed characters literally

 hello'$USER'"$HOME"world - is a single word
 */

/* token type enum, starts with 0 */
enum token_type {
  word_e              = 0,
  redirect_input_e    = 1, /* < */
  redirect_output_e   = 2, /* > */
  redirect_append_e   = 3, /* >> */
  pipe_e              = 4, /* | */
  logical_and_e       = 5, /* && */
  logical_or_e        = 6, /* || */
  background_e        = 7, /* & */
  separator_e         = 8, /* ; */
  end_e
};

/* struct to match operators */
static const struct
{
  const char *oper;       /* operator */
  const int length;       /* operator length */
  enum token_type type;   /* token type of the corresponding operator */
}
operators[] = {
  { ">>", 2, redirect_append_e  },
  { "&&", 2, logical_and_e      },
  { "||", 2, logical_or_e       },
  { "<" , 1, redirect_input_e   },
  { ">" , 1, redirect_output_e  },
  { "|" , 1, pipe_e             },
  { "&" , 1, background_e       },
  { ";" , 1, separator_e        }
};

enum quote_state {
  unquoted_e,
  single_quoted_e,
  double_quoted_e
};

struct segment {
  char *text;
  size_t length;
  enum quote_state state;
};

/* TODO: replace name with Darray of segments */
struct token {
  char *name;
  enum token_type type;
  int position;
  int length;
};

typedef struct token Token ;

/* darray_print callback */
static void token_printer(void *elem)
{
  Token *token = elem;
  printf("name=[%s], length=%d, position=%d, type=%d\n", token->name, token->length, token->position, token->type);
}

static enum token_type match_operator(const char *input)
{
  size_t k;
  for(k = 0; k < sizeof(operators) / sizeof(operators[0]); k++) {
    if(strncmp(input, operators[k].oper, operators[k].length) == 0) {
      return operators[k].type; /* operator found */
    }
  }
  return word_e; /* no match */
}

/* callback for darray_destroy */
static void token_cleaner(void *data)
{
  Token *token = data;
  free(token->name);
  free(token);
}

static void push_token(Darray *tokens, const char *input, int start, int length)
{
  char *value = xmalloc(max_data, sizeof(char));
  Token *token = xmalloc(1, sizeof(struct token));

  strncpy2(value, input + start, length);

  token->name = value;
  token->type = match_operator(value);
  token->length = length;
  token->position = start;

  darray_push(tokens, token);
}

/* Called only for quote characters. */
static enum quote_state quote_state(enum quote_state state, char ch)
{
  if (state == unquoted_e)
    return ch == '\'' ? single_quoted_e : double_quoted_e;

  if ((state == single_quoted_e && ch == '\'') ||
      (state == double_quoted_e && ch == '"'))
    return unquoted_e;

  return state;
}

Darray *tokenize(const char *input_string)
{
  int i;
  int ct_len = 0;
  int start = 0;
  enum quote_state qs = unquoted_e;

  Darray *tokens = darray_create();

  for(i = 0; ; i++) {
    char ch = input_string[i];
    int end = is_end(ch);

    if (ch == '\\' && qs != single_quoted_e) { /* backslash has no special behaviour inside single quotes */
      char next = input_string[i + 1];

      if (is_end(next)) {
        darray_destroy(tokens, token_cleaner);
        return NULL; /* incomplete input for this one-line tokenizer. */
      }

      if (qs == unquoted_e || strchr("\"\\", next) != NULL) {
        if (ct_len == 0) start = i;

        ct_len += 2;
        i++;       /* skip the escaped character. */
        continue;  /* the for loop advances to the character after it. */
      }
    }

    if(end || (is_whitespace(ch) && qs == unquoted_e)) {
      if(ct_len != 0) {
        push_token(tokens, input_string, start, ct_len);

        ct_len = 0; /* reset current token length */
      }
      if(end) break;
    }
    else {
      if(ct_len == 0) start = i; /* start index of the token */
      /* change mode if input is quoted */
      if(is_quote(ch)) qs = quote_state(qs, ch);

      ct_len++; /* increment current token length */
    }
  }

  return tokens;
}

void parse(void)
{

}

void execute(void)
{

}

int main(void)
{
  Darray *arr1 = tokenize("   echo    xhello   ");
  Darray *arr2 = tokenize("echo || hello > test.txt &");
  Darray *arr3 = tokenize("echo \"hello world\" > output.txt");
  Darray *arr4 = tokenize("echo hello'$USER'\"$HOME\"world");
  Darray *arr5 = tokenize("echo \"it's fine\"");
  Darray *arr6 = tokenize("echo\\ next");

  darray_print(arr1, token_printer);
  darray_print(arr2, token_printer);
  darray_print(arr3, token_printer);
  darray_print(arr4, token_printer);
  darray_print(arr5, token_printer);
  darray_print(arr6, token_printer);

  darray_destroy(arr1, token_cleaner);
  darray_destroy(arr2, token_cleaner);
  darray_destroy(arr3, token_cleaner);
  darray_destroy(arr4, token_cleaner);
  darray_destroy(arr5, token_cleaner);
  darray_destroy(arr6, token_cleaner);

  return 0;
}
