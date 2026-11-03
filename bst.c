#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include "bst.h"

//AVL tree node structure
//symtable.c needs to have pointer to the bst, do init first
//Michal Kovář


struct node
{
    char *key;
    void *value;//pointer to the value/symbol
    struct node *left;
    struct node *right;
    short height;
};
    
struct bst
{
    struct node *root;
};

//function declarations
static void rebalance(struct node **root);//rebalances root node
static void height_update(struct node *root);// updates height of root node
static void rotate_left(struct node **root);//roteates root node to the left
static void rotate_right(struct node **root);//roteates root node to the right
static void insert(struct node **root, char *key, void *value);//inserts new node into the tree
static void delete_roots(struct node *root);//deletes all nodes in the tree
static void *search(struct node *root, char *key);//searches for a value inside avl tree
static struct node *node_create(char *key, void *value);//creates new node with key and value

//implemmentation
int main(void)
{
    return 0;
}
static void *search(struct node *root, char *key)
{
    if(root == NULL)
    {
        return NULL;
    }

    int cmp;
    cmp = strcmp(key, root->key);
    if(cmp == 0)//found
    {
        return root->value;
    }
    else if(cmp < 0)//search left
    {
        return search(root->left, key);
    }
    else//search right
    {
        return search(root->right, key);
    }
}
void  *bst_search(struct bst *bst, char *key)
{
    if(bst == NULL || bst->root == NULL)
    {
        return NULL;
    }
    return search(bst->root, key);
}
static struct node *node_create(char *key, void *value)
{
    struct node *new_node = malloc(sizeof(struct node));
    if(new_node == NULL)
    {
        exit(99);
    }
    new_node->key = malloc(strlen(key) + 1);
    if(new_node->key == NULL)
    {
        exit(99);
    }
    strcpy(new_node->key, key);
    new_node->value = value;
    new_node->left = NULL;
    new_node->right = NULL;
    new_node->height = 0;
    return new_node;
}
static short get_height(struct node *root)
{
    if (root == NULL)
    {
        return -1;
    }

    return root->height;
}
static void height_update(struct node *root)
{
    if(root == NULL)
    {
        return;
    }
    int height = 0;
    if(root->left != NULL)
    {
        height = root->left->height+1;
    }
    if(root->right != NULL)
    {
        if(root->right->height+1 > height)
        {
            height = root->right->height+1;
        }
    }
        root->height = height;
}
static void rotate_left(struct node **root)
{
    struct node *new_root = (*root)->right;
    (*root)->right = new_root->left;
    new_root->left = *root;
    *root = new_root;

    height_update((*root)->left);
    height_update(*root);

}
static void rotate_right(struct node **root)
{
    struct node *new_root = (*root)->left;
    (*root)->left = new_root->right;
    new_root->right = *root;
    *root = new_root;

    height_update((*root)->right);
    height_update(*root);

}
static void rebalance(struct node **root)
{
    if((*root) == NULL)
    {
        return;
    }
    int balance = get_height((*root)->left) - get_height((*root)->right);

    if(balance > 1)//LL or LR
    {
        struct node *left_child = (*root)->left;
        
        if(get_height(left_child->left) >= get_height(left_child->right))//LL
        {
            rotate_right(root);
        }
        else//LR
        {
            rotate_left(&((*root)->left));
            rotate_right(root);
        }
    }
    else if(balance < -1)//RR or RL
    {
        struct node *right_child = (*root)->right;
        if(get_height(right_child->right) >= get_height(right_child->left))//RR
        {
            rotate_left(root);
        }
        else//RL
        {
            rotate_right(&((*root)->right));
            rotate_left(root);
        }

    }

}
static void insert(struct node **root, char *key, void *value)
{
    int cmp =strcmp(key, (*root)->key);
    if(cmp == 0)
    {
        (*root)->value = value;//change later depending on symtable imple
        return;
    }
    else if(cmp > 0)//insert right
    {
        if((*root)->right != NULL)//if not null, go deeper
        {
            insert(&((*root)->right), key, value);
        }                
        else
        {
            struct node *new_node = node_create(key, value);
            (*root)->right = new_node;
        }    
    }
    else//insert left
    {
        if((*root)->left != NULL)//if not null, go deeper
        {
            insert(&((*root)->left), key, value);
        }                
        else
        {
            struct node *new_node = node_create(key, value);
            (*root)->left = new_node;         
        }   
    }
    //update height and rebalance root 
    height_update(*root);
    rebalance(root); 
}
void bst_insert(struct bst *bst, char *key, void *value)
{
    if(bst == NULL)
    {
        return;
    }
    if(bst->root == NULL)
    {
        struct node *new_node = node_create(key, value);
        bst->root = new_node;
        return;
    }
    insert(&(bst->root), key, value);
    //rebalance(&(bst->root));
}
struct bst *bst_init(void)
{
    struct bst *new_bst = malloc(sizeof(struct bst));
    if(new_bst == NULL)
    {
        exit(99);
    }
    new_bst->root = NULL;
    return new_bst;
}
void delete_roots(struct node *root)
{
    if(root->left != NULL)
    {
        delete_roots(root->left);
    }
    if(root->right != NULL)
    {
        delete_roots(root->right);
    }
    free(root->key);
    free(root);
}
void bst_destroy(struct bst *bst)
{
    if(bst == NULL)
    {
        return;
    }
    if(bst->root != NULL)
    {
        delete_roots(bst->root);
    }
    free(bst);
}