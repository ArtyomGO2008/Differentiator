#pragma once

enum NodeType
{
    CONST,
    VAR,
    OP,
    DIFF,
    REPLACE,
};

enum operation_t
{
    ADD,
    SUB,
    MUL,
    DIV,
    POW,
    SIN,
    COS,
    TG,
    LN,
    LOG,
};

enum var_t
{
    x = 120,
    y = 121,
    z = 122
};

union Value
{
    double number;
    var_t var;
    operation_t op;
    int replace_id;
};

typedef struct Node
{
    NodeType type;
    Value val;

    Node* left;
    Node* right;

    Node* parent;
} Node;


#include "stack.h"

Node* DiffConst(Node* diff);
Node* DiffVar(Node* diff, var_t var);
Node* DiffAddOrSub(Node* diff);
Node* DiffMul(Node* diff);
Node* DiffDiv(Node* diff);
Node* DiffPow(Node* diff, var_t var);
Node* DiffLn(Node* diff);
Node* DiffSin(Node* diff);
Node* DiffCos(Node* diff);

Node* NewNode(NodeType type, Value val, Node* left, Node* right);
double log_base(double base, double x);
Node* MakeDiff(Node* child);
Node* Num(double number);
Node* Op(operation_t op, Node* left, Node* right);
Node* Var(var_t id);
void TreeDump (Node* root, const char* dot_file_name, const char* png_file_name);
void WriteNodeInDot (FILE* dot_file, const Node* node);
void WriteTex (const Node* root, FILE* tex_file);
void WriteNode(const Node* node, FILE* tex_file);
double Calc (const Node* node, const double* vars);
Node* ReadNode (char** curr_pos);
Node* ReadExpression (const char* file_name);
size_t GetFileSize (const char* file_name);
Node* Copy(const Node* node);
void DeleteTree(Node* node);
//Node* Diff(const Node* node, var_t var);
//bool FindVar (const Node* node, var_t var);
//Node* DiffPow(const Node* node, var_t var);
void FindDiffNodes(Node* expression_node, stack_t* stk);
void DiffAndReplace(Node** root, Node* diff, var_t var);
Node* DiffBySteps(Node* root, var_t var, const char* tex_file);

void SetParents(Node* node, Node* parent);
int GetPriority(const Node* node);
bool NeedBrackets(const Node* node, const Node* parent);

Node* Simplify (Node* node);
Node* SimplifyTrivials (Node* node);
bool IsZero(double val);
bool IsOne (double val);

/*size_t CountReplaces (const Node* node);
size_t InsertReplaces (Node** node, Node* parent, size_t limit, int* id);
Node* MakeReplace(Node* old_node, int id);
void WriteReplaceDefinitions (const Node* node, FILE* file);*/

const char* RandomPhrase();

