#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/tokenizer.c"

static void segment_printer(void *elem)
{
  static const char *const states[] = { "unquoted", "single-quoted", "double-quoted" };
  struct segment *segment = elem;
  printf("  text=[%s], length=%lu, state=%s\n", segment->text,
         (unsigned long)segment->length, states[segment->state]);
}

static void token_printer(void *elem)
{
  Token *token = elem;
  printf("token: length=%d, position=%d, type=%d\n",
         token->length, token->position, token->type);
  darray_print(token->segments, segment_printer);
}

static void test_examples(void)
{
  static const struct {
    const char *input;
    size_t count;
  } cases[] = {
    { "   echo    xhello   ", 2 },
    { "echo || hello > test.txt &", 6 },
    { "echo \"hello world\" > output.txt", 4 },
    { "echo hello'$USER'\"$HOME\"world", 2 },
    { "echo \"it's fine\"", 2 },
    { "echo\\ next", 1 }
  };
  size_t i;

  for(i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    Darray *tokens = tokenize(cases[i].input);
    assert(tokens != NULL && darray_count(tokens) == cases[i].count);
    darray_print(tokens, token_printer);
    darray_destroy(tokens, token_cleaner);
  }
}

static void check_segment(const Token *token, size_t index, const char *text,
                          enum quote_state state)
{
  const struct segment *segment;
  assert(index < darray_count(token->segments));
  segment = token->segments->value[index];
  assert(segment->state == state);
  assert(segment->length == strlen(text));
  assert(strcmp(segment->text, text) == 0);
}

static void test_segments(void)
{
  const char *input = "echo hello'$USER'\"$HOME\"world";
  Darray *tokens = tokenize(input);
  Token *token;

  assert(tokens != NULL && darray_count(tokens) == 2);
  token = tokens->value[1];
  assert(token->position == 5);
  assert(token->length == (int)strlen(input + token->position));
  assert(darray_count(token->segments) == 4);
  check_segment(token, 0, "hello", unquoted_e);
  check_segment(token, 1, "$USER", single_quoted_e);
  check_segment(token, 2, "$HOME", double_quoted_e);
  check_segment(token, 3, "world", unquoted_e);
  darray_destroy(tokens, token_cleaner);

  tokens = tokenize("'' \"\" \"it's fine\" echo\\ next \"a\\\"b\" '>' >");
  assert(tokens != NULL && darray_count(tokens) == 7);
  check_segment(tokens->value[0], 0, "", single_quoted_e);
  check_segment(tokens->value[1], 0, "", double_quoted_e);
  check_segment(tokens->value[2], 0, "it's fine", double_quoted_e);
  check_segment(tokens->value[3], 0, "echo\\ next", unquoted_e);
  check_segment(tokens->value[4], 0, "a\\\"b", double_quoted_e);
  token = tokens->value[5];
  assert(token->type == word_e);
  check_segment(token, 0, ">", single_quoted_e);
  token = tokens->value[6];
  assert(token->type == redirect_output_e);
  check_segment(token, 0, ">", unquoted_e);
  darray_destroy(tokens, token_cleaner);

  assert(tokenize("echo part'unfinished") == NULL);
  assert(tokenize("echo 'part'\\") == NULL);
}

static int test_operators(void)
{
  static const struct {
    const char *input;
    enum token_type expected;
  } cases[] = {
    { "<input.txt",      redirect_input_e  },
    { ">output.txt",     redirect_output_e },
    { ">>output.txt",    redirect_append_e },
    { "|wc",             pipe_e            },
    { "&&echo ok",       logical_and_e     },
    { "||echo fallback", logical_or_e      },
    { "&",               background_e      },
    { ";echo next",      separator_e       },

    /* Prefer a two-character match when both prefixes match. */
    { ">>>",             redirect_append_e },
    { "&&&",             logical_and_e     },
    { "|||",             logical_or_e      },
    { "<<",              redirect_input_e  },

    /* The function doesn't skip whitespace or scan ahead. */
    { "",                word_e            },
    { "hello",           word_e            },
    { " >",              word_e            },
    { "hello>out.txt",   word_e            }
  };
  size_t i;
  int failed = 0;

  for(i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    enum token_type actual = match_operator(cases[i].input);

    if(actual != cases[i].expected) {
      fprintf(stderr, "match_operator(\"%s\"): expected %d, got %d\n",
              cases[i].input, (int)cases[i].expected, (int)actual);
      failed = 1;
    }
  }

  return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}

int main(void)
{
  int status = test_operators();

  test_examples();
  test_segments();
  if(status == EXIT_SUCCESS)
    puts("All tokenizer tests passed.");

  return status;
}
