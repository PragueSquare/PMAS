//
// Created by 10296 on 2023/4/2.
//

#include "AbstractSyntaxTree.h"

ASTNode::ASTNode() {
    parent = leftChild = rightChild = nullptr;
}

ASTNode::ASTNode(NodeType nt) {
    this -> nt = nt;
    parent = leftChild = rightChild = nullptr;
}

AbstractSyntaxTree::AbstractSyntaxTree() {

}

AbstractSyntaxTree::~AbstractSyntaxTree() {

}

/*!(GF(M(p1)=1)->G((M(p2)=1)->F(M(p3)=0)))*/
void AbstractSyntaxTree::BuildTree(string formulaText, ASTNode *root) {
    int formulaLength = formulaText.length();
    /*Lexical Parser*/
    string words[formulaLength];//存储所有算子，命题和括号
    int wordId = 0;
    int parenthesisCount = 0;//为了计算括号对数
    for (int i = 0; i < formulaLength; ++i) {
        if (formulaText[i] == '!' || formulaText[i] == 'G' || formulaText[i] == 'F' || formulaText[i] == 'U') {//占一个字符的算子
            words[wordId++].push_back(formulaText[i]);
        } else if (formulaText[i] == '(') {//左括号。注意设定原子命题是一定要带括号的，原子命题中的左括号右边第一个字符一定是'M'，即(M...)。而对于原子命题的左括号是不用处理的
            if (formulaText[i+1] != 'M') {
                words[wordId++].push_back(formulaText[i]);
                ++parenthesisCount;
            }
        } else if (formulaText[i] == ')') {//右括号。注意设定原子命题是一定要带括号的，原子命题中的右括号左边第一个字符一定是0或1，即(...0/1)。而对于原子命题的右括号是不用处理的
            if (formulaText[i-1] != '0' && formulaText[i-1] != '1') {
                words[wordId++].push_back(formulaText[i]);
            }
        } else if (formulaText[i] == '&' || formulaText[i] == '|') {//与或算子
            words[wordId].push_back(formulaText[i]);
            words[wordId++].push_back(formulaText[i]);
            ++i;
        } else if (formulaText[i] == '-') {//蕴涵算子->
            words[wordId].push_back('-');
            words[wordId++].push_back('>');
            ++i;
        } else if (formulaText[i] == 'K') {//K后是agent的ID
            words[wordId].push_back('K');
            while (isdigit(formulaText[++i])) {
                words[wordId].push_back(formulaText[i]);
            }
            --i;
            ++wordId;
        } else if (formulaText[i] == 'M') {//原子命题，库所标识。设定原子命题自然带有括号
            words[wordId].push_back('M');
            while (formulaText[++i] != '=') {
                words[wordId].push_back(formulaText[i]);
            }
            words[wordId].push_back(formulaText[i]);//加入'='
            words[wordId].push_back(formulaText[++i]);//'='后面只能是一位数字0或1
            ++wordId;//写到这发现可以把wordId的增加写到多个if的后面？
        } else {
            cerr << "Unable to recognize the word: " << formulaText[i] << endl;
            exit(-1);
        }
    }
    /*阶段测试开始*/
    for (int i = 0; i < wordId; ++i) {
        cout << words[i] << endl;
    }
    cout << "parenthesisCount is : " << parenthesisCount << endl;

////    stack<ASTNode> parenthesisStack;//这样存的是值?
//    stack<ASTNode *> parenthesisStack;//那是否需要令nodeArray也存指针？因为现在都是最后把节点放入nodeArray所以不出错？
//    int nodeCount = wordId - parenthesisCount * 2;//节点数和单词数差在括号数
//    ASTNode nodeArray[nodeCount + 1];//按照生成顺序存储所有节点。注意括号不会做为节点。+1加的是root节点
//    /*root是否要首先加入nodeArray？是*/
////    root = new ASTNode(ROOT);
////    root -> precedence = 2;
////    root -> nodeLiteral = "root";
////    nodeArray[0] = *root;//这样是形参？
//    root = &nodeArray[0];//让root指向nodeArray[0]
//    root -> precedence = 2;
//    root -> nodeLiteral = "root";
//    root -> nt = ROOT;
//    int nodeId = 1;
//    for (int i = 0; i < wordId; ++i) {
//        if (words[i] == "(") {//应该记录words[i-1]对应的节点
//            if (nodeId == 0) {
//                parenthesisStack.push(root);
//            } else {
//                parenthesisStack.push(&nodeArray[nodeId - 1]);
//            }
//        } else if (words[i] == ")") {
//            /*不应该在这里弹栈。比如后面是U，还没调整U的位置就弹出左括号显然不合理*/
//            //parenthesisStack.pop();
//        } else if (words[i] == "!" || words[i] == "G" || words[i] == "F" || words[i][0] == 'K' || words[i][0] == 'M') {
//            ASTNode *unaryNode;//本指针变量的生命周期在else if代码块中，最后只是将值传入nodeArray，所以PrintTree函数无法完整打印？
//            if (words[i] == "!") {
//                unaryNode = new ASTNode(NEGATION);
//                unaryNode -> nodeLiteral = "!";
//            } else if (words[i] == "G") {
//                unaryNode = new ASTNode(GLOBALLY);
//                unaryNode -> nodeLiteral = "G";
//            } else if (words[i] == "F") {
//                unaryNode = new ASTNode(FINALLY);
//                unaryNode -> nodeLiteral = "F";
//            } else if (words[i] == "K") {
//                unaryNode = new ASTNode(KNOWLEDGE);
//                unaryNode -> nodeLiteral = words[i];
//            } else {
//                unaryNode = new ASTNode(PROPOSITION);
//                unaryNode -> nodeLiteral = words[i];
//            }
//
//            unaryNode -> precedence = 2;
//            if (i == 0) {//本单词作为公式开头(前面为空)
//                root -> leftChild = unaryNode;
//                unaryNode -> parent = root;
//
//                cout << "Arriving the position where i == 0" << endl;
//                cout << root -> leftChild -> nodeLiteral << endl;
//            }
////            else if (words[i - 1] == "(") {//前面为左括号，和前面为单目算子一致？不，case:...->(p->Fr)。其实不需要处理前面为括号的情况？
////                nodeArray[nodeId - 1].leftChild = unaryNode;
////                unaryNode -> parent = &nodeArray[nodeId - 1];
////            }
//            /*nodeId-1的越界问题？即nodeId为0，但i不为0的情况，所以需要把root节点加入nodeArray*/
//            else if (nodeArray[nodeId - 1].precedence == 2) {//前面为单目算子(不可能是命题)或root。注意有可能间隔左括号，比如!(GFp->G...)
//                nodeArray[nodeId - 1].leftChild = unaryNode;
//                unaryNode -> parent = &nodeArray[nodeId - 1];
//
//                cout << "++++++" << endl;
//                cout << nodeArray[nodeId - 1].nodeLiteral << endl;
//                cout << nodeArray[nodeId - 1].leftChild -> nodeLiteral << endl;
//            }
//            else if (nodeArray[nodeId - 1].precedence == 1) {//前面为双目算子
//                nodeArray[nodeId - 1].rightChild = unaryNode;
//                unaryNode -> parent = &nodeArray[nodeId - 1];
//            }
//            else {
//                cout << "Lack of consideration here 1" << endl;
//            }
//            nodeArray[nodeId++] = *unaryNode;
//            cout << (*unaryNode).nodeLiteral << endl;
//        } else if (words[i] == "U" || words[i] == "&&" || words[i] == "||" || words[i] == "->") {
//            ASTNode *binaryNode;
//            if (words[i] == "U") {
//                binaryNode = new ASTNode(UNTIL);
//                binaryNode -> nodeLiteral = "U";
//            } else if (words[i] == "&&") {
//                binaryNode = new ASTNode(CONJUNCTION);
//                binaryNode -> nodeLiteral = "&&";
//            } else if (words[i] == "||") {
//                binaryNode = new ASTNode(DISJUNCTION);
//                binaryNode -> nodeLiteral = "||";
//            } else {
//                binaryNode = new ASTNode(IMPLICATION);
//                binaryNode -> nodeLiteral = "->";
//            }
//
//            binaryNode -> precedence = 1;
//            if (words[i - 1] == ")") {//前面为右括号，则将二元算子前提，前面的item作为算子的左子树
//                ASTNode *temp = parenthesisStack.top();
//                binaryNode -> leftChild = temp -> leftChild;
//                temp -> leftChild -> parent = binaryNode;
//                temp -> leftChild = binaryNode;
//                binaryNode -> parent = temp;
//                parenthesisStack.pop();
//            }
//            /*nodeId-1的越界问题？即nodeId为0，但i不为0的情况。不存在*/
//            else if (nodeArray[nodeId - 1].precedence == 2) {//前面为命题，且前面的item没有括号包裹，则一定是(单目算子)*原子命题的形式。注意前面的item本身没有括号包裹，不代表"item+二元算子+item"不被括号包裹！比如!(GFp->G...)
//                if (parenthesisStack.empty()) {/*若前面没有左括号，直接定位到根节点即可*/
//                    binaryNode -> leftChild = root -> leftChild;
//                    root -> leftChild -> parent = binaryNode;
//                    root -> leftChild = binaryNode;
//                    binaryNode -> parent = root;
//                } else {/*将二元算子前提，前面的item作为算子的左子树*/
//                    ASTNode *temp = parenthesisStack.top();
//                    cout << "temp is : " << temp -> nodeLiteral << endl;
//                    binaryNode -> leftChild = temp -> leftChild;
//                    cout << "temp.leftChild is : " << temp -> leftChild -> nodeLiteral << endl;
//                    temp -> leftChild -> parent = binaryNode;
//                    temp -> leftChild = binaryNode;
//                    binaryNode -> parent = temp;
//                }
//            }
//            else {
//                cout << "Lack of consideration here 2" << endl;
//            }
//            nodeArray[nodeId++] = *binaryNode;
//            cout << (*binaryNode).nodeLiteral << endl;
//        } else {
//            cout << "Lack of consideration here 3" << endl;
//        }
//    }
//    cout << "Arriving the position above printing the tree" << endl;

    //    stack<ASTNode> parenthesisStack;//这样存的是值?
    /*注意括号栈存的不是括号，而是左括号的前一个节点*/
    stack<ASTNode *> parenthesisStack;//那是否需要令nodeArray也存指针？因为现在都是最后把节点放入nodeArray所以不出错？
    int nodeCount = wordId - parenthesisCount * 2;//节点数和单词数差在括号数
//    ASTNode nodeArray[nodeCount + 1];//按照生成顺序存储所有节点。注意括号不会做为节点。+1加的是root节点。这样存的是值？
    ASTNode *nodeArray[nodeCount + 1];//按照生成顺序存储所有节点。注意括号不会做为节点。+1加的是root节点
    /*root是否要首先加入nodeArray？是*/
//    root = new ASTNode(ROOT);
//    root -> precedence = 2;
//    root -> nodeLiteral = "root";
//    nodeArray[0] = *root;//这样是形参？
//    root = nodeArray[0];//让root指向nodeArray[0]，nodeArray在声明后各位置为空，所以root为空，下面的成员赋值无法完成！
    nodeArray[0] = root;//让nodeArray[0]指向root
    cout << "Root Node Assignment right" << endl;
    root -> precedence = 2;
    root -> nodeLiteral = "root";
    root -> nt = ROOT;
    cout << "Member Variable Assignment right" << endl;
    int nodeId = 1;
    for (int i = 0; i < wordId; ++i) {
        if (words[i] == "(") {//应该记录words[i-1]对应的节点
            if (nodeId == 0) {
                parenthesisStack.push(root);
            } else {
                parenthesisStack.push(nodeArray[nodeId - 1]);
            }
        } else if (words[i] == ")") {
            /*不应该在这里弹栈。比如后面是U，还没调整U的位置就弹出左括号显然不合理*/
            //parenthesisStack.pop();
        } else if (words[i] == "!" || words[i] == "G" || words[i] == "F" || words[i][0] == 'K' || words[i][0] == 'M') {
            ASTNode *unaryNode;//本指针变量的生命周期在else if代码块中，最后只是将值传入nodeArray，所以PrintTree函数无法完整打印？
            if (words[i] == "!") {
                unaryNode = new ASTNode(NEGATION);
                unaryNode -> nodeLiteral = "!";
            } else if (words[i] == "G") {
                unaryNode = new ASTNode(GLOBALLY);
                unaryNode -> nodeLiteral = "G";
            } else if (words[i] == "F") {
                unaryNode = new ASTNode(FINALLY);
                unaryNode -> nodeLiteral = "F";
            } else if (words[i] == "K") {
                unaryNode = new ASTNode(KNOWLEDGE);
                unaryNode -> nodeLiteral = words[i];
            } else {
                unaryNode = new ASTNode(PROPOSITION);
                unaryNode -> nodeLiteral = words[i];
            }

            unaryNode -> precedence = 2;
            if (i == 0) {//本单词作为公式开头(前面为空)
                root -> leftChild = unaryNode;
                unaryNode -> parent = root;

                cout << "Arriving the position where i == 0" << endl;
                cout << root -> leftChild -> nodeLiteral << endl;
            }
//            else if (words[i - 1] == "(") {//前面为左括号，和前面为单目算子一致？不，case:...->(p->Fr)。其实不需要处理前面为括号的情况？
//                nodeArray[nodeId - 1].leftChild = unaryNode;
//                unaryNode -> parent = &nodeArray[nodeId - 1];
//            }
                /*nodeId-1的越界问题？即nodeId为0，但i不为0的情况，所以需要把root节点加入nodeArray*/
            else if (nodeArray[nodeId - 1] -> precedence == 2) {//前面为单目算子(不可能是命题)或root。注意有可能间隔左括号，比如!(GFp->G...)
                nodeArray[nodeId - 1] -> leftChild = unaryNode;
                unaryNode -> parent = nodeArray[nodeId - 1];

                cout << "++++++" << endl;
                cout << nodeArray[nodeId - 1] -> nodeLiteral << endl;
                cout << nodeArray[nodeId - 1] -> leftChild -> nodeLiteral << endl;
            }
            else if (nodeArray[nodeId - 1] -> precedence == 1) {//前面为双目算子
                nodeArray[nodeId - 1] -> rightChild = unaryNode;
                unaryNode -> parent = nodeArray[nodeId - 1];
            }
            else {
                cout << "Lack of consideration here 1" << endl;
            }
            nodeArray[nodeId++] = unaryNode;
            cout << (*unaryNode).nodeLiteral << endl;
        } else if (words[i] == "U" || words[i] == "&&" || words[i] == "||" || words[i] == "->") {
            ASTNode *binaryNode;
            if (words[i] == "U") {
                binaryNode = new ASTNode(UNTIL);
                binaryNode -> nodeLiteral = "U";
            } else if (words[i] == "&&") {
                binaryNode = new ASTNode(CONJUNCTION);
                binaryNode -> nodeLiteral = "&&";
            } else if (words[i] == "||") {
                binaryNode = new ASTNode(DISJUNCTION);
                binaryNode -> nodeLiteral = "||";
            } else {
                binaryNode = new ASTNode(IMPLICATION);
                binaryNode -> nodeLiteral = "->";
            }

            binaryNode -> precedence = 1;
            if (words[i - 1] == ")") {//前面为右括号，则将二元算子前提至括号栈栈顶节点的左子树，前面的item作为二元算子的左子树
                ASTNode *temp = parenthesisStack.top();
                binaryNode -> leftChild = temp -> leftChild;
                temp -> leftChild -> parent = binaryNode;
                temp -> leftChild = binaryNode;
                binaryNode -> parent = temp;
                parenthesisStack.pop();
            }
                /*nodeId-1的越界问题？即nodeId为0，但i不为0的情况。不存在*/
            else if (nodeArray[nodeId - 1] -> precedence == 2) {//前面为命题，且前面的item没有括号包裹，则一定是(单目算子)+原子命题的形式。注意前面的item本身没有括号包裹，不代表"item+二元算子+item"不被括号包裹！比如!(GFp->G...)
                if (parenthesisStack.empty()) {/*若前面没有左括号，直接定位到根节点即可*/
                    binaryNode -> leftChild = root -> leftChild;
                    root -> leftChild -> parent = binaryNode;
                    root -> leftChild = binaryNode;
                    binaryNode -> parent = root;
                } else {/*将二元算子前提，前面的item作为算子的左子树*/
                    ASTNode *temp = parenthesisStack.top();
                    cout << "temp is : " << temp -> nodeLiteral << endl;
                    binaryNode -> leftChild = temp -> leftChild;
                    cout << "temp.leftChild is : " << temp -> leftChild -> nodeLiteral << endl;
                    temp -> leftChild -> parent = binaryNode;
                    temp -> leftChild = binaryNode;
                    binaryNode -> parent = temp;
                }
            }
            else {
                cout << "Lack of consideration here 2" << endl;
            }
            nodeArray[nodeId++] = binaryNode;
            cout << (*binaryNode).nodeLiteral << endl;
        } else {
            cout << "Lack of consideration here 3" << endl;
        }
    }
    cout << "Arriving the position above printing the tree" << endl;

    PrintTree(root);

//    /*针对ASTNode nodeArray[]的遍历*/
//    for (int i = 0; i < nodeId; ++i) {
//        cout << "node:" << nodeArray[i].nodeLiteral << endl;
//        if (nodeArray[i].leftChild != nullptr) {
//            cout << "leftChild is : " << nodeArray[i].leftChild -> nodeLiteral << endl;
//        }
//        if (nodeArray[i].rightChild != nullptr) {
//            cout << "rightChild is : " << nodeArray[i].rightChild -> nodeLiteral << endl;
//        }
//        cout << "------" << endl;
//    }

    /*针对ASTNode *nodeArray[]的遍历*/
//    for (int i = 0; i < nodeId; ++i) {
//        cout << "node:" << nodeArray[i] -> nodeLiteral << endl;
//        if (nodeArray[i] -> leftChild != nullptr) {
//            cout << "leftChild is : " << nodeArray[i] -> leftChild -> nodeLiteral << endl;
//        }
//        if (nodeArray[i] -> rightChild != nullptr) {
//            cout << "rightChild is : " << nodeArray[i] -> rightChild -> nodeLiteral << endl;
//        }
//        cout << "------" << endl;
//    }


}

void AbstractSyntaxTree::PrintTree(ASTNode *root) {

    if (root -> leftChild != nullptr) {
        PrintTree(root -> leftChild);
    }
    if (root -> rightChild != nullptr) {
        PrintTree(root -> rightChild);
    }

    cout << root -> nodeLiteral << endl;
}
