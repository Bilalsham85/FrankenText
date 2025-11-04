// FrankenText — C99 Markov sentence generator from Mary Shelley's Frankenstein
// Usage:
//   1) Put the Gutenberg file next to the executable as "pg84.txt" (or pass a
//   path as argv[1]). 2) Compile:  cc -std=c99 -O2 -Wall -Wextra -o frankentext
//   frankentext_markov.c 3) Run:      ./frankentext [path/to/pg84.txt]
//
// Notes:
// - Tokens are words split on whitespace; punctuation stays attached (e.g.,
// "apes!" is a token).
// - Sentences stop when a token ends with '.', '!' or '?'.
// - We store pointers into the single big text buffer (no string copies).

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_WORD_COUNT 15000
#define MAX_SUCCESSOR_COUNT (MAX_WORD_COUNT / 2)

// Big book buffer, filled at runtime from pg84.txt
static char *book = NULL;
static size_t book_len = 0;

// Array of tokens registered so far (unique). Each token points inside `book`.
static char *tokens[MAX_WORD_COUNT];
static size_t tokens_size = 0;

// Successor table: for each token id, a list of successor token pointers.
static char *succs[MAX_WORD_COUNT][MAX_SUCCESSOR_COUNT];
static size_t succs_sizes[MAX_WORD_COUNT];

// -------------------- File loading --------------------
char book[] = {
#embed "pg84.txt" /// Stores the content of the file as an array of chars.
    , '\0'};

// -------------------- Helpers --------------------

/// Overwrites non-printable characters in `book` with a space.
/// Non-printable characters may lead to duplicates like "\xefthe" vs "the".
static void replace_non_printable_chars_with_space(void) {

  for (size_t i = 0; book[i] != '\0';
       ++i) { //\0 it exest only at the end of the text will go throw all the
              // chars of the text until it reach to the end
    unsigned char ch = (unsigned char)book[i];
    if (!isprint(ch)) {
      book[i] = ' ';
    }
  }
}

/// Returns the id (index) of the token, creating it if necessary.
//*Keeps a unique list of word tokens in the global tokens[] array.
// Given a char *token(which points inside the big book buffer)
// Searches if an identical token string already exists (using strcmp)
// If found, returns its index (ID)
// If found, returns its index (ID)
// in the other words it will give every token an id (index) but without
// repeating(the same token can't have two addresses)
static size_t token_id(char *token) {
  // Linear search for existing token
  for (size_t id = 0; id < tokens_size;
       ++id) { // this loop will take the new token and compare with all other
               // tokens that already have id
    if (strcmp(tokens[id], token) == 0) {
      return id;
    }
  }
  tokens[tokens_size] = token; // token and tokens point to the same addres
  return tokens_size++;        // the first value it will return 0 then it will
                               // increment
}

/// Appends the token `succ` to the successors list of `token`.succ is a word
/// that comes right after token in the text
// succs is the database
// append_to_succs() is a function that inserts a new record into the database
// So the function doesn't return the array, but it modifies that succ 2D array
static void append_to_succs(char *token, char *succ) {
  size_t id = token_id(token);
  size_t *next_empty_index_ptr = &succs_sizes[id];
  succs[id][(*next_empty_index_ptr)++] = succ;
}

static int is_delim(char c, const char *delims) {
  //
  return strchr(delims, c) != NULL;
  // if the c found the list where delims point to return 1 else return 0
}

/// Creates tokens on `book` and fills `tokens` and `succs`.
static void tokenize_and_fill_succs(char *delimiters, char *str) {
  char *p = str; // it will point to the first character in the book
  char *prev = NULL;

  while (*p) {
    // Skip a run delimiters سلسلة من الفواصل
    //
    while (*p && is_delim(*p, delimiters)) {
      *p = '\0';
      ++p;
    }
    if (!*p) // you reach to the end
      break; // end

    // Start of token
    // tok points to the first charactoer of the token, icreament P until we hit
    // a delimiter or end of buffer
    char *tok = p;
    while (*p && !is_delim(*p, delimiters)) {
      ++p;
    }
    if (*p) { // we stopped at a delimiter, terminate token
      *p = '\0';
      ++p;
    }

    // Register token
    (void)token_id(tok);
    if (prev) {
      append_to_succs(prev, tok);
    }
    prev = tok;
  }
}

// Returns last character of a string
static char last_char(char *str) {
  size_t len = strlen(str);
  return (len == 0) ? '\0' : str[len - 1];
}

/// Returns whether the token ends with '!', '?' or '.'.if yes return 1
static bool token_ends_a_sentence(char *token) {
  char c = last_char(token);
  return (c == '!' || c == '?' || c == '.');
}

/// Returns a random token id that starts with a capital letter.

static size_t random_token_id_that_starts_a_sentence(void) {

  // Try up to 2 * tokens_size attempts
  for (size_t tries = 0; tries < tokens_size * 2; ++tries) {
    size_t i =
        (size_t)(rand() % (int)tokens_size); // It forces the random number to
                                             // stay within a valid range:0 to
                                             // tokens_size - 1
    char *t = tokens[i];
    if (t && t[0] != '\0' && isupper((unsigned char)t[0])) {
      return i;
    }
  }
  // return (size_t)(rand() % (int)tokens_size);
}

/// Generates a random sentence into `sentence` (size `sentence_size`).
static char *generate_sentence(char *sentence, size_t sentence_size) {
  // if (sentence_size == 0)
  //  return sentence;

  size_t current_token_id = random_token_id_that_starts_a_sentence();
  char *token = tokens[current_token_id];

  sentence[0] = '\0';
  if (token) {
    strncat(sentence, token, sentence_size - 1);
    sentence[sentence_size - 1] = '\0';
  }
  if (token && token_ends_a_sentence(token))
    return sentence;

  // Keep appending successors while they fit
  for (;;) {
    size_t succ_count = succs_sizes[current_token_id];
    if (succ_count == 0)
      break; // dead end

    char *succ = succs[current_token_id][(size_t)(rand() % (int)succ_count)];
    if (!succ)
      break;

    size_t cur_len = strlen(sentence);
    size_t need = (cur_len ? 1 : 0) + strlen(succ); // space + word
    size_t sentence_len_next = cur_len + need;
    if (sentence_len_next >= sentence_size)
      break; // won't fit

    if (cur_len > 0)
      strncat(sentence, " ", sentence_size - cur_len - 1);
    strncat(sentence, succ, sentence_size - strlen(sentence) - 1);
    sentence[sentence_size - 1] = '\0';

    token = succ;
    current_token_id = token_id(token);
    if (token_ends_a_sentence(token))
      break;
  }

  return sentence;
}

int main(int argc, char **argv) {

  replace_non_printable_chars_with_space();

  // Tokens are delimited by whitespace; punctuation stays attached to tokens
  char *delimiters = " \n\r";
  tokenize_and_fill_succs(delimiters, book);

  char sentence[1000];
  srand((unsigned)time(NULL)); // new run, new randomness

  // Generate sentences until we find a question sentence.
  do {
    generate_sentence(sentence, sizeof sentence);
  } while (last_char(sentence) != '?');
  puts(sentence);
  puts("");

  // Generate sentences until we find an exclamation sentence.
  do {
    generate_sentence(sentence, sizeof sentence);
  } while (last_char(sentence) != '!');
  puts(sentence);

  return 0;
}
