#include <dirent.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "builtin.h"
#include "output.h"
#include "trie.h"

#define MAX_PREDICTIONS 5 // Maximum number of predictions returned by the trie data structure

typedef struct TrieNode TrieNode;

/* Basic trie implementation */

/**
 * Represents a node in a trie data structure.
 */
struct TrieNode
{
  TrieNode *children[256];  // Child node(s) of the current node
  char *word;               // The stored word, if it is valid
};

TrieNode *tries[3];                     // Stores the trie data structures used for auto-completion
char *predictions[MAX_PREDICTIONS + 1]; // Stores all possible predictions (if any)
int prediction_index = 0;               // Stores the index of the suggested prediction

/**
 * Creates a new `TrieNode`.
 *
 * @returns The new `TrieNode`.
 */
TrieNode *create_node(void)
{
  TrieNode *node = (TrieNode*) calloc(1, sizeof(TrieNode));
  for (int i = 0; i < 256; i++)
  {
    node->children[i] = NULL;
  }
  node->word = NULL;
  return node;
}

/**
 * Frees the entire trie from the given root node.
 *
 * @param root The root node of the trie.
 */
void free_node(TrieNode *root) {
  for (int i = 0; i < 256; i++)
  {
    if (root->children[i] != NULL)
    {
      free_node(root->children[i]);
    }
  }
  free(root);
}

/* Trie creation */

/**
 * Builds the built-in and system command keyword trie.
 */
void build_command_trie(void)
{
  tries[TRIE_COMMAND] = create_node();
  for (int i = 0; i < num_builtin_commands(); i++)
  {
    add_word(TRIE_COMMAND, builtin_commands[i]);
  }
  add_word(TRIE_COMMAND, "sys");
  add_word(TRIE_COMMAND, "dspawn");
  add_word(TRIE_COMMAND, "dcheck");
  add_word(TRIE_COMMAND, "backup");
}

/**
 * Builds the built-in command keyword trie.
 */
void build_builtin_trie(void)
{
  tries[TRIE_BUILTIN] = create_node();
  for (int i = 0; i < num_builtin_commands(); i++)
  {
    add_word(TRIE_BUILTIN, builtin_commands[i]);
  }
}

/**
 * Builds the path trie from the given directory.
 *
 * @param curr_dir The given directory to get filenames from.
 */
void build_path_trie(char *curr_dir)
{
  tries[TRIE_PATH] = create_node();

  // Obtain filenames from current directory
  struct dirent *de;
  DIR *dir = opendir(curr_dir);
  while (dir)
  {
    de = readdir(dir);
    if (!de)
    {
      break;
    }
    add_word(TRIE_PATH, de->d_name);
  }
  closedir(dir);
}

/* Trie removal */

/**
 * Frees the built-in and system command keyword trie.
 */
void free_command_trie(void)
{
  free_node(tries[TRIE_COMMAND]);
}

/**
 * Frees the built-in command keyword trie.
 */
void free_builtin_trie(void)
{
  free_node(tries[TRIE_BUILTIN]);
}

/**
 * Frees the path trie.
 */
void free_path_trie(void)
{
  if (tries[TRIE_PATH] != NULL)
  {
    free_node(tries[TRIE_PATH]);
  }
}

/* Trie operations */

/**
 * Adds a valid word into the trie.
 *
 * @param trie_type `TRIE_COMMAND`, `TRIE_BUILTIN`, or `TRIE_PATH`.
 * @param word The word to add into the trie.
 */
void add_word(int trie_type, char *word)
{
  if (trie_type != TRIE_COMMAND && trie_type != TRIE_BUILTIN && trie_type != TRIE_PATH)
  {
    print_error("Unrecognised trie: %d", trie_type);
    return;
  }

  TrieNode *curr = tries[trie_type];
  for (int i = 0; i < strlen(word); i++)
  {
    if (curr->children[(int) word[i]] == NULL)
    {
      curr->children[(int) word[i]] = create_node();
    }
    curr = curr->children[(int) word[i]];
  }
  curr->word = word;
}

/**
 * Clears the predictions array.
 */
void clear_predictions(void)
{
  prediction_index = 0;
  for (int i = 0; i <= MAX_PREDICTIONS; i++)
  {
    predictions[i] = NULL;
  }
}

/**
 * Get the next available prediction, if any.
 *
 * @returns The next prediction, if available.
 *          Returns `NULL` otherwise.
 */
char *get_prediction(void)
{
  char *result = predictions[prediction_index];
  if (result != NULL)
  {
    if (predictions[++prediction_index] == NULL)
    {
      // Reset index back to 0
      prediction_index = 0;
    }
  }
  return result;
}

/**
 * Checks if there are predictions available.
 *
 * @returns `1` if predictions are available, `0` otherwise.
 */
int has_predictions(void)
{
  return predictions[0] != NULL;
}

/**
 * Predicts valid word(s) based on the given prefix.
 *
 * @param trie_type `TRIE_COMMAND`, `TRIE_BUILTIN`, or `TRIE_PATH`.
 * @param prefix The prefix to predict valid words from.
 */
void predict(int trie_type, char *prefix)
{
  if (trie_type != TRIE_COMMAND && trie_type != TRIE_BUILTIN && trie_type != TRIE_PATH)
  {
    print_error("Unrecognised trie: %d", trie_type);
    return;
  }

  // Obtain current node
  TrieNode *curr = tries[trie_type];
  int num_predictions = 0;
  for (int i = 0; i < strlen(prefix); i++)
  {
    if (curr->children[(int) prefix[i]] == NULL)
    {
      return;
    }
    curr = curr->children[(int) prefix[i]];
  }

  TrieNode *nodes[MAX_PREDICTIONS + 1];
  nodes[0] = curr;
  for (int i = 1; i <= MAX_PREDICTIONS; i++)
  {
    nodes[i] = NULL;
  }

  // Breadth-first search on trie
  while (nodes[0] != NULL)
  {
    TrieNode *next_nodes[MAX_PREDICTIONS];
    for (int i = 0; i < MAX_PREDICTIONS; i++)
    {
      next_nodes[i] = NULL;
    }

    int found = 0;
    for (int i = 0; i < MAX_PREDICTIONS && nodes[i] != NULL; i++)
    {
      // Check if this node is a valid word
      if (nodes[i]->word != NULL)
      {
        predictions[num_predictions++] = nodes[i]->word;
        if (num_predictions == MAX_PREDICTIONS)
        {
          return;
        }
        continue;
      }

      // Else, find children nodes
      for (int j = 0; j < 256; j++)
      {
        if (nodes[i]->children[j] != NULL)
        {
          next_nodes[found++] = nodes[i]->children[j];
          if (found == MAX_PREDICTIONS)
          {
            break;
          }
        }
      }
      if (found == MAX_PREDICTIONS)
      {
        break;
      }
    }

    for (int i = 0; i < MAX_PREDICTIONS; i++)
    {
      nodes[i] = next_nodes[i];
    }
  }
}
