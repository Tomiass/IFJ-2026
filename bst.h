#ifndef BST_H
#define BST_H

typedef struct bst BST;

/**
 * Creates and initializes an empty AVL tree.
 *
 * @return Pointer to the allocated tree.
 */
BST *bst_init(void);
/**
 * Searches for a value inside of a BST.
 *
 * @param bst Tree to search.
 * @param key Key to search for.
 * @return Stored value, or NULL if not found.
 */
void *bst_search(BST *bst, char *key);

/**
 * Inserts a new value or updates an existing value in the BST.
 *
 * @param bst Tree to insert into.
 * @param key Key to insert or update(for symtable its name of Symbol ).
 * @param value Value to insert or update(for symtable its pointer to Symbol strucutre).
 */
void bst_insert(BST *bst, char *key, void *value);

/**
 * Destroys the BST and all roots.
 *
 * @param bst Tree to destroy.
 */
void bst_destroy(BST *bst);

#endif