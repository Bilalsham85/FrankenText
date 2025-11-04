# FrankenText
 This progran breaks the book into words, learns which words follow which, and then produces text that mimics the writing style of the original novel.
 by following steps:
Reads the entire Frankenstein text file (pg84.txt)

Splits the book into tokens (words)

Tracks which words follow each other (Markov chain)

Randomly generates new sentences based on the learned transitions

Ensures sentences start with a capitalized word and stop at ., !, or ?

###### How It Works

Load Text
Loads the entire book into memory as one text buffer.

"Tokenize"
Splits text into tokens (words) by replacing whitespace with '\0', and stores pointers to each word — no copying, very memory-efficient.

"Build Table"
For each word, stores a list of all words that can come after it.

"Generate Sentences"

Pick a random word that starts with a capital letter

Randomly follow successor words

Stop when a token ends with ., !, or ?

"Output"

One randomly-generated question

One randomly-generated exclamation