#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include <sys/resource.h>
#include <sys/time.h>

// Node of SLL
typedef struct node_t
{
    int ascii;
    struct node_t *next;
    struct trie_t *trie;
} node_t;

// Trie based on singly linked list
typedef struct trie_t
{
    char *value;
    node_t *sll;
} trie_t;

// Prototype
bool load(trie_t* root, char* path);
bool insert(trie_t* root, char* string);
bool find(trie_t* root, char* value);
node_t* find_node(node_t* sll, char symbol);
void hint(trie_t* trie);

double calculate(const struct rusage *b, const struct rusage *a);

int main(int argc, char *argv[])
{
    // Check args
    if (argc != 3)
    {
        printf("Usage: ./hint dictionary.txt word\n");
        return 1;
    }

    // Create root trie
    trie_t* root = malloc(sizeof(trie_t));

    struct rusage before, after;
    double time_load = 0.0, time_hint = 0.0;

    // Load dictionary to trie
    getrusage(RUSAGE_SELF, &before);
    load(root, argv[1]);
    getrusage(RUSAGE_SELF, &after);

    time_load = calculate(&before, &after);

    getrusage(RUSAGE_SELF, &before);
    // Input word from user
    char* input = argv[2];
    // Go to target trie node of input
    trie_t *traversal_trie = root;
    for (int i = 0, j = strlen(input); i < j; i++)
    {
        // Target node with ascii equal input[i]
        node_t* node = find_node(traversal_trie->sll, input[i]);
        // If not find, return 1
        if (node == NULL)
        {
            return 1;
        }
        // Go to next trie node
        traversal_trie = node->trie;
    }
    // Show hint of current trie node
    hint(traversal_trie);

    getrusage(RUSAGE_SELF, &after);
    time_hint = calculate(&before, &after);

    printf("\n");
    printf("Load time: %.5f\n", time_load);
    printf("Hint time: %.5f\n", time_hint);

    return 0;
}

// Insert word to trie
bool insert(trie_t* root, char* string)
{
    trie_t *traversal_trie = root;
    for (int i = 0, j = strlen(string); i < j; i++)
    {
        // Try to find node
        node_t* node = find_node(traversal_trie->sll, string[i]);
        // If node not founded, create it
        if (node == NULL)
        {
            // Create sll node
            node_t *n = malloc(sizeof(node_t));
            if (n == NULL)
            {
                printf("Malloc error.\n");
                return false;
            }

            n->ascii = (int)string[i];
            n->next = traversal_trie->sll;
            n->trie = malloc(sizeof(trie_t));
            if (n->trie == NULL)
            {
                printf("Malloc error.\n");
                return false;
            }

            // Remove sll pointer on created n
            traversal_trie->sll = n;
            // Go to next trie
            traversal_trie = n->trie;
        }
        else
        {
            traversal_trie = node->trie;
        }
    }

    // Copy string to trie value
    int string_length = (strlen(string) * sizeof(char)) + 1;
    traversal_trie->value = malloc(string_length);
    strcpy(traversal_trie->value, string);

    return true;
}

// Find word in trie
bool find(trie_t* root, char* string)
{
    // Iterate by sll of trie and after that, check target value
    trie_t *traversal_trie = root;
    for (int i = 0, j = strlen(string); i < j; i++)
    {
        node_t* node = find_node(traversal_trie->sll, string[i]);
        if (node == NULL)
        {
            return false;
        }
        traversal_trie = node->trie;
    }

    // If trie have not value, return false
    if (traversal_trie->value == NULL)
    {
        return false;
    }
    // If value in trie equal, return true
    else if (strcmp(traversal_trie->value, string) == 0)
    {
        return true;
    }

    // If not equal, return false
    return false;
}

// Find node in sll
node_t* find_node(node_t* sll, char symbol)
{
    // Iterate by sll
    node_t *traversal_sll = sll;
    while (traversal_sll != NULL)
    {
        // If we find sll node with ascii equal out symbol, return that node
        if (traversal_sll->ascii == (int)symbol)
        {
            return traversal_sll;
        }
        traversal_sll = traversal_sll->next;
    }
    return NULL;
}

// Load dictionary to trie
bool load(trie_t* root, char* path)
{
    FILE* dictionary = fopen(path, "r");

    // Buffer
    int current = 0; // Current char in buffer
    int capacity = 10; // Total capacity
    char *buffer = malloc(sizeof(capacity));
    
    // Read until the end of file
    char c; // Current char from dictionary
    while ((c = fgetc(dictionary)) != EOF)
    {
        // If current char >= capacity, grow capacity and buffer
        if (current >= capacity)
        {
            capacity *= 2;
            char *tmp = realloc(buffer, capacity);
            if (tmp == NULL)
            {
                printf("Malloc error\n");
                free(buffer);
                return false;
            }
            buffer = tmp;
        }

        // If its new line, clear buffer and insert word in trie
        if (c == '\n')
        {
            // End of word is '\n' symbol
            buffer[current] = '\0';
            // Insert word to trie
            insert(root, buffer);
            // Reset to default
            current = 0;
            capacity = 10;
            free(buffer);
            buffer = malloc(sizeof(capacity));
        }
        else
        {
            // Add char to word and increment current
            buffer[current] = c;
            current++;
        }
    }

    free(buffer);
    fclose(dictionary);
    
    return true;
}

// Hint all possible words from current trie node
void hint(trie_t* trie)
{
    // Base case
    if (trie == NULL)
    {
        return;
    }
    // If trie have value, printf it
    if (trie->value != NULL)
    {
        printf("%s\n", trie->value);
    }

    // Recursive iterate by trie in sll nodes
    node_t *traversal_node = trie->sll;
    while (traversal_node != NULL)
    {
        hint(traversal_node->trie);
        traversal_node = traversal_node->next;
    }
}

// Returns number of seconds between b and a
// Function source: https://cdn.cs50.net/2024/fall/psets/5/speller/speller.c
double calculate(const struct rusage *b, const struct rusage *a)
{
    if (b == NULL || a == NULL)
    {
        return 0.0;
    }
    else
    {
        return ((((a->ru_utime.tv_sec * 1000000 + a->ru_utime.tv_usec) -
                  (b->ru_utime.tv_sec * 1000000 + b->ru_utime.tv_usec)) +
                 ((a->ru_stime.tv_sec * 1000000 + a->ru_stime.tv_usec) -
                  (b->ru_stime.tv_sec * 1000000 + b->ru_stime.tv_usec)))
                / 1000000.0);
    }
}