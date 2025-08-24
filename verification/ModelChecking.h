//
// Created by 10296 on 2022/12/14.
//

#ifndef PMAS_MODELCHECKING_H
#define PMAS_MODELCHECKING_H

#include <set>
#include <regex>
#include "../specification/Formula.h"
#include "../model/ReachabilityGraph.h"
#include "../model/PetriNet.h"

using namespace std;


class ModelChecking {
public:
    bool CheckLTLK(Formula form, PetriNet &pn);
    set<RGNode> Labelling(Formula form, ReachabilityGraph &rg, PetriNet &pn);

    set<RGNode> ValuationFunc(Formula form, ReachabilityGraph rg);//传入的公式应为原子命题
    set<RGNode> SatK(Formula form, ReachabilityGraph &rg, PetriNet &pn);
    set<RGNode> SatE(Formula form, ReachabilityGraph &rg, PetriNet &pn);
    set<RGNode> SatD(Formula form, ReachabilityGraph &rg, PetriNet &pn);
    set<RGNode> SatC(Formula form, ReachabilityGraph &rg, PetriNet &pn);
    static bool EARCompare(const bool *marking1, const bool *marking2, const string &agentId, PetriNet &pn);//通过标识比较判断两个状态关于特定agent是否有认知可达关系(EAR)
    static vector<string> parseGroup(string &formula);//解析群组中的agent
    set<RGNode> SatEF(Formula form, ReachabilityGraph &rg, PetriNet &pn);
    set<RGNode> PreImage(ReachabilityGraph &rg);
};

#endif //PMAS_MODELCHECKING_H
