#ifndef TRIE_H
#define TRIE_H

#define TRIE_COMMAND  0 // To use the command trie.
#define TRIE_BUILTIN  1 // To use the built-in trie.
#define TRIE_PATH     2 // To use the path trie.

void build_command_trie(void);        // Builds the built-in and system command keyword trie.
void build_builtin_trie(void);        // Builds the built-in command keyword trie.
void build_path_trie(char *curr_dir); // Builds the path trie from the given directory.

void free_command_trie(void); // Frees the built-in and system command keyword trie.
void free_builtin_trie(void); // Frees the built-in command keyword trie.
void free_path_trie(void);    // Frees the path trie.

void add_word(int trie_type, char *word);   // Adds a valid word into the trie.
void clear_predictions(void);               // Clears the predictions array.
char *get_prediction(void);                 // Get the next available prediction, if any.
int has_predictions(void);                  // Checks if there are predictions available.
void predict(int trie_type, char *prefix);  // Predicts valid word(s) based on the given prefix.

#endif
