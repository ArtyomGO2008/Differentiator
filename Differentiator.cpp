#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>
#include <errno.h>
#include "Differentiator.h"
#include "DSL.h"
#include "Parser.h"
#include "stack.h"



//TODO write in dot to define, DSL для вот таких выражений node->left->val.op

#define WRITE_NODE(x)   fprintf(dot_file, "\t\"%p\" [label=\"{%p|%p|" x "|{%p|%p}}\"; fillcolor = \"#7cccd5\"]\n",\
                                (void*)node, (void*)node->parent, (void*)node, (void*)node->left, (void*)node->right);\
                                break;

Node* NewNode(NodeType type, Value val, Node* left, Node* right)
{
    Node* node = (Node*)calloc(1, sizeof(Node));

    node->type  = type;
    node->val   = val;

    node->left  = left;
    node->right = right;

    return node;
}

Node* Num(double number)
{
    Value val = {};
    val.number = number;

    return NewNode(CONST, val, NULL, NULL);
}

Node* Op(operation_t op, Node* left, Node* right)
{
    Value val = {};
    val.op = op;

    return NewNode(OP, val, left, right);
}

Node* Var(var_t id)
{
    Value val = {};
    val.var = id;

    return NewNode(VAR, val, NULL, NULL);
}

Node* MakeDiff(Node* child)
{
    Value val = {};
    return NewNode(DIFF, val, child, NULL);
}

double log_base(double base, double x)
{
    return log(x) / log(base);
}



void TreeDump (Node* root, const char* dot_file_name, const char* png_file_name)
{
    FILE* dot_file = fopen(dot_file_name, "w");
    fprintf(dot_file, "digraph Tree {\n");

    fprintf(dot_file, "\trankdir=TB\n");
    fprintf(dot_file, "\tnode [shape = Mrecord, style = \"filled\", fillcolor = \"#7cccd5\"]\n");

    WriteNodeInDot(dot_file, root);

    fprintf(dot_file,"}\n");

    fclose(dot_file);

    char system_arg[256] = "";
    snprintf(system_arg, 256, "dot %s -Tpng -o %s", dot_file_name, png_file_name);
    system(system_arg);
}

void WriteNodeInDot (FILE* dot_file, const Node* node)
{
    if (node == NULL)
        return;

    switch (node->type)
    {
        case CONST:
            fprintf(dot_file, "\t\"%p\" [label=\"{%p|%p|%lg|{%p|%p}}\"; fillcolor = \"#7cccd5\"]\n",
            (void*)node, (void*)node->parent, (void*)node, node->val.number, (void*)node->left, (void*)node->right);
            break;
        case VAR:   switch (node->val.var)
                    {
                        case x: WRITE_NODE("x")
                        case y: WRITE_NODE("y")
                    }
                    break;

        case DIFF:
            fprintf(dot_file, "\t\"%p\" [label=\"{%p|%p|DIFF|{%p|%p}}\"; fillcolor = \"#f78e6b\"]\n",
            (void*)node, (void*)node->parent, (void*)node, (void*)node->left, (void*)node->right);
            break;

        case OP:    switch (node->val.op)
                    {
                        case ADD: WRITE_NODE("+")
                        case SUB: WRITE_NODE("-")
                        case MUL: WRITE_NODE("*")
                        case DIV: WRITE_NODE("/")
                        case POW: WRITE_NODE("pow")
                        case LN:  WRITE_NODE("ln")
                        case LOG: WRITE_NODE("log")
                        case SIN: WRITE_NODE("sin")
                        case COS: WRITE_NODE("cos")
                        case TG:  WRITE_NODE("tg")
                    }
                    break;
    }

    if (node->left != NULL)
        fprintf(dot_file, "\t\"%p\" -> \"%p\"\n", (void*)node, (void*)node->left);

    if (node->right != NULL)
        fprintf(dot_file, "\t\"%p\" -> \"%p\"\n", (void*)node, (void*)node->right);

    WriteNodeInDot(dot_file, node->left);
    WriteNodeInDot(dot_file, node->right);
}


double Calc (const Node* node, const double* vars)
{
    switch (node->type)
    {
        case CONST:
            return node->val.number;

        case VAR:
            return vars[node->val.var - 'x'];

        case OP:
            switch (node->val.op)
            {
                case ADD:
                    return Calc(node->left, vars) + Calc(node->right, vars);

                case SUB:
                    return Calc(node->left, vars) - Calc(node->right, vars);

                case MUL:
                    return Calc(node->left, vars) * Calc(node->right, vars);

                case DIV:
                {
                    double right = Calc(node->right, vars);
                    if (right == 0)
                    {
                        fprintf(stderr, "[ERROR] Division by zero\n");
                        return NAN;
                    }
                    return Calc(node->left, vars) / right;
                }

                case POW:
                {
                    double left  = Calc(node->left,  vars);
                    double right = Calc(node->right, vars);

                    return pow(left, right);
                }

                case LN:
                {
                    return log(Calc(node->left, vars));
                }

                case LOG:
                {
                    double left  = Calc(node->left,  vars);
                    double right = Calc(node->right, vars);

                    if (left <= 0 || left == 1)
                    {
                        fprintf(stderr, "[ERROR] Invalid base of log\n");
                        return NAN;
                    }

                    if (right <= 0)
                    {
                        fprintf(stderr, "[ERROR] Invalid arg of log\n");
                        return NAN;
                    }

                    return log_base(left, right);
                }

                case SIN:
                    return sin(Calc(node->left, vars));

                case COS:
                    return cos(Calc(node->left, vars));

                case TG:
                {
                    double left = Calc(node->left, vars);

                    if (cos(left) < 1e-6)
                    {
                        fprintf(stderr, "[ERROR] Invalid argument of tg\n");
                        return NAN;
                    }

                    return tan(left);
                }
            }
    }
}


/*Node* ReadNode (char** curr_pos)
{
    int offset = 0;
    sscanf(*curr_pos, " %n", &offset);

    *curr_pos += offset;

    printf("[ENTER] curr_pos = %s", *curr_pos);

    if (**curr_pos == '(')
    {
        (*curr_pos)++;

        char arg[256] = "";

        if (sscanf(*curr_pos, " %255[^() \t\r\n]%n", arg, &offset) != 1)
        {
            fprintf(stderr, "[ERROR] Invalid argument: %s\n", arg);
            return NULL;
        }

        *curr_pos += offset;

        printf("[ARG] arg = \"%s\", offset = %d\n", arg, offset);

        Node* res = NULL;

        if (strcmp(arg, "+") == 0)
        {
            Node* left  = ReadNode(curr_pos);
            Node* right = ReadNode(curr_pos);
            res = Op(ADD, left, right);
        }

        else if (strcmp(arg, "-") == 0)
        {
            Node* left  = ReadNode(curr_pos);
            Node* right = ReadNode(curr_pos);
            res = Op(SUB, left, right);
        }

        else if (strcmp(arg, "*") == 0)
        {
            Node* left  = ReadNode(curr_pos);
            Node* right = ReadNode(curr_pos);
            res = Op(MUL, left, right);
        }

        else if (strcmp(arg, "/") == 0)
        {
            Node* left  = ReadNode(curr_pos);
            Node* right = ReadNode(curr_pos);
            res = Op(DIV, left, right);
        }

        else if (strcmp(arg, "pow") == 0)
        {
            Node* left  = ReadNode(curr_pos);
            Node* right = ReadNode(curr_pos);
            res = Op(POW, left, right);
        }

        else if (strcmp(arg, "ln") == 0)
            res = Op(LN, ReadNode(curr_pos), NULL);

        else if (strcmp(arg, "log") == 0)
        {
            Node* left  = ReadNode(curr_pos);
            Node* right = ReadNode(curr_pos);
            res = Op(LOG, left, right);
        }

        else if (strcmp(arg, "sin") == 0)
            res = Op(SIN, ReadNode(curr_pos), NULL);

        else if (strcmp(arg, "cos") == 0)
            res = Op(COS, ReadNode(curr_pos), NULL);

        else if (strcmp(arg, "tg") == 0)
            res = Op(TG, ReadNode(curr_pos), NULL);

        else if (strcmp(arg, "x") == 0)
            res = Var(x);

        else if (strcmp(arg, "y") == 0)
            res = Var(y);

        else if (strcmp(arg, "z") == 0)
            res = Var(z);

        else
        {
            double val = 0;
            int end = 0;
            if (sscanf(arg, "%lf%n", &val, &end) != 1 || arg[end] != '\0')
            {
                fprintf(stderr, "Invalid argument: %s\n", arg);
                return NULL;
            }
            res = Num(val);
        }

        sscanf(*curr_pos, " %n", &offset);
        (*curr_pos) += offset;

        if (**curr_pos == ')')
        {
            (*curr_pos)++;
            printf("[RETURN] arg = %s, node = %p\n", arg, (void*) res);
            return res;
        }
    }

    return NULL;
}

void GetBinaryOp(char* arg, operation_t* op)
{
    if (strcmp() == 0);
}

Node* ReadExpression (const char* file_name)
{
    FILE* tree_data = fopen(file_name, "r");
    size_t tree_data_size = GetFileSize(file_name);
    char* tree_data_str = (char*)calloc(tree_data_size + 1, sizeof(char));
    fread(tree_data_str, sizeof(char), tree_data_size, tree_data);
    fclose(tree_data);

    char* curr_pos = tree_data_str;

    Node* root = ReadNode (&curr_pos);

    free(tree_data_str);

    return root;
}

size_t GetFileSize (const char* file_name)
{
    struct stat st = {};
    stat(file_name, &st);
    return (size_t)st.st_size;
}*/

Node* Copy(const Node* node)
{
    if (node == NULL)
        return NULL;

    return NewNode(node->type, node->val, Copy(node->left), Copy(node->right));
}

void DeleteTree(Node* node)
{
    if (node == NULL)
        return;

    DeleteTree(node->left);
    DeleteTree(node->right);

    free(node);
}

/*Node* Diff(const Node* node, var_t var)
{
    switch (node->type)
    {
        case CONST: return _CONST(0);
        case VAR  : return _CONST(node->val.var == var);
        case OP:
            switch (node->val.op)
            {
                case ADD: return _ADD(_DL,_DR);
                case SUB: return _SUB(_DL,_DR);
                case MUL: return _ADD(_MUL(_DL,_CR),_MUL(_CL,_DR));
                case DIV: return _DIV(_SUB(_MUL(_DL,_CR),_MUL(_CL,_DR)), _MUL(_CR,_CR));
                case LN:  return _DIV(_DL, _CL);
                case SIN: return _MUL(_COS(_CL), _DL);
                case COS: return _MUL(_MUL(_CONST(-1), _SIN(_CL)), _DL);
                case TG:  return _DIV(_DL, _MUL(_COS(_CL), _COS(_CL)));
                case POW: return DiffPow(node, var);
            }
    }
}

Node* DiffPow(const Node* node, var_t var)
{
    if (FindVar(node->left, var) && FindVar(node->right, var))
    {
        return _MUL(
            _POW(_CL,_CR),
            _ADD(
                _MUL(_DR, _LN(_CL)),
                _DIV(_MUL(_CR,_DL),_CL)
            )
        );
    }
    else if(FindVar(node->left, var) && !FindVar(node->right, var))
    {
        return _MUL(
            _MUL(
                _CR,
                _POW(_CL,_SUB(_CR,_CONST(1)))
            ),
            _DL
        );
    }
    else if (!FindVar(node->left, var) && FindVar(node->right, var))
    {
        return _MUL(
            _MUL(_POW(_CL,_CR), _LN(_CL)),
            _DR
        );
    }
    else
    {
        return _CONST(0);
    }
}*/

void FindDiffNodes(Node* node, stack_t* stk)
{
    if (node == NULL)
        return;

    if (node->type == DIFF)
        StackPush(stk, node);

    FindDiffNodes(node->left,  stk);
    FindDiffNodes(node->right, stk);
}

void DiffAndReplace(Node** root, Node* diff, var_t var)
{
    Node* child = diff->left;

    Node* parent = diff->parent;
    Node* replacement = NULL;

    bool is_left = parent && parent->left == diff;
    bool is_right = parent && parent->right == diff;

    switch (child->type)
    {
        case CONST:
            replacement =  DiffConst(diff);
            break;

        case VAR:
            replacement =  DiffVar(diff, var);
            break;

        case REPLACE:
            replacement = _DIFF(child->left);

        case OP:
            switch (child->val.op)
            {
                case ADD:
                case SUB:
                    replacement = DiffAddOrSub(diff);
                    break;
                case MUL:
                    replacement = DiffMul(diff);
                    break;
                case DIV:
                    replacement = DiffDiv(diff);
                    break;
                case POW:
                    replacement = DiffPow(diff, var);
                    break;
                case LN:
                    replacement = DiffLn(diff);
                    break;
                case SIN:
                    replacement = DiffSin(diff);
                    break;
                case COS:
                    replacement = DiffCos(diff);
                    break;
            }
            break;
    }

    replacement->parent = parent;

    if (parent == NULL)
        *root = replacement;
    else if (is_left)
        parent->left = replacement;
    else if (is_right)
        parent->right = replacement;
}

Node* DiffBySteps(Node* expression_root, var_t var, const char* tex_file_name)
{
    int step = 1;

    FILE* tex_file = fopen(tex_file_name, (step == 1)? "w" : "a");

    if (tex_file == NULL)
    {
        fprintf(stderr, "Error opening file %s: %s", tex_file_name, strerror(errno));
        return NULL;
    }

    fprintf(tex_file, "\\[f(x) = ");
    WriteNode(expression_root, tex_file);
    fprintf(tex_file, "\\]\n");

    stack_t stk = {};
    STACK_INIT(stk, 5);

    Node* root = MakeDiff(Copy(expression_root));

    SetParents(root, NULL);
    FindDiffNodes(root, &stk);

    while (stk.size != 0)
    {
        while(stk.size != 0)
        {
            Node* diff = NULL;
            StackPop(&stk, &diff);
            DiffAndReplace(&root, diff, var);
            SetParents(root, NULL);
        }

        root = Simplify(root);
        SetParents(root, NULL);
        WriteTex(root, tex_file);

        char step_dump_dot[64] = "";
        char step_dump_png[64] = "";
        sprintf(step_dump_dot, "step%03d.dot", step);
        sprintf(step_dump_png, "step%03d.png", step);
        TreeDump(root, step_dump_dot, step_dump_png);
        step++;

        FindDiffNodes(root, &stk);
    }

    StackDestroy(&stk);
    return root;
}

Node* Simplify (Node* node)
{
    if (node == NULL)
        return NULL;

    if (node->type != OP)
        return node;

    node->left  = Simplify(node->left);

    node->right = Simplify(node->right);

    if (node->left != NULL &&
        node->right != NULL &&
        node->left->type == CONST &&
        node->right->type == CONST)
    {
        double value = Calc(node, NULL);
        Node* new_node = _CONST(value);
        DeleteTree(node);
        return new_node;
    }

    return SimplifyTrivials(node);
}

Node* SimplifyTrivials (Node* node)
{
    if (node->val.op == ADD && node->right->type == CONST && IsZero(node->right->val.number)) // x + 0
    {
        Node* res = node->left;
        free(node->right);
        free(node);
        return res;
    }

    else if (node->val.op == ADD && node->left->type == CONST && IsZero(node->left->val.number)) // 0 + x
    {
        Node* res = node->right;
        free(node->left);
        free(node);
        return res;
    }

    else if (node->val.op == SUB && node->right->type == CONST && IsZero(node->right->val.number)) // x - 0
    {
        Node* res = node->left;
        free(node->right);
        free(node);
        return res;
    }

    else if (node->val.op == SUB && node->left->type == CONST && IsZero(node->left->val.number)) // 0 - x
    {
        Node* res = _MUL(_CONST(-1), node->right);
        free(node->left);
        free(node);
        return res;
    }

    else if (node->val.op == MUL && node->right->type == CONST && IsOne(node->right->val.number)) // x * 1
    {
        Node* res = node->left;
        free(node->right);
        free(node);
        return res;
    }

    else if (node->val.op == MUL && node->left->type == CONST && IsOne(node->left->val.number)) // 1 * x
    {
        Node* res = node->right;
        free(node->left);
        free(node);
        return res;
    }

    else if (node->val.op == MUL && node->right->type == CONST && IsZero(node->right->val.number)) // x * 0
    {
       DeleteTree(node);
       return _CONST(0);
    }

    else if (node->val.op == MUL && node->left->type == CONST && IsZero(node->left->val.number)) // 0 * x
    {
       DeleteTree(node);
       return _CONST(0);
    }

    else if (node->val.op == DIV && node->left->type == VAR && node->right->type == VAR && node->left->val.var == node->right->val.var) // x/x
    {
        DeleteTree(node);
        return _CONST(1);
    }

    else if (node->val.op == POW && node->right->type == CONST && IsZero(node->right->val.number)) // x ** 0
    {
       DeleteTree(node);
       return _CONST(1);
    }

    else if (node->val.op == POW && node->right->type == CONST && IsOne(node->right->val.number)) // x ** 1
    {
       Node* res = node->left;
       free(node->right);
       free(node);
       return res;
    }

    else if (node->val.op == POW && node->left->type == CONST && IsOne(node->left->val.number)) // 1 ** x
    {
       DeleteTree(node);
       return _CONST(1);
    }

    else
        return node;
}

bool IsZero(double val)
{
    return fabs(val) < 1e-9;
}

bool IsOne (double val)
{
    return fabs(val - 1.0) < 1e-9;
}

void SetParents(Node* node, Node* parent)
{
    if (node == NULL)
        return;

    node->parent = parent;
    SetParents(node->left,  node);
    SetParents(node->right, node);
}

int main()
{

    //Node* root = ReadExpression("Data_test.txt");

    Node* root = GetG("sin(15*x^3+9)+(cos(15*x-7*y))^3$");

    //TreeDump(root, "")

    TreeDump(root, "Expression_tree.dot", "Expression_tree.png");

    double vars[3] = {2,4};

    double result = Calc(root, vars);
    printf("res = %lg\n", result);

    Node* res = DiffBySteps(root, x, "Result.tex");

    TreeDump(res, "Derivative.dot", "Derivative.png");
}

