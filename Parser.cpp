#include <stdio.h>
#include <string.h>
#include "DSL.h"
#include "Differentiator.h"
#include "Parser.h"


const char* s = NULL;
int p = 0;

Node* GetG(const char* str)
{
    s = str;
    p = 0;
    Node* val = GetE();
    if (s[p] != '$')
        SyntaxError();
    p++;
    return val;
}

Node* GetP()
{
    if (s[p] == '(')
    {
        p++;
        Node* val = GetE();
        if (s[p] != ')')
            SyntaxError();
        p++;
        return val;
    }
    if ('x' <= s[p] && s[p] <= 'z')
        return GetV();
    if ('a' <= s[p] && s[p] <= 'w')
        return GetUnaryOp();
    if ('0' <= s[p] && s[p] <= '9')
        return GetN();
    SyntaxError();
}

Node* GetN()
{
    int val = 0;
    int old_p = p;

    while ('0' <= s[p] && s[p] <= '9')
    {
        val = val * 10 + s[p] - '0';
        p++;
    }

    if (p == old_p)
        SyntaxError();

    return _CONST(val);
}

Node* GetE()
{
    Node* val = GetT();
    while (s[p] == '+' || s[p] == '-')
    {
        int op = s[p];
        p++;
        Node* val2 = GetT();
        if (op == '+')
            val = _ADD(val, val2);
        else
            val = _SUB(val, val2);
    }

    return val;
}

Node* GetT()
{
    Node* val = GetPow();
    while (s[p] == '*' || s[p] == '/')
    {
        int op = s[p];
        p++;
        Node* val2 = GetPow();
        if (op == '*')
            val = _MUL(val, val2);
        else
            val = _DIV(val, val2);
    }

    return val;
}

Node* GetV()
{
    char var = 0;
    if ('x' <= s[p] && s[p] <= 'z')
    {
        char var = s[p];
        p++;
        return _VAR(var_t(var));
    }

    SyntaxError();
}

Node* GetPow()
{
    Node* val = GetP();
    if (s[p] == '^')
    {
        p++;
        Node* val2 = GetP();
        return _POW(val, val2);
    }

    return val;
}

Node* GetUnaryOp()
{
    char UnaryOp[4] = "";
    int i = 0;
    while ('a' <= s[p] && s[p] <= 'z')
    {
        UnaryOp[i] = s[p];
        p++;
        i++;
    }

    if (s[p] == '(')
    {
        p++;
        Node* val = GetE();
        if (s[p] != ')')
            SyntaxError();
        p++;

        if (strcmp(UnaryOp, "sin") == 0)
            return _SIN(val);
        if (strcmp(UnaryOp, "cos") == 0)
            return _COS(val);
        if (strcmp(UnaryOp, "tg") == 0)
            return _TG(val);
        if (strcmp(UnaryOp, "ln") == 0)
            return _LN(val);
    }

    SyntaxError();
}

void SyntaxError()
{
    fprintf(stderr, "Syntax error\n%s\n", s);
    for (int i = 0; i < p; i++)
        fprintf(stderr, " ");
    fprintf(stderr, "^~~~\n");
}

/*int main()
{
    Node* res = GetG("(12*6-12)*10+36$");

    TreeDump(res, "Parser_test1.dot");
    return 0;
}*/
