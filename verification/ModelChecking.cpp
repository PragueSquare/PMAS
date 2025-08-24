//
// Created by 10296 on 2022/12/14.
//
#include <algorithm>

#include "ModelChecking.h"

bool ModelChecking::CheckLTLK(Formula form, PetriNet &pn) {
    ReachabilityGraph *rg = new ReachabilityGraph(&pn);
    RGNode *initialRGNode = rg->generateInitialRGNode();
    rg->GenerateRG_FSM(initialRGNode);
    set<RGNode> resultSet = Labelling(form, *rg, pn);
    if (resultSet.find(*initialRGNode) != resultSet.end()) {
        cout << "Satisfy LTLK" << endl;
        return true;
    } else {
        cout << "Dissatisfy LTLK" << endl;
        return false;
    }
}

/*传进来的Formula是转化后的结果，仅包含特定算子*/
set<RGNode> ModelChecking::Labelling(Formula form, ReachabilityGraph &rg, PetriNet &pn) {
    if (form.IsAtomic()) {
        return ValuationFunc(form, rg);
    } else if (form.literals == "TRUE") {
        return rg.reachabilitySet;
    } else if (form.literals.substr(0,2) == "¬") {
        set<RGNode> differenceSet;
        set<RGNode> neg = Labelling(Formula((form.literals.substr(2, form.literals.size() - 2))), rg, pn);
        set_difference(rg.reachabilitySet.begin(), rg.reachabilitySet.end(),
                       neg.begin(), neg.end(),
                       inserter(differenceSet, differenceSet.begin()));//set_difference不能处理集合中元素为RGNode的情况？重载<运算符即可

        return differenceSet;
    } else if (form.IsConjunctive()) {
        set<RGNode> intersectionSet;
        return intersectionSet;
    } else if (form.literals[0] == 'K') {
        /*传入SatK的形式是i(φ)*/
        return SatK(Formula(form.literals.substr(1, form.literals.size())), rg, pn);
    } else if (form.literals[0] == 'E') {
        /*传入SatE的形式是(φ)(Γ={1,2})*/
        return SatE(Formula(form.literals.substr(1, form.literals.size())), rg, pn);
    } else if (form.literals[0] == 'D') {
        /*传入SatD的形式是(φ)(Γ={1,2})*/
        return SatD(Formula(form.literals.substr(1, form.literals.size())), rg, pn);
    } else if (form.literals[0] == 'C') {
        /*传入SatC的形式是(φ)(Γ={1,2})*/
        return SatC(Formula(form.literals.substr(1, form.literals.size())), rg, pn);
    }
    /**CTLK**/
    else if (form.literals.substr(0,2) == "EF") {//注意EF并不属于CTLK的最小集
        /*对于EF(φ)，传入SatEF的形式是去掉EF和括号后的公式，即φ*/
        return SatEF(Formula(form.literals.substr(3, form.literals.size() - 1)), rg, pn);
    }
}

/*评估函数只用来处理真正的原子命题。E.g., M(p1)=1*/
set<RGNode> ModelChecking::ValuationFunc(Formula form, ReachabilityGraph rg) {
    set<RGNode> resultSet;
    /*获取库所ID*/
    int startPos = form.literals.find('p');
    int endPos = form.literals.find(')');
    string pidStr = form.literals.substr(startPos + 1, endPos - startPos - 1);
    index_t pid = stoi(pidStr);
    /*获取库所的token值*/
    int tokenVal = form.literals[endPos + 2] - '0';

    /*遍历状态*/
    set<RGNode>::iterator it;
    for (it = rg.reachabilitySet.begin(); it != rg.reachabilitySet.end(); it++) {
        if (it->marking[pid] == tokenVal) {
            resultSet.insert(*it);
        }
    }

    return resultSet;
}

/* 传入form的形式是i(φ)
 * 从form中提取认知主体(的编号)。而其他主体的编号根本用不到，因为原子命题都是落到具体库所上的？
 * 需要记录哪些库所属于哪个agent。加在xml下库所的条目中？直接单独设置一个条目，指出一个agent包含哪个范围内的库所？
 * */
set<RGNode> ModelChecking::SatK(Formula form, ReachabilityGraph &rg, PetriNet &pn) {
    string incomingForm = form.literals;
    int cutoff = 0;//cutoff是'('位置的索引
    while (isdigit(incomingForm[cutoff])) {
        cutoff++;
    }
    string activeAgent = incomingForm.substr(0, cutoff);//agentId
    /*计算X集合*/
    set<RGNode> unsatisfiedSet;
    /*传入Labelling的形式是i(φ)，所以先去i和括号*/
    set<RGNode> neg = Labelling(Formula(form.literals.substr(cutoff + 1, form.literals.size() - cutoff - 2)), rg, pn);
    set_difference(rg.reachabilitySet.begin(), rg.reachabilitySet.end(),
                   neg.begin(), neg.end(),
                   inserter(unsatisfiedSet, unsatisfiedSet.begin()));
    /*计算Y集合*/
    set<RGNode> EASet;//EA(epistemic accessible)
    set<RGNode>::iterator itX;
    for (itX = unsatisfiedSet.begin(); itX != unsatisfiedSet.end(); itX++) {
        /* 在这里重新比较，还是在之前就将认知可达关系存下来？
         * 暂时采取重新比较的方法*/
        set<RGNode>::iterator itS;
        for (itS = rg.reachabilitySet.begin(); itS != rg.reachabilitySet.end(); itS++) {
            /*判断两个状态的marking在某索引范围内(表示认知主体的局部状态)是否相等。若相等则加入EASet*/
            if (EARCompare(itS->marking, itX->marking, activeAgent, pn)) {
                EASet.insert(*itS);
            }
        }
    }
    /*计算!Y交S*/
    set<RGNode> resultSet;
    set_difference(rg.reachabilitySet.begin(), rg.reachabilitySet.end(),
                   EASet.begin(), EASet.end(),
                   inserter(resultSet, resultSet.begin()));
    return resultSet;
}

set<RGNode> ModelChecking::SatE(Formula form, ReachabilityGraph &rg, PetriNet &pn) {
    string incomingForm = form.literals;
    vector<string> group = parseGroup(incomingForm);
    /*计算X集合*/
    set<RGNode> unsatisfiedSet;
    /*传入Labelling的形式是(φ)(Γ={1,2})*/
    int cutoff = incomingForm.find('{');
    set<RGNode> neg = Labelling(Formula(form.literals.substr(1, form.literals.size() - cutoff - 5)), rg, pn);
    set_difference(rg.reachabilitySet.begin(), rg.reachabilitySet.end(),
                   neg.begin(), neg.end(),
                   inserter(unsatisfiedSet, unsatisfiedSet.begin()));
    /*计算Y集合*/
    set<RGNode> EASet;//EA(epistemic accessible)
    set<RGNode>::iterator itX;
    for (itX = unsatisfiedSet.begin(); itX != unsatisfiedSet.end(); itX++) {
        /* 在这里重新比较，还是在之前就将认知可达关系存下来？
         * 暂时采取重新比较的方法*/
        set<RGNode>::iterator itS;
        for (itS = rg.reachabilitySet.begin(); itS != rg.reachabilitySet.end(); itS++) {
            vector<string>::iterator itE;
            for (itE = group.begin(); itE != group.end(); itE++) {
                /*判断两个状态的marking在某索引范围内(表示认知主体的局部状态)是否相等。若相等则加入EASet*/
                if (EARCompare(itS->marking, itX->marking, *itE, pn)) {
                    EASet.insert(*itS);
                }
            }
        }
    }
    /*计算!Y交S*/
    set<RGNode> resultSet;
    set_difference(rg.reachabilitySet.begin(), rg.reachabilitySet.end(),
                   EASet.begin(), EASet.end(),
                   inserter(resultSet, resultSet.begin()));
    return resultSet;
}

set<RGNode> ModelChecking::SatD(Formula form, ReachabilityGraph &rg, PetriNet &pn) {
    string incomingForm = form.literals;
    vector<string> group = parseGroup(incomingForm);
    /*计算X集合*/
    set<RGNode> unsatisfiedSet;
    /*传入Labelling的形式是(φ)(Γ={1,2})*/
    int cutoff = incomingForm.find('{');
    set<RGNode> neg = Labelling(Formula(form.literals.substr(1, form.literals.size() - cutoff - 5)), rg, pn);
    set_difference(rg.reachabilitySet.begin(), rg.reachabilitySet.end(),
                   neg.begin(), neg.end(),
                   inserter(unsatisfiedSet, unsatisfiedSet.begin()));
    /*计算Y集合*/
    set<RGNode> EASet;//EA(epistemic accessible)
    set<RGNode>::iterator itX;
    for (itX = unsatisfiedSet.begin(); itX != unsatisfiedSet.end(); itX++) {
        /* 在这里重新比较，还是在之前就将认知可达关系存下来？
         * 暂时采取重新比较的方法*/
        set<RGNode>::iterator itS;
        for (itS = rg.reachabilitySet.begin(); itS != rg.reachabilitySet.end(); itS++) {
            vector<string>::iterator itE;
            int i = 0;
            for (itE = group.begin(); itE != group.end(); itE++) {
                /*判断两个状态的marking在某索引范围内(表示认知主体的局部状态)是否相等。若全部相等则加入EASet*/
                if (EARCompare(itS->marking, itX->marking, *itE, pn)) {
                    i++;
                }
            }
            if (i == group.size()) {
                EASet.insert(*itS);
            }
        }
    }
    /*计算!Y交S*/
    set<RGNode> resultSet;
    set_difference(rg.reachabilitySet.begin(), rg.reachabilitySet.end(),
                   EASet.begin(), EASet.end(),
                   inserter(resultSet, resultSet.begin()));
    return resultSet;
}

set<RGNode> ModelChecking::SatC(Formula form, ReachabilityGraph &rg, PetriNet &pn) {
    string incomingForm = form.literals;
    vector<string> group = parseGroup(incomingForm);
    /*计算X集合*/
    set<RGNode> XSet = rg.reachabilitySet;
    /*计算Y集合*/
    set<RGNode> YSet;
    /*传入Labelling的形式是(φ)(Γ={1,2})*/
    int cutoff = incomingForm.find('{');
    set<RGNode> neg = Labelling(Formula(form.literals.substr(1, form.literals.size() - cutoff - 5)), rg, pn);
    set_difference(rg.reachabilitySet.begin(), rg.reachabilitySet.end(),
                   neg.begin(), neg.end(),
                   inserter(YSet, YSet.begin()));
    /*不动点计算*/
    while (XSet != YSet) {
        XSet = YSet;
        set<RGNode>::iterator itX;
        for (itX = YSet.begin(); itX != YSet.end(); itX++) {
            /* 在这里重新比较，还是在之前就将认知可达关系存下来？
             * 暂时采取重新比较的方法*/
            set<RGNode>::iterator itS;
            for (itS = rg.reachabilitySet.begin(); itS != rg.reachabilitySet.end(); itS++) {
                vector<string>::iterator itE;
                for (itE = group.begin(); itE != group.end(); itE++) {
                    /*判断两个状态的marking在某索引范围内(表示认知主体的局部状态)是否相等。若相等则加入YSet*/
                    if (EARCompare(itS->marking, itX->marking, *itE, pn)) {
                        YSet.insert(*itS);
                    }
                }
            }
        }
    }
    /*计算!Y交S*/
    set<RGNode> resultSet;
    set_difference(rg.reachabilitySet.begin(), rg.reachabilitySet.end(),
                   YSet.begin(), YSet.end(),
                   inserter(resultSet, resultSet.begin()));
    return resultSet;
}

bool ModelChecking::EARCompare(const bool *marking1, const bool *marking2, const string &agentId, PetriNet &pn) {
    pair<index_t, index_t> range = pn.agent_Places[agentId];
    for (int i = range.first; i <= range.second; i++) {
        if (marking1[i] != marking2[i]) {
            return false;
        }
    }
    return true;
}

vector<string> ModelChecking::parseGroup(string &formula) {
    vector<string> group;

    // 使用正则表达式匹配 (Γ={...}) 格式的内容
    regex pattern(R"(\(\s*Γ\s*=\s*\{([^}]+)\}\s*\)$)");
    smatch matches;

    if (regex_search(formula, matches, pattern)) {
        // 提取花括号内的内容
        string content = matches[1].str();

        // 使用正则表达式提取所有数字
        regex digitPattern(R"(\d+)");
        sregex_iterator iter(content.begin(), content.end(), digitPattern);
        sregex_iterator end;

        // 将找到的数字添加到结果向量中
        for (; iter != end; ++iter) {
            group.push_back(iter->str());
        }
    }

    return group;
}

/* 对于EF(φ)，传入SatEF的形式是去掉EF和括号后的公式，即φ
 * */
set<RGNode> ModelChecking::SatEF(Formula form, ReachabilityGraph &rg, PetriNet &pn) {
    /*计算X集合*/
    set<RGNode> satisfiedSet = Labelling(Formula(form.literals), rg, pn);
    /*计算Y集合*/
    set<RGNode> resultSet;

    /** 往前找 **/
    while (satisfiedSet != resultSet) {
        resultSet = satisfiedSet;
        set<RGNode>::iterator itX;
        for (itX = satisfiedSet.begin(); itX != satisfiedSet.end(); itX++) {
            if (!itX->EF_forward) {
                vector<RGNode *>::const_iterator itX_P;//注意这里需要定义为const_iterator，否则报错。临时变量的常性问题？不，因为set的迭代器具有常性
                for (itX_P = itX->precursors_f.begin(); itX_P != itX->precursors_f.end(); itX_P++) {
                    satisfiedSet.insert(**itX_P);
                }
                const_cast<bool&>(itX->EF_forward) = true;//使用了const_cast运算符。这样是否会带来问题？
                itX->EF_forward = true;//另一种方式是给想修改的变量设置mutable
            }
        }
    }

    //打完EF标签后将标记重置
    for (const auto & itX : satisfiedSet) {
        const_cast<bool&>(itX.EF_forward) = false;
    }

    /**test*/


}
