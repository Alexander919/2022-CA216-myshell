#include "util.h"
#include "darray.h"

#include <stdlib.h>
#include <string.h>
/* $ ~ are handled later, at parser stage as word expansion */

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

struct token {
  Darray *segments;
  enum token_type type;
  int position;
  int length;
};

typedef struct token Token ;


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

static void segment_cleaner(void *data)
{
  struct segment *segment = data;
  free(segment->text);
  free(segment);
}

static void token_cleaner(void *data)
{
  Token *token = data;
  darray_destroy(token->segments, segment_cleaner);
  free(token);
}

static void push_segment(Darray *segments, const char *text, size_t length,
                         enum quote_state state)
{
  struct segment *segment;

  /* Empty quotes contribute an argument; gaps between quotes do not. */
  if(length == 0 && state == unquoted_e) return;

  segment = xmalloc(1, sizeof(struct segment));
  segment->text = xmalloc(length + 1, sizeof(char));
  strncpy2(segment->text, text, length);
  segment->length = length;
  segment->state = state;
  darray_push(segments, segment);
}

static void push_token(Darray *tokens, const char *input, int start, int length,
                       Darray *segments)
{
  Token *token = xmalloc(1, sizeof(struct token));

  token->segments = segments;
  token->type = match_operator(input + start);
  token->length = length;
  token->position = start;

  darray_push(tokens, token);
}

/* called only for quote characters. */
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
  int start = 0;
  int segment_start = 0;
  enum quote_state qs = unquoted_e;

  Darray *tokens = darray_create();
  Darray *segments = NULL;

  for(i = 0; ; i++) {
    char ch = input_string[i];
    int end = is_end(ch);

    if(end || (is_whitespace(ch) && qs == unquoted_e)) {
      if(qs != unquoted_e) break; /* Unclosed quote at end of input. */
      if(segments != NULL) {
        push_segment(segments, input_string + segment_start, i - segment_start, qs);
        push_token(tokens, input_string, start, i - start, segments);
        segments = NULL;
      }
      if(end) return tokens;
      continue;
    }

    if(segments == NULL) {
      segments = darray_create();
      start = i;
      segment_start = i;
    }

    if(ch == '\\' && qs != single_quoted_e) {
      char next = input_string[i + 1];

      if(is_end(next)) break;

      /* Skip escaped delimiters but keep the backslash for word expansion. */
      if(qs == unquoted_e ||
         (qs == double_quoted_e && strchr("\"\\", next) != NULL)) {
        i++;
      }
    }
    else if(is_quote(ch)) {
      enum quote_state new_qs = quote_state(qs, ch);
      if(new_qs != qs) {
        push_segment(segments, input_string + segment_start, i - segment_start, qs);
        segment_start = i + 1;
        qs = new_qs;
      }
    }
  }

  /* Incomplete input: the current segments have no owning token yet. */
  darray_destroy(segments, segment_cleaner);
  darray_destroy(tokens, token_cleaner);
  return NULL;
}
