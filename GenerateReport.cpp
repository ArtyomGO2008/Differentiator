#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "Differentiator.h"

void WriteTex (const Node* root, FILE* tex_file)
{
    /*Node* copy_root = Copy(root);
    SetParents(copy_root, NULL);

    const size_t REPLACE_NODE_LIMIT = 25;
    int id = 1;
    InsertReplaces(&copy_root, NULL, REPLACE_NODE_LIMIT, &id);*/

    fprintf(tex_file, "%s\n", RandomPhrase());

    fprintf(tex_file, "\\[f'(x)_x = ");
    WriteNode(root, tex_file);
    fprintf(tex_file, "\\]\n");

    /*if (CountReplaces(copy_root) > 0)
    {
        fprintf(tex_file, "где\n");
        WriteReplaceDefinitions(copy_root, tex_file);
    }

    DeleteTree(copy_root);*/
}

void WriteNode(const Node* node, FILE* tex_file)
{
    if (node == NULL)
        return;

    bool brackets = NeedBrackets(node, node->parent);

    if (brackets)
        fprintf(tex_file, "\\left(");

    switch (node->type)
    {
        case CONST:
            fprintf(tex_file, "%lg", node->val.number);
            break;

        case VAR:
            fprintf(tex_file, "%c", node->val.var);
            break;

        case DIFF:
            fprintf(tex_file, "\\left(");
            WriteNode(node->left, tex_file);
            fprintf(tex_file, "\\right)'");
            break;

        case OP:
            switch (node->val.op)
            {
                case ADD:
                    WriteNode(node->left, tex_file);
                    fprintf(tex_file, "+");
                    WriteNode(node->right, tex_file);
                    break;

                case SUB:
                    WriteNode(node->left, tex_file);
                    fprintf(tex_file, "-");
                    WriteNode(node->right, tex_file);
                    break;

                case MUL:
                    WriteNode(node->left, tex_file);
                    fprintf(tex_file, " \\cdot ");
                    WriteNode(node->right, tex_file);
                    break;

                case DIV:
                    fprintf(tex_file, "\\frac{");
                    WriteNode(node->left, tex_file);
                    fprintf(tex_file, "}{");
                    WriteNode(node->right, tex_file);
                    fprintf(tex_file, "}");
                    break;

                case POW:
                    WriteNode(node->left, tex_file);
                    fprintf(tex_file, "^{");
                    WriteNode(node->right, tex_file);
                    fprintf(tex_file, "}");
                    break;

                case LN:
                    fprintf(tex_file, "\\ln(");
                    WriteNode(node->left, tex_file);
                    fprintf(tex_file, ")");
                    break;
                case LOG:
                    fprintf(tex_file, "\\log_{");
                    WriteNode(node->left, tex_file);
                    fprintf(tex_file, "}");
                    WriteNode(node->right, tex_file);
                    break;
                case SIN:
                    fprintf(tex_file, "\\sin(");
                    WriteNode(node->left, tex_file);
                    fprintf(tex_file, ")");
                    break;
                case COS:
                    fprintf(tex_file, "\\cos(");
                    WriteNode(node->left, tex_file);
                    fprintf(tex_file, ")");
                    break;
                case TG :
                    fprintf(tex_file, "\\tan(");
                    WriteNode(node->left, tex_file);
                    fprintf(tex_file, ")");
                    break;
            }
            break;

        default:
            fprintf(tex_file, "UNKNOWN");
            break;
    }

    if (brackets)
        fprintf(tex_file, "\\right)");
}

int GetPriority(const Node* node)
{
    if (node->type != OP)
        return 5;

    switch (node->val.op)
    {
        case ADD:
        case SUB:
            return 1;

        case MUL:
        case DIV:
            return 2;

        case POW:
            return 3;

        case SIN:
        case COS:
        case LN:
        case LOG:
        case TG:
            return 4;

        default:
            return 0;
    }
}

bool NeedBrackets(const Node* node, const Node* parent)
{
    if (node == NULL || parent == NULL || parent->type != OP)
        return false;

    if (node->type == VAR || node->type == DIFF)
        return false;

    if (node->type == CONST)
        return node->val.number < 0;

    if (parent->val.op == SIN || parent->val.op == COS || parent->val.op == LN || parent->val.op == DIV)
        return false;

    if (parent->val.op == POW)
        return node->type == OP;

    if (GetPriority(node) < GetPriority(parent))
        return true;

    // a - (b + c) и a - (b - c)
    if (parent->val.op == SUB && parent->right == node && (node->val.op == ADD || node->val.op == SUB))
        return true;

    return false;
}


const char* phrases[] =
{
    "Очевидно, что",
    "Нетрудно заметить, что",
    "В самом деле,",
    "После несложных преобразований получаем:",
    "Внимательный читатель уже догадался, что",
    "Оставим доказательство читателю в качестве упражнения:",
    "Применим совершенно тривиальное преобразование:",
    "Воспользуемся школьным курсом алгебры:",
    "После длительных и изнурительных вычислений получаем:",
    "Из очевидных соображений следует:",
    "После нехитрых арифметических вычислений получаем:",
    "Нетрудно заметить, что выражение равносильно следующему:"
};

const char* RandomPhrase()
{
    size_t count = sizeof(phrases)/sizeof(phrases[0]);

    return phrases[rand() % count];
}
