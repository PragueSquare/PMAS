//
// Created by 10296 on 2022/12/30.
//

#ifndef PMAS_PETRINET_H
#define PMAS_PETRINET_H

//#include <iostream>
#include <vector>
#include <map>

#include "../plugInComponent/tinyxml2.h"

using namespace std;

/*常量*/
#define INDEX_ERROR 0xffffffff

/*数据类型别名*/
typedef unsigned int index_t;//索引
typedef unsigned int num_t;//元素个数

/*外部(全局)变量*/
extern num_t MARKING_LENGTH;

typedef struct Place {
    string id;
    bool initialMarking;//因为标识只有0或1，所以用一个字节的布尔类型来存储
    vector<index_t> preSet;
    vector<index_t> postSet;
} *Place_P;

typedef struct Transition {
    string id;
    vector<index_t> preSet;
    vector<index_t> postSet;

    bool operator < (const Transition& other) const;
} *Transition_P;

typedef struct Arc {
    string id;
    string sourceId;
    string targetId;
    index_t sourceIdx;
    index_t targetIdx;
    bool isP2t;
} *Arc_P;

class PetriNet {
public:
    Place *places;
    map<string, pair<index_t, index_t>> agent_Places;//pair中存储的是起止库所的索引。注意索引区间是左闭右闭的
    Transition *transitions;
    Arc *arcs;

    map<string, index_t> placeMap;
    map<string, index_t> transitionMap;

    num_t placeCount;
    num_t transitionCount;
    num_t arcCount;
    num_t agentCount;//记录agent的数量

public:
    PetriNet();
    ~PetriNet();
    void readPNML(char *fileName);
    index_t getIndex(string id, bool &isPlace);//根据元素id得到其在相应表中的索引，并判断元素是库所还是变迁
    index_t getPIndex(string pid);//根据库所id得到其在库所表中的索引
    index_t getTIndex(string tid);//根据变迁id得到其在变迁表中的索引

    void printPlaces();
    void printTransitions();
    void printArcs();
    void printGraph();//目前有误，待修正

    void computeUnitMarkLen();

    void checkarc();
//    void computeDI();
    void printPlace();
    void printTransition();
    void printTransition2CSV();
    void printGraph();
    void printUnit();

    int computePinvariant();
    void computeBound();
    void destroyPINVAR();
    void printPinvar();
    void printIncidenceMatrix(float **matrix);
};

#endif //PMAS_PETRINET_H
