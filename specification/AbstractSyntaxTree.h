//
// Created by 10296 on 2022/12/12.
//

#ifndef PMAS_ABSTRACTSYNTAXTREE_H
#define PMAS_ABSTRACTSYNTAXTREE_H


#include <iostream>
#include <string>
#include <stack>
#include <ctime>

using namespace std;

enum NodeType {NEGATION, CONJUNCTION, DISJUNCTION, IMPLICATION, GLOBALLY, FINALLY, UNTIL, KNOWLEDGE, PROPOSITION, ROOT};

typedef struct ASTNode {
    NodeType nt;
    string nodeLiteral;//nodeLiteral和NodeType的区别是前者是具体字符，后者只是表示节点类型
    int precedence;//(根节点和)一元算子的优先级是2，二元算子的优先级是1
    ASTNode *parent;
    ASTNode *leftChild;
    ASTNode *rightChild;

    ASTNode();
    ASTNode(NodeType nt);

} ASTNode;

class AbstractSyntaxTree {
public:
    ASTNode *root;

public:
    AbstractSyntaxTree();
    ~AbstractSyntaxTree();

    void BuildTree(string formulaText, ASTNode *root);
    void PrintTree(ASTNode *root);
};

#endif //PMAS_ABSTRACTSYNTAXTREE_H
