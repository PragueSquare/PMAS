//
// Created by 10296 on 2022/12/14.
//

/*设置Formula有必要吗？AST即可？*/

#ifndef PMAS_FORMULA_H
#define PMAS_FORMULA_H

#include <iostream>

using namespace std;//string是C++标准库中的一个类，它位于命名空间std中。因此本文件中不需要include<string>

class Formula {
public:
    string literals;

public:
    Formula(string fl);

    bool IsAtomic();
    bool IsConjunctive();
};

#endif //PMAS_FORMULA_H
