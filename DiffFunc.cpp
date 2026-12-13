#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include "Differentiator.h"
#include "DSL.h"

bool FindVar (const Node* node, var_t var);


bool FindVar (const Node* node, var_t var)
{
    if (node == NULL)
        return false;

    if (node->type == VAR)
        return node->val.var == var;

    bool found = FindVar(node->left, var);

    if (found == false)
        found = FindVar(node->right, var);

    return found;
}

Node* DiffConst(Node* diff)
{
    assert (diff != NULL);
    assert(diff->type == DIFF);

    Node* child = diff->left;

    assert(child != NULL);
    assert(child->type == CONST);

    DeleteTree(diff);

    return _CONST(0);
}

Node* DiffVar(Node* diff, var_t var)
{
    Node* child = diff->left;

    double res_val = (child->val.var == var)? 1 : 0;

    DeleteTree(diff);

    return _CONST(res_val);
}

Node* DiffAddOrSub(Node* diff)
{
    Node* child = diff->left;

    child->left = _DIFF(child->left);
    child->right = _DIFF(child->right);

    diff->left = NULL;

    free(diff);

    return child;
}

Node* DiffMul(Node* diff)
{
    Node* child = diff->left;

    Node* left = child->left;
    Node* right = child->right;

    child->left = NULL;
    child->right = NULL;
    free(diff);
    free(child);

    return  _ADD(_MUL(_DIFF(left), _C(right)),
                    _MUL(_C(left), _DIFF(right)));
}

Node* DiffDiv(Node* diff)
{
    Node* child = diff->left;

    Node* left = child->left;
    Node* right = child->right;

    child->left = NULL;
    child->right = NULL;
    free(diff);
    free(child);

    return _DIV(_SUB(
                    _MUL(_DIFF(left), _C(right)),
                    _MUL(_C(left), _DIFF(right))),
                _POW(_C(right), _CONST(2)));
}

Node* DiffPow(Node* diff, var_t var)
{
    Node* child = diff->left;

    Node* left = child->left;
    Node* right = child->right;

    child->left = NULL;
    child->right = NULL;
    free(diff);
    free(child);

    if (FindVar(left, var) && FindVar(right, var))
    {
        return _MUL(
            _POW(_C(left),_C(right)),
            _ADD(
                _MUL(_DIFF(right), _LN(_C(left))),
                _DIV(_MUL(_C(right),_DIFF(left)),_C(left)))
        );
    }
    else if(FindVar(left, var) && !FindVar(right, var))
    {
        Node* res = _MUL(
            _MUL(
                 _C(right),
                _POW(_C(left),_SUB(_C(right),_CONST(1)))
                ),
             _DIFF(left)
        );
        DeleteTree(right);
        return res;
    }
    else if (!FindVar(left, var) && FindVar(right, var))
    {
        Node* res = _MUL(
            _MUL(_POW(_C(left), _C(right)), _LN(_C(left))),
            _DIFF(right)
        );
        DeleteTree(left);
        return res;
    }
    else
    {
        DeleteTree(left);
        DeleteTree(right);
        return _CONST(0);
    }
}

Node* DiffLn(Node* diff)
{
    Node* child = diff->left;

    Node* left = child->left;

    child->left = NULL;
    free(diff);
    free(child);

    return _DIV(_DIFF(left), _C(left));
}

Node* DiffSin(Node* diff)
{
    Node* child = diff->left;

    Node* left = child->left;

    child->left = NULL;
    free(diff);
    free(child);

    return _MUL(_COS(_C(left)), _DIFF(left));
}

Node* DiffCos(Node* diff)
{
    Node* child = diff->left;

    Node* left = child->left;

    child->left = NULL;
    free(diff);
    free(child);

    return _MUL(_MUL(_CONST(-1),_SIN(_C(left))), _DIFF(left));
}

