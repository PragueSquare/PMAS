//
// Created by 10296 on 2023/4/1.
//
#include "Formula.h"

Formula::Formula(string fl) {
    this->literals = fl;
}

/*E.g., M(p1)=1*/
bool Formula::IsAtomic() {
    if (this->literals[0] == 'M') {
        return true;
    } else {
        return false;
    }
}


/*根据对应的AST根节点是否为交来判断？*/
bool Formula::IsConjunctive() {
    //return false;
}