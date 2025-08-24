//
// Created by 10296 on 2023/1/17.
//

#ifndef PMAS_PRODUCT_H
#define PMAS_PRODUCT_H

#include <cstdio>
#include <iostream>
#include <algorithm>
#include <set>
#include <vector>
#include <string>
#include <cstdlib>
#include <unistd.h>
#include <signal.h>
#include <fstream>
#include "../model/ReachabilityGraph.h"
#include "Tableau.h"
#include <pthread.h>
#include <thread>
#include <csetjmp>

template <class rgnode>
class Product  //交自动机的一个状态
{
public:
//    index_t id;           //交状态的大小标号
    rgnode *RGname_ptr;   //可达图状态所在位置，可以根据该指针索引到可达图状态
    int BAname_id;        //buchi自动机在自动机邻接表中的位置
    Product *hashnext;
public:
    Product();
    Product(Pstacknode<rgnode> *pnode);
};
template <class rgnode>
Product<rgnode>::Product() {
    RGname_ptr = NULL;
    hashnext = NULL;
}

template <class rgnode>
Product<rgnode>::Product(Pstacknode<rgnode> *pnode)
{
//    id = pnode->id;
    RGname_ptr = pnode->RGname_ptr;
    BAname_id = pnode->BAname_id;
    hashnext = NULL;
}


template <class rgnode, class rg_T>
class Product_Automata
{
private:
    vector<Product<rgnode>> initial_status;
    hashtable<rgnode> h;
    CStack<index_t> astack;
    CStack<index_t> dstack;
    PStack<rgnode> cstack;
    Petri *ptnet;
    rg_T *rg;
    StateBuchi *ba;
    int generatecount;
    bool result;
    int ret;
    vector<int> negpath;
    ofstream outcurdepth;

    //限界
    int bound;
    bool reachbound;
    //内存检测
    bool memory_flag;
    bool stack_flag;
    bool data_flag;
    bool consistency_flag;
    thread detect_mem_thread;
public:
    Product_Automata(Petri *pt, rg_T* r, StateBuchi *sba);
    void getProduct();         //合成交自动机
    Pstacknode<rgnode>* getNextChild(Pstacknode<rgnode>* q);
    void TCHECK(Pstacknode<rgnode>* p0);
    void TCHECK_BOUND(Pstacknode<rgnode>* p0);
    void UPDATE(Pstacknode<rgnode>* p0);
    int PUSH(Pstacknode<rgnode>* p0);
    void POP();
    void getProduct_Bound();                    //限界策略
    void addinitial_status(rgnode *initnode);  //生成交自动机的初始状态
    unsigned short ModelChecker(string propertyid,unsigned short each_run_time);  //最外层的函数
    bool isLabel(rgnode *state, int sj);  //判断能否合成交状态
    bool judgeF(string s);         //判断该公式是否为F类型的公式
    NUM_t sumtoken(string s, rgnode *state);   //计算s中所有库所的token和
    bool handleLTLF(string s, rgnode *state);
    bool handleLTLC(string s, rgnode *state);
    void handleLTLCstep(NUM_t &front_sum, NUM_t &latter_sum, string s, rgnode *state);
    int getresult();
    NUM_t getConflictTimes();
    int getgeneratecount();
    void printNegapth(ofstream &outpath);
    void detect_memory();
    double get_current_mem();
    ~Product_Automata();
};

#endif //PMAS_PRODUCT_H
