//
// Created by 10296 on 2022/12/17.
//

#ifndef PMAS_REACHABILITYGRAPH_H
#define PMAS_REACHABILITYGRAPH_H

#include <set>
#include <stack>

#include "PetriNet.h"

using namespace std;

class RGNode {
public:
    bool *marking;

    //完整空间方法中的变量
    vector<RGNode *> successors_f;
    vector<RGNode *> precursors_f;//为了方便后向遍历

    //搜索用的标记
    mutable bool EF_forward = false;

    //顽固集方法中的变量
    bool expanded_s;
    bool reExpanded_s;//标记是否需要重新扩展
    vector<Transition> E_s;//选出的发生集
    vector<RGNode *> successors_s;
    vector<pair<int, RGNode *>> transition_successors_s;
public:
    RGNode();
    ~RGNode();

    bool isEnabled(const Transition &t) const;
    set<Transition> computeEnabledSet(PetriNet *pn);

    void printMarking() const;


    bool operator < (const RGNode &node2) const;
    bool operator >= (const RGNode &node2) const;
    bool operator == (const RGNode &node2) const;//是否必要？目前认为>=和==都不必要

    index_t Hash();
    bool isFirable(const Transition &t) const;
//    void getFireSet(RGNode *lastnode, index_t lastid);
    void printMarking(const int &len);
    ~RGNode();
    index_t readPlace(int placeid) const {};
    void writePlace(int placeid){};
    void writePlace(int placeid,index_t tokencount){};
    void clearPlace(int placeid){};
};

class ReachabilityGraph {
public:
    PetriNet *pn;
    set<RGNode> reachabilitySet;
    RGNode *initialRGNode;
public:
    ReachabilityGraph(PetriNet *pn);
    void GenerateRG_FSM(RGNode *rgNode);//Full Space Method
    void GenerateRG_SSM(RGNode *rgNode);//Stubborn Set Method
    void Traverse_SSM(RGNode *rgNode);
    RGNode *generateInitialRGNode();
    RGNode *generateRGNode(RGNode *currentNode, index_t transitionIdx, bool &existing);

    void printNodes();
};

#endif //PMAS_REACHABILITYGRAPH_H
