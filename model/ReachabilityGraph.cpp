//
// Created by 10296 on 2022/12/19.
//
#include <iostream>
#include "ReachabilityGraph.h"

//using namespace std;

RGNode::RGNode() {
    marking = new bool[MARKING_LENGTH];
    expanded_s = false;
}

RGNode::~RGNode() {
    delete [] marking;
}

/*安全网，所以直接比token总数。不，可能出现token总数相同的不同标识。因此应该考虑真子集，或者先比总数再看是否真包含*/
/*这里要求RGNode的大小比较是全序关系？设定1.token总数大则更大；2.总数相同则先出现1的标识更大*/
bool RGNode::operator < (const RGNode &node2) const {
//    cout << "call the smaller operator between ";
//    this->printMarking();
//    cout << " and ";
//    node2.printMarking();
//    cout << endl;
    num_t tokenTotalCount1 = 0;
    num_t tokenTotalCount2 = 0;
    bool *marking1 = this->marking;
    bool *marking2 = node2.marking;
    for (int i = 0; i < MARKING_LENGTH; ++i) {
        if (marking1[i]) {
            tokenTotalCount1++;
        }
        if (marking2[i]) {
            tokenTotalCount2++;
        }
    }
    if (tokenTotalCount1 < tokenTotalCount2) {//token总数小则直接小于
        cout << "smaller1" << endl;
        return true;
    } else if (tokenTotalCount1 == tokenTotalCount2) {//token总数相同，后出现1的标识更小。但相等的时候没有返回值！
        for (int i = 0; i < MARKING_LENGTH; ++i) {
            if (marking1[i]) {
                if (!marking2[i]) {
                    cout << "larger2" << endl;
                    return false;
                }
            } else {
                if (marking2[i]) {
                    cout << "smaller2" << endl;
                    return true;
                }
            }
        }
        cout << "no return value?" << endl;
        return false;
    } else {//token总数大则直接大于
        cout << "larger1" << endl;
        return false;
    }
}

bool RGNode::operator >= (const RGNode &node2) const {
    cout << "call the larger or equal operator" << endl;
    return &node2 < this;
}

bool RGNode::operator == (const RGNode &node2) const {
    cout << "call the equal operator" << endl;
    bool *marking1 = this->marking;
    bool *marking2 = node2.marking;
    for (int i = 0; i < MARKING_LENGTH; ++i) {
        if (marking1[i]) {
            if (!marking2[i]) {
                return false;
            }
        }
        if (marking2[i]) {
            if (!marking1[i]) {
                return false;
            }
        }
    }
    return true;
}

bool RGNode::isEnabled(const Transition &t) const {
    bool flag = true;
    vector<index_t> preSet = t.preSet;
    for (int i = 0; i < preSet.size(); ++i) {
        if (!marking[preSet[i]]) {
            flag = false;//前集库所有一个为空则变迁不使能
            break;
        }
    }
    return flag;
}

set<Transition> RGNode::computeEnabledSet(PetriNet *pn) {
    set<Transition> resultSet;
    for (int i = 0; i < pn->transitionCount; ++i) {
        if (isEnabled(pn->transitions[i])) {
            resultSet.insert(pn->transitions[i]);
        }
    }
    return resultSet;
}

void RGNode::printMarking() const {
    for (int i = 0; i < MARKING_LENGTH; ++i) {
        if (marking[i]) {
            cout << 1 << " ";
        } else {
            cout << 0 << " ";
        }
    }
    //cout << endl;
}

ReachabilityGraph::ReachabilityGraph(PetriNet *pn) {
    this->pn = pn;
}

RGNode *ReachabilityGraph::generateInitialRGNode() {
    RGNode *n = new RGNode();
    bool *initialMarking = n->marking;
    for (int i = 0; i < MARKING_LENGTH; ++i) {
        initialMarking[i] = pn->places[i].initialMarking;
    }
    /*将初始状态加入可达集*/
    reachabilitySet.insert(*n);
    return n;
}

RGNode *ReachabilityGraph::generateRGNode(RGNode *currentNode, index_t transitionIdx, bool &existing) {
    RGNode *generatedNode = new RGNode();
    bool *generatedMarking = generatedNode->marking;
    memcpy(generatedMarking, currentNode->marking, sizeof(bool) * pn->placeCount);
    /*清空前集*/
    vector<index_t> preSet = pn->transitions[transitionIdx].preSet;
    for (int i = 0; i < preSet.size(); ++i) {
        generatedMarking[preSet[i]] = false;
    }
    /*填满后集*/
    vector<index_t> postSet = pn->transitions[transitionIdx].postSet;
    for (int i = 0; i < postSet.size(); ++i) {
        generatedMarking[postSet[i]] = true;
    }
    /*加入可达集。注意这里无需判断是否为重复元素，因为set容器加入重复元素时自动只保留一个。不，还是要判断的，给existing赋值*/
    cout << "before finding the size of the RS is " << reachabilitySet.size() << endl;
    cout << "before the find function" << endl;
    if (reachabilitySet.find(*generatedNode) == reachabilitySet.end()) {
        cout << "after the find function" << endl;
        existing = false;
        reachabilitySet.insert(*generatedNode);//这里传值是否会出问题？
        cout << "after the insert function" << endl;
        cout << "after insertion the size of the RS is " << reachabilitySet.size() << endl;
//        set<RGNode>::iterator it;
//        for (it = reachabilitySet.begin(); it != reachabilitySet.end(); it++) {
//            it->printMarking();
//        }
    } else {
        existing = true;
        generatedNode->printMarking();
        cout << "does exist" << endl;
    }

    cout << "One Node" << endl;

    /**完整空间方法中的处理**/
    //记录后继和前驱关系
    currentNode->successors_f.emplace_back(generatedNode);
    generatedNode->precursors_f.emplace_back(currentNode);

    /**顽固集方法中的处理**/
    //记录后继节点和引导变迁
    //currentNode->transition_successors_s.emplace_back(transitionIdx, generatedNode);

    return generatedNode;
}

/*通过循环嵌套递归实现DFS*/
void ReachabilityGraph::GenerateRG_FSM(RGNode *rgNode) {
    for (int i = 0; i < pn->transitionCount; ++i) {
        if (rgNode->isEnabled(pn->transitions[i])) {

            cout << endl << pn->transitions[i].id << " is enabled." << endl;

            bool existing = false;
            RGNode *generatedNode = generateRGNode(rgNode, i, existing);

            cout << "the GN is ";
            generatedNode->printMarking();
            cout << " and the existing is " << existing << endl;

            if (!existing) {
                GenerateRG_FSM(generatedNode);
            }
        }
    }
    /*输出可达图的状态数，用于调试*/
    cout << "The node counting is " << reachabilitySet.size() << endl;
}

void ReachabilityGraph::GenerateRG_SSM(RGNode *rgNode) {
    stack<RGNode> stack;
    set<RGNode>::iterator it;
//    for (it = reachabilitySet.begin(); it != reachabilitySet.end(); it++) {
//        if (!it->expanded_s) {
//            Traverse_SSM(it);
//        }
//    }
    for (RGNode x:reachabilitySet) {
        if (!x.expanded_s) {
            Traverse_SSM(&x);
        }
    }
}

void ReachabilityGraph::Traverse_SSM(RGNode *rgNode) {
    rgNode->expanded_s = true;
    rgNode->reExpanded_s = false;
    set<Transition> enabledSet = rgNode->computeEnabledSet(pn);
    if (enabledSet.empty()) {

    }
}

index_t RGNode::Hash() {
    unsigned int seed = 3;
    unsigned int hash = 0;
    int i = 0;

    for (i; i < MARKLEN; i++) {
        hash = hash * seed + marking[i];
    }
    //int result = hash & 0x7fffffff;
    return hash;
}

bool RGNode::isFirable(const Transition &t) const {
    bool isfirable = true;
    vector<SArc>::const_iterator tpre = t.producer.begin();
    for (tpre; tpre != t.producer.end(); ++tpre) {
        if (marking[tpre->idx] < tpre->weight) {
            isfirable = false;
            break;
        }
    }
    return isfirable;
}

/*RGNode::~RGNode()
 * function： 析构函数，释放空间
 * */
RGNode::~RGNode() {
    delete [] marking;
    MallocExtension::instance()->ReleaseFreeMemory();
}

void RGNode::printMarking(const int &len) {
    int i = 0;
    cout << "(";
    for (i; i < len - 1; ++i) {
        cout << marking[i] << ",";
    }
    cout << marking[i] << ")" << endl;
    /*print fireable transitions*/
//    set<index_t>::iterator it;
//    cout << "[";
//    for(it=fireset.begin();it!=fireset.end();++it) {
//        cout<<*it<<" ";
//    }
//    cout << "]"<<endl;
}

//void RGNode::getFireSet(RGNode *lastnode, index_t lastfid) {
//    this->fireset = lastnode->fireset;
//    const Transition &t = petri->transition[lastfid];
//    set<index_t>::iterator deiter,eniter;
//    /*remove disabled transition*/
//    for(deiter=t.decreasing.begin();deiter!=t.decreasing.end();++deiter) {
//        set<index_t>::iterator it;
//        it = fireset.find(*deiter);
//        if(it!=fireset.end()) {
//            /*check if it is disabled*/
//            if(!isFirable(petri->transition[*deiter])) {
//                fireset.erase(it);
//            }
//        }
//    }
//    /*add enabled transition*/
//    for(eniter=t.increasing.begin();eniter!=t.increasing.end();++eniter) {
//        set<index_t>::iterator it;
//        it = fireset.find(*eniter);
//        if(it == fireset.end()) {
//            if(isFirable(petri->transition[*eniter])) {
//                fireset.insert(*eniter);
//            }
//        }
//    }
//}

/*****************************************************************/
/*RGNode::RGNode(int marking_length)
 * function: 构造函数，为marking数组申请空间，申请大小为哈希表大小，
 * 并全部初始化为0；
 * in: marking_length, 库所哈希表大小；
 * */
BitRGNode::BitRGNode() {
    marking = new myuint[FIELDCOUNT];
    memset(marking, 0, sizeof(myuint) * FIELDCOUNT);
    next = NULL;
}


/*int RGNode::Hash(int length)
 * function: 求当前marking的哈希值；哈希函数类似于BKDR，种子的值取3；
 * in: length, 状态数组长度
 * out: hash value;
 * */
index_t BitRGNode::Hash() {
    unsigned int seed = 3;
    unsigned int hash = 0;
    int i = 0;
    unsigned int equvalue;
    for (i; i < FIELDCOUNT; i++) {
        memcpy(&equvalue, &marking[i], sizeof(unsigned int));
        hash = hash * seed + equvalue;
    }
    //int result = hash & 0x7fffffff;
    return hash;
}

bool BitRGNode::isFirable(const Transition &t) const {
    if(NUPN) {
        bool isfirable = true;
        vector<SArc>::const_iterator tpre = t.producer.begin();
        for (tpre; tpre != t.producer.end(); ++tpre) {
            if(!readPlace(tpre->idx)) {
                isfirable = false;
                break;
            }
        }
        return isfirable;
    }
    else if (SAFE) {
        bool isfirable = true;
        vector<SArc>::const_iterator tpre = t.producer.begin();
        for (tpre; tpre != t.producer.end(); ++tpre) {
            int unit = tpre->idx / (sizeof(myuint) * 8);
            int offset = tpre->idx % (sizeof(myuint) * 8);
            if (this->marking[unit].test0(offset)) {
                isfirable = false;
                break;
            }
        }
        return isfirable;
    }
    else if (PINVAR || LONGBITPLACE) {
        bool isfirable = true;
        vector<SArc>::const_iterator tpre = t.producer.begin();
        for (tpre; tpre != t.producer.end(); ++tpre) {
            if(readPlace(tpre->idx)<tpre->weight) {
                isfirable = false;
                break;
            }
        }
        return isfirable;
    }
}

/*RGNode::~RGNode()
 * function： 析构函数，释放空间
 * */
BitRGNode::~BitRGNode() {
    delete [] marking;
    MallocExtension::instance()->ReleaseFreeMemory();
}

void BitRGNode::printMarking(const int &len) {
    cout << "(";
    int i = 0;
    for (i; i < len - 1; ++i) {
        int unit = i / (sizeof(myuint) * 8);
        int offset = i % (sizeof(myuint) * 8);
        if (marking[unit].test0(offset))
            cout << "0,";
        else
            cout << "1,";
    }
    int unit = i / (sizeof(myuint) * 8);
    int offset = i % (sizeof(myuint) * 8);
    if (marking[unit].test0(offset))
        cout << "0)" << endl;
    else
        cout << "1)" << endl;
    /*print fireable transitions*/
//    set<index_t>::iterator it;
//    cout << "[";
//    for(it=fireset.begin();it!=fireset.end();++it) {
//        cout<<*it<<" ";
//    }
//    cout << "]"<<endl;
}

//void BitRGNode::getFireSet(BitRGNode *lastnode, index_t lastfid) {
//    this->fireset = lastnode->fireset;
//    const Transition &t = petri->transition[lastfid];
//    set<index_t>::iterator deiter,eniter;
//    /*remove disabled transition*/
//    for(deiter=t.decreasing.begin();deiter!=t.decreasing.end();++deiter) {
//        set<index_t>::iterator it;
//        it = fireset.find(*deiter);
//        if(it!=fireset.end()) {
//            /*check if it is disabled*/
//            if(!isFirable(petri->transition[*deiter])) {
//                fireset.erase(it);
//            }
//        }
//    }
//    /*add enabled transition*/
//    for(eniter=t.increasing.begin();eniter!=t.increasing.end();++eniter) {
//        set<index_t>::iterator it;
//        it = fireset.find(*eniter);
//        if(it == fireset.end()) {
//            if(isFirable(petri->transition[*eniter])) {
//                fireset.insert(*eniter);
//            }
//        }
//    }
//}

index_t BitRGNode::readPlace(int placeid) const{
    if(NUPN) {
        const NUPN_extra &pe = petri->placeExtra[placeid];
        if(!pe.cutoff) {
            index_t markint;
            memcpy(&markint,&this->marking[pe.intnum],sizeof(index_t));
            if((markint & pe.low_read_mask)>>pe.intoffset == (petri->place[placeid].myoffset+1))
                return true;
            else
                return false;
        }
        else {
            index_t markint1,markint2;
            memcpy(&markint1,&this->marking[pe.intnum],sizeof(index_t));
            memcpy(&markint2,&this->marking[pe.intnum+1],sizeof(index_t));
            index_t read_content = ((markint1 & pe.low_read_mask)>>pe.intoffset) + ((markint2 & pe.high_read_mask)<<(32-pe.intoffset));
            return (read_content == (petri->place[placeid].myoffset)+1);
        }
    }
    else if(SAFE) {
        int unit = placeid / (sizeof(myuint) * 8);
        int offset = placeid % (sizeof(myuint) * 8);
        return this->marking[unit].test1(offset);
    }
    else if(PINVAR) {
        const Place_PINVAR_info &pinvarInfo = petri->pinvarExtra[placeid];
        if(petri->pinvarExtra[placeid].significant) {
            //significant place, read directly
            if(pinvarInfo.cutoff) {
                index_t markint1,markint2;
                memcpy(&markint1,&this->marking[pinvarInfo.intnum],sizeof(index_t));
                memcpy(&markint2,&this->marking[pinvarInfo.intnum+1],sizeof(index_t));
                markint1=markint1>>(pinvarInfo.intoffset);
                int len1 = 32-pinvarInfo.intoffset;
                int len2 = pinvarInfo.intoffset+pinvarInfo.length-32;
                markint2=markint2<<(32-len2);
                markint2=markint2>>(32-len2-len1);
                return (markint2+markint1);
            } else {
                index_t markint1;
                memcpy(&markint1,&this->marking[pinvarInfo.intnum],sizeof(index_t));
                markint1 = markint1<<(32-pinvarInfo.intoffset-pinvarInfo.length);
                markint1 = markint1>>(32-pinvarInfo.length);
                return markint1;
            }
        }
        else {
            //redundant place, calculate its token by significant places
            double sum=0;
            for(int i=0;i<placecount;++i) {
                if(fabs(petri->Pinvar[pinvarInfo.pinvarLink][i])>1e-6 && petri->pinvarExtra[i].significant) {
                    sum += readPlace(i)*petri->Pinvar[pinvarInfo.pinvarLink][i];
                }
            }
            int ssum = sum<0?(int)(sum-0.5):(int)(sum+0.5);
            return (petri->weightsum0[pinvarInfo.pinvarLink]-ssum);
        }
    } else if(LONGBITPLACE) {
        index_t markint;
        memcpy(&markint,&this->marking[placeid],sizeof(index_t));
        return markint;
    }
    cerr<<"ERROR, bit encoding for non-safe net."<<endl;
    exit(4);
}

void BitRGNode::writePlace(int placeid) {
    if(NUPN) {
        const NUPN_extra &pe = petri->placeExtra[placeid];
        if(!pe.cutoff) {
            index_t markint;
            memcpy(&markint,&this->marking[pe.intnum],sizeof(index_t));
            markint = (markint & pe.low_zero_mask) | pe.low_write_mask;
            memcpy(&this->marking[pe.intnum],&markint,sizeof(index_t));
        }
        else {
            index_t markint1,markint2;
            memcpy(&markint1,&this->marking[pe.intnum],sizeof(index_t));
            memcpy(&markint2,&this->marking[pe.intnum+1],sizeof(index_t));
            markint1 = (markint1 & pe.low_zero_mask) | pe.low_write_mask;
            markint2 = (markint2 & pe.high_zero_mask) | pe.high_write_mask;
            memcpy(&this->marking[pe.intnum],&markint1,sizeof(index_t));
            memcpy(&this->marking[pe.intnum+1],&markint2,sizeof(index_t));
        }
    }
    else if(SAFE) {
        cerr<<"ERROR, function writePlace doesn't offer service for encoding of safe net."<<endl;
        exit(4);
    }
}

void BitRGNode::clearPlace(int placeid) {
    if(NUPN) {
        const NUPN_extra &pe = petri->placeExtra[placeid];
        if(!pe.cutoff) {
            index_t markint;
            memcpy(&markint,&this->marking[pe.intnum],sizeof(index_t));
            markint = (markint & pe.low_zero_mask);
            memcpy(&this->marking[pe.intnum],&markint,sizeof(index_t));
        }
        else {
            index_t markint1,markint2;
            memcpy(&markint1,&this->marking[pe.intnum],sizeof(index_t));
            memcpy(&markint2,&this->marking[pe.intnum+1],sizeof(index_t));
            markint1 = (markint1 & pe.low_zero_mask);
            markint2 = (markint2 & pe.high_zero_mask);
            memcpy(&this->marking[pe.intnum],&markint1,sizeof(index_t));
            memcpy(&this->marking[pe.intnum+1],&markint2,sizeof(index_t));
        }
    }
    else if(SAFE) {
        cerr<<"ERROR, function clearPlace doesn't offer service for encoding of safe net."<<endl;
        exit(4);
    }
}

void BitRGNode::writePlace(int placeid, index_t tokencount) {
    if(PINVAR) {
        const Place_PINVAR_info &pinvarInfo = petri->pinvarExtra[placeid];
        if(pinvarInfo.significant) {
            if(pinvarInfo.cutoff) {
                index_t zero_mask1,write_mask1,markint1;
                index_t zero_mask2,write_mask2,markint2;
                memcpy(&markint1,&this->marking[pinvarInfo.intnum],sizeof(index_t));
                memcpy(&markint2,&this->marking[pinvarInfo.intnum+1],sizeof(index_t));
                int len1,len2;
                len1 = 32-pinvarInfo.intoffset;
                len2 = pinvarInfo.intoffset + pinvarInfo.length - 32;
                zero_mask1 = (0xffffffff<<len1)>>len1;
                zero_mask2 = (0xffffffff>>len2)<<len2;
                markint1 = markint1 & zero_mask1;
                markint2 = markint2 & zero_mask2;

                write_mask1 = tokencount<<pinvarInfo.intoffset;
                write_mask2 = tokencount>>len1;
                if(tokencount>exp2(pinvarInfo.length)-1) {
                    cerr<<"ERROR, token-count over bound in P-invariant"<<endl;
                    exit(4);
                }
                markint1 = markint1 | write_mask1;
                markint2 = markint2 | write_mask2;
                memcpy(&this->marking[pinvarInfo.intnum],&markint1,sizeof(index_t));
                memcpy(&this->marking[pinvarInfo.intnum+1],&markint2,sizeof(index_t));
            }
            else{
                index_t zero_mask,write_mask,markint;
                memcpy(&markint,&this->marking[pinvarInfo.intnum],sizeof(index_t));
                zero_mask = 0xffffffff;
                zero_mask = zero_mask>>pinvarInfo.intoffset;
                zero_mask = zero_mask<<(32-pinvarInfo.length);
                zero_mask = zero_mask>>(32-pinvarInfo.intoffset-pinvarInfo.length);
                zero_mask = ~zero_mask;
                /*set corresponding place bits zero*/
                markint = markint & zero_mask;
                if(tokencount>exp2(pinvarInfo.length)-1) {
                    cerr<<"ERROR, token-count over bound in P-invariant"<<endl;
                    exit(4);
                }
                write_mask = tokencount<<pinvarInfo.intoffset;
                markint = markint | write_mask;
                memcpy(&this->marking[pinvarInfo.intnum],&markint,sizeof(index_t));
            }
        }
    }
    else if(LONGBITPLACE) {
        memcpy(&this->marking[placeid],&tokencount,sizeof(index_t));
    }
}

/****************************RG*****************************/
/*构造函数*/
RG::RG(Petri *pt) {
    ptnet = pt;
    rgnode = new RGNode *[RGTABLE_SIZE];//为什么选择这种二维数组的应用方式？
    for (int i = 0; i < RGTABLE_SIZE; i++) {
        rgnode[i] = NULL;
    }
    initnode = NULL;
    hash_conflict_times = 0;
    nodecount = 0;

    RGNodelength = ptnet->placecount;

    int transcount = ptnet->transitioncount;

    outRG.open("ReachabilityGraph.txt", ios::out);
}

index_t RG::getHashIndex(RGNode *mark) {
    //计算哈希值
    index_t hashvalue = mark->Hash();
//    index_t size = RGTABLE_SIZE - 1;
    hashvalue = hashvalue % RGTABLE_SIZE;//调用Hash函数后还要取余
    return hashvalue;
}

/*void RG::push(RGNode *mark)
 * function: 根据mark的哈希值将mark放进rgnode哈希表中
 * in: mark，待加入的状态节点
 * out:
 * */
void RG::addRGNode(RGNode *mark) {
    //计算哈希值
    //printRGNode(mark);
    index_t hashvalue = getHashIndex(mark);

    //计算哈希冲突次数
    if (rgnode[hashvalue] != NULL)
        hash_conflict_times++;

    nodecount++;

    //加入rgnode哈希表中,头插法
    /*这叫头插法吗？叫，注意rgnode[hashvalue]是一个链表。确切地说，是不保留头指针的头插法？*/
    mark->next = rgnode[hashvalue];
    rgnode[hashvalue] = mark;

//    cout<<nodecount<<endl;
#ifdef DEBUG
    mark->printMarking(ptnet->placecount);
    printRGNode(mark);
#endif

}

//void RG::getFireableTranx(RGNode *curnode, set<index_t> &fireset) {
//    //计算当前状态的可发生变迁；
//    bool firable;
//    NUM_t tlength = ptnet->transitioncount;
//    Transition *tranx;
//
//    //遍历每一个变迁
//    for (index_t j = 0; j < tlength; j++) {
//        //对于第j个变迁
//        tranx = &ptnet->transition[j];
//        firable = true;
//
//        //遍历第j个变迁的所有前继库所
//        vector<SArc>::iterator iterpre = tranx->producer.begin();
//        vector<SArc>::iterator preend = tranx->producer.end();
//
//        //遍历ptnet.transition[j]的所有前继库所，看其token值是否大于weight
//        for (iterpre; iterpre != preend; iterpre++) {
//            if (curnode->marking[iterpre->idx] < iterpre->weight) {
//                firable = false;
//                break;
//            }
//        }
//
//        //判断是否能发生，若能发生，加入当前状态的可发生数组中
//        if (firable)
//            fireset.insert(j);
//    }
//}

//计算初始状态节点
RGNode *RG::RGinitialnode() {
    RGNode *rg = new RGNode;

    //计算状态
    for (int i = 0; i < RGNodelength; i++) {
        rg->marking[i] = ptnet->place[i].initialMarking;
    }

    //将当前状态加入到rgnode哈希表中
    initnode = rg;
//    getFireableTranx(initnode,initnode->fireset);
    addRGNode(rg);
    return rg;
}

//当前状态cuenode发生transition[tranxnum]变前后所得到的状态，并把该状态返回
//若有数据类型溢出，则返回NULL
RGNode *RG::RGcreatenode(RGNode *curnode, int tranxnum, bool &exist) {

    RGNode *newnode = new RGNode;

    Transition *firingTanx = &ptnet->transition[tranxnum];
    /*盲猜要双向操作。并不是，只是把end作为循环的终止条件*/
    vector<SArc>::iterator iterpre = firingTanx->producer.begin();
    vector<SArc>::iterator preend = firingTanx->producer.end();

    vector<SArc>::iterator iterpost = firingTanx->consumer.begin();
    vector<SArc>::iterator postend = firingTanx->consumer.end();

    memcpy(newnode->marking, curnode->marking, sizeof(Mark) * RGNodelength);

    //1.1 计算前继节点的token值；前继库所的token值=当前前继节点的token值-weight
    for (iterpre; iterpre != preend; iterpre++) {
        newnode->marking[iterpre->idx] = newnode->marking[iterpre->idx] - iterpre->weight;
        /*读到这就知道为什么前后集是用弧而非P或T来存储了吧，因为计算变迁发生后的token值简单*/
    }

    //1.2 计算后继结点的token值；后继结点的token值=当前后继结点的token值+weight
    for (iterpost; iterpost != postend; iterpost++) {
        //判断数据类型溢出
        /*这一步判断应该是失败中总结出的经验吧？*/
        unsigned short max = SHORTMAX;
        if (max - newnode->marking[iterpost->idx] > iterpost->weight)
            newnode->marking[iterpost->idx] = newnode->marking[iterpost->idx] + iterpost->weight;
        else {
            delete newnode;
            return NULL;
        }
    }


    //3.判断是否已存在该节点
    index_t hashvalue = getHashIndex(newnode);
    bool repeated;
    RGNode *p = rgnode[hashvalue];//p应该是一个链表？

    /*哈希表上的一个位置是允许存多个状态的，只要这些状态不重复
     *体会到哈希碰撞是正常的 */

    //3.1遍历相同哈希值的状态节点，依次比较每一位
    /*这是对哈希碰撞的处理吗？*/
    while (p != NULL) {
        repeated = true;
        //比较每一位
        for (int i = 0; i < RGNodelength; i++) {
            if (newnode->marking[i] != p->marking[i]) {
                repeated = false;
                break;
            }
        }
        if (repeated) {
            exist = true;//发现是重复节点则搜索终止？严谨地说，是不需要重复探索已有的节点
            delete newnode;
            //MallocExtension::instance()->ReleaseFreeMemory();
            return p;//返回的仍是变迁发生后得到的状态，但此时exist值改为真，后续不再展开得到的(重复)状态
        }
        p = p->next;//可见RGNode的next表用来存哈希值相同的所有状态？说next表不太好，其实是通过next指针构成了哈希表中每个位置上的链表
    }

    //5.加入rgnode哈希表
    /*非重复节点才会加入哈希表*/
    addRGNode(newnode);
    return newnode;
}

RGNode *RG::RGcreatenode2(RGNode *curnode, int tranxnum, bool &exist) {

    RGNode *newnode = new RGNode;

    Transition *firingTanx = &ptnet->transition[tranxnum];
    vector<SArc>::iterator iterpre = firingTanx->producer.begin();
    vector<SArc>::iterator preend = firingTanx->producer.end();

    vector<SArc>::iterator iterpost = firingTanx->consumer.begin();
    vector<SArc>::iterator postend = firingTanx->consumer.end();

    memcpy(newnode->marking, curnode->marking, sizeof(Mark) * RGNodelength);

    //1.1 计算前继节点的token值；前继库所的token值=当前前继节点的token值-weight
    for (iterpre; iterpre != preend; iterpre++) {
        newnode->marking[iterpre->idx] = newnode->marking[iterpre->idx] - iterpre->weight;
    }

    //1.2 计算后继结点的token值；后继结点的token值=当前后继结点的token值+weight
    for (iterpost; iterpost != postend; iterpost++) {
        //判断数据类型溢出
        unsigned short max = SHORTMAX;
        if (max - newnode->marking[iterpost->idx] > iterpost->weight)
            newnode->marking[iterpost->idx] = newnode->marking[iterpost->idx] + iterpost->weight;
        else {
            delete newnode;
            return NULL;
        }
    }


    //3.判断是否已存在该节点
    index_t hashvalue = getHashIndex(newnode);
    bool repeated;
    RGNode *p = rgnode[hashvalue];

    //3.1遍历相同哈希值的状态节点，依次比较每一位
    while (p != NULL) {
        repeated = true;
        //比较每一位
        for (int i = 0; i < RGNodelength; i++) {
            if (newnode->marking[i] != p->marking[i]) {
                repeated = false;
                break;
            }
        }
        if (repeated) {
            exist = true;
            delete newnode;
            //MallocExtension::instance()->ReleaseFreeMemory();
            return p;
        }
        p = p->next;
    }

    //5.加入rgnode哈希表
//    addRGNode(newnode);
    return newnode;
}

//一次性生成全部状态空间
/*一个这么简单的函数就能生成所有状态空间！？*/
/*通常的逻辑是首先遍历所有状态(节点)，对于每个状态遍历所有变迁
 *这里直观地说，是从一个状态入手，遍历所有变迁：发生使能变迁得到后继状态，对于后继状态采用同样的逻辑展开。属于DFS*/
void RG::Generate(RGNode *node) {
    for(int i=0;i<ptnet->transitioncount;++i) {
        if(node->isFirable(ptnet->transition[i])) {
            bool exist = false;
            RGNode *nextnode = RGcreatenode(node, i, exist);
            if (!exist) {
                Generate(nextnode);
            }
        }
    }
}

//void RG::printRGNode(RGNode *node) {
//    outRG << "(";
//
//    for (int i = 0; i < RGNodelength; i++) {
//        outRG << node->marking[i] << ",";
//        cout << node->marking[i] << " ";
//    }
//    cout << endl;
//    outRG << ")[>";
///*
//    index_t *isFirable;
//    NUM_t firecount = 0;
//    getFireableTranx(node,&isFirable,firecount);
//    int fireT;
//    for(fireT=0; fireT<firecount; fireT++)
//    {
//        int tidx = isFirable[fireT];
//        outRG<<ptnet->transition[tidx].id<<" ";
//    }
//    outRG<<endl;
//    if(firecount > 0)
//        delete [] isFirable;*/
//}

/*析构函数，释放空间*/
RG::~RG() {
    int i = 0;
    for (i; i < RGTABLE_SIZE; i++) {
        if (rgnode[i] != NULL) {
            RGNode *p = rgnode[i];
            RGNode *q;
            while (p) {
                q = p->next;
                delete p;
                p = q;
            }
        }
    }
    delete [] rgnode;

    MallocExtension::instance()->ReleaseFreeMemory();
}

/****************************BitRG*****************************/
/*构造函数*/
BitRG::BitRG(Petri *pt) {
    ptnet = pt;
    rgnode = new BitRGNode *[RGTABLE_SIZE];
    for (int i = 0; i < RGTABLE_SIZE; i++) {
        rgnode[i] = NULL;
    }
    initnode = NULL;
    hash_conflict_times = 0;
    nodecount = 0;
    if (NUPN) {
        RGNodelength = 0;
        for (int i = 0; i < pt->unitcount; i++) {
            RGNodelength += pt->unittable[i].mark_length;
        }
    } else if (SAFE) {
        RGNodelength = pt->placecount;
    } else if (PINVAR) {
        RGNodelength = 0;
        for (int i = 0; i < pt->placecount; i++) {
            if(pt->pinvarExtra[i].significant)
                RGNodelength += pt->pinvarExtra[i].length;
        }
    } else if (LONGBITPLACE) {
        RGNodelength = 32*placecount;
    }

    int transcount = ptnet->transitioncount;

    outRG.open("ReachabilityGraph.txt", ios::out);
}


index_t BitRG::getHashIndex(BitRGNode *mark) {
    //计算哈希值
    index_t hashvalue = mark->Hash();
//    index_t size = RGTABLE_SIZE - 1;
    hashvalue = hashvalue % RGTABLE_SIZE;
    return hashvalue;
}

/*void BitRG::addRGNode(BitRGNode *mark)
 * function: 根据mark的哈希值将mark放进rgnode哈希表中
 * in: mark，待加入的状态节点
 * out:
 * */
void BitRG::addRGNode(BitRGNode *mark) {
    //计算哈希值
    //printRGNode(mark);
    index_t hashvalue = getHashIndex(mark);

    //计算哈希冲突次数
    if (rgnode[hashvalue] != NULL)
        hash_conflict_times++;

    nodecount++;

    //加入rgnode哈希表中,头插法
    mark->next = rgnode[hashvalue];
    rgnode[hashvalue] = mark;
//    cout<<"NODE-COUNT: "<<nodecount<<endl;
#ifdef DEBUG
    mark->printMarking(ptnet->placecount);
    printRGNode(mark);
#endif
}

//void BitRG::getFireableTranx(BitRGNode *curnode,set<index_t> &fireset) {
//
//    //计算当前状态的可发生变迁；
//    bool firable;
//    NUM_t tlength = ptnet->transitioncount;
//    Transition *tranx;
//
//    //遍历每一个变迁
//    for (index_t j = 0; j < tlength; j++) {
//        //对于第j个变迁
//        tranx = &ptnet->transition[j];
//        firable = true;
//
//        //遍历第j个变迁的所有前继库所
//        vector<SArc>::iterator iterpre = tranx->producer.begin();
//        vector<SArc>::iterator preend = tranx->producer.end();
//
//        //遍历ptnet.transition[j]的所有前继库所，看其token值是否大于weight
//        for (iterpre; iterpre != preend; iterpre++) {
//            if (NUPN) {
//                if (!curnode->readPlace(iterpre->idx)) {
//                    firable = false;
//                    break;
//                }
//            } else if (SAFE) {
//                int unit = iterpre->idx / (sizeof(myuint) * 8);
//                int offset = iterpre->idx % (sizeof(myuint) * 8);
//                if (curnode->marking[unit].test0(offset)) {
//                    firable = false;
//                    break;
//                }
//            } else if(PINVAR || LONGBITPLACE) {
//                if(curnode->readPlace(iterpre->idx)<iterpre->weight) {
//                    firable = false;
//                    break;
//                }
//            }
//        }
//
//        //判断是否能发生，若能发生，加入当前状态的可发生数组中
//        if (firable)
//            fireset.insert(j);
//    }
//}

/*void RG::RGinitialnode()
 * function:计算初始状态；分为三步：1.计算（marking），2.计算初始状态的可发生变迁，
 * 3.将当前状态加入到rgnode哈希表中
 * in:
 * out:
 * */

BitRGNode *BitRG::RGinitialnode() {
    BitRGNode *rg = new BitRGNode;

    //计算状态
    if (NUPN) {
        for (index_t i = 0; i < placecount; i++) {
            if(ptnet->place[i].initialMarking>0) {
                rg->writePlace(i);
            }
        }
    }
    else if (SAFE) {
        for (int i = 0; i < placecount; i++) {
            int unit = i / (sizeof(myuint) * 8);
            int offset = i % (sizeof(myuint) * 8);
            if (ptnet->place[i].initialMarking == 1) {
                rg->marking[unit].set(offset);
            } else {
                rg->marking[unit].reset(offset);
            }
        }
    }
    else if (PINVAR) {
        for (index_t i = 0; i < placecount; i++) {
            if(ptnet->pinvarExtra[i].significant) {
                rg->writePlace(i,ptnet->place[i].initialMarking);
            }
        }
    }
    else if (LONGBITPLACE) {
        for (index_t i = 0; i < placecount; i++) {
            rg->writePlace(i,ptnet->place[i].initialMarking);
        }
    }

    //将当前状态加入到rgnode哈希表中
    initnode = rg;
//    getFireableTranx(initnode,initnode->fireset);
    addRGNode(rg);
    MallocExtension::instance()->ReleaseFreeMemory();
    return rg;
}

/*RGNode *RG::RGcreatenode(RGNode *curnode, int tranxnum, bool &exist)
 * function: 根据当前节点rg, 和可发生变迁，创建新的状态节点；
 * 分为5步：1.计算状态值，2.判断是否无界，3.判断是否已存在该节点，4.计算可发生变迁，5.加入rgnode哈希表中
 * in:curnode,当前节点； tranxnum,transition表中第tranxnum个变迁
 * out:新加入节点的地址
 * */

BitRGNode *BitRG::RGcreatenode(BitRGNode *curnode, int tranxnum, bool &exist) {

    BitRGNode *newnode = new BitRGNode;
    //printRGNode(curnode);
    Transition *firingTanx = &ptnet->transition[tranxnum];
    vector<SArc>::iterator iterpre = firingTanx->producer.begin();
    vector<SArc>::iterator preend = firingTanx->producer.end();

    vector<SArc>::iterator iterpost = firingTanx->consumer.begin();
    vector<SArc>::iterator postend = firingTanx->consumer.end();

    if (NUPN) {
        memcpy(newnode->marking, curnode->marking, sizeof(myuint) * FIELDCOUNT);
        for (iterpre; iterpre != preend; iterpre++) {
            newnode->clearPlace(iterpre->idx);
        }

        for (iterpost; iterpost != postend; iterpost++) {
            newnode->writePlace(iterpost->idx);
        }

        //判断是否已经存在该节点
        index_t hashvalue = getHashIndex(newnode);

        bool repeated;
        BitRGNode *p = rgnode[hashvalue];
        while (p != NULL) {
            repeated = true;
            index_t i = 0;
            for (i; i < FIELDCOUNT; i++) {
                unsigned int equp;
                unsigned int equnewnode;
                memcpy(&equp, &p->marking[i], sizeof(unsigned int));
                memcpy(&equnewnode, &newnode->marking[i], sizeof(unsigned int));
                if (equp != equnewnode) {
                    repeated = false;
                    break;
                }
            }

            if (repeated) {
                exist = true;
                delete newnode;
                return p;
            }
            p = p->next;
        }

        //没有重复
        addRGNode(newnode);
    } else if (SAFE) {
        memcpy(newnode->marking, curnode->marking, sizeof(myuint) * FIELDCOUNT);

        int unit;
        int offset;
        for (iterpre; iterpre != preend; iterpre++) {
            unit = iterpre->idx / (sizeof(myuint) * 8);
            offset = iterpre->idx % (sizeof(myuint) * 8);
            newnode->marking[unit].reset(offset);
        }

        for (iterpost; iterpost != postend; iterpost++) {
            unit = iterpost->idx / (sizeof(myuint) * 8);
            offset = iterpost->idx % (sizeof(myuint) * 8);
            newnode->marking[unit].set(offset);
        }

        index_t hashvalue = getHashIndex(newnode);

        bool repeated;
        BitRGNode *p = rgnode[hashvalue];
        while (p != NULL) {
            repeated = true;
            index_t i = 0;
            for (i; i < FIELDCOUNT; i++) {
                unsigned int equp;
                unsigned int equnewnode;
                memcpy(&equp, &p->marking[i], sizeof(unsigned int));
                memcpy(&equnewnode, &newnode->marking[i], sizeof(unsigned int));
                if (equp != equnewnode) {
                    repeated = false;
                    break;
                }
            }

            if (repeated) {
                exist = true;
                delete newnode;
                return p;
            }
            p = p->next;
        }

        //没有重复
        addRGNode(newnode);
    }
    else if (PINVAR) {
        memcpy(newnode->marking,curnode->marking,sizeof(myuint)*FIELDCOUNT);
        for(iterpre;iterpre!=preend;++iterpre) {
            if(ptnet->pinvarExtra[iterpre->idx].significant) {
                index_t remain = newnode->readPlace(iterpre->idx) - iterpre->weight;
                newnode->writePlace(iterpre->idx,remain);
            }
        }
        for(iterpost;iterpost!=postend;++iterpost) {
            if(ptnet->pinvarExtra[iterpost->idx].significant) {
                index_t newtoken = newnode->readPlace(iterpost->idx) + iterpost->weight;
                newnode->writePlace(iterpost->idx,newtoken);
            }
        }

        index_t hashvalue = getHashIndex(newnode);

        bool repeated;
        BitRGNode *p = rgnode[hashvalue];
        while(p!=NULL) {
            repeated = true;
            index_t i=0;
            for(i=0;i<FIELDCOUNT;++i) {
                unsigned int equp;
                unsigned int equnewnode;
                memcpy(&equp, &p->marking[i], sizeof(unsigned int));
                memcpy(&equnewnode, &newnode->marking[i], sizeof(unsigned int));
                if(equp != equnewnode) {
                    repeated = false;
                    break;
                }
            }
            if(repeated) {
                exist = true;
                delete newnode;
                return p;
            }
            p=p->next;
        }
        addRGNode(newnode);
    }
    else if(LONGBITPLACE) {
        memcpy(newnode->marking,curnode->marking,sizeof(myuint)*FIELDCOUNT);
        for(iterpre;iterpre!=preend;++iterpre) {
            index_t remain = newnode->readPlace(iterpre->idx) - iterpre->weight;
            newnode->writePlace(iterpre->idx,remain);
        }
        for(iterpost;iterpost!=postend;++iterpost) {
            index_t newtoken = newnode->readPlace(iterpost->idx) + iterpost->weight;
            newnode->writePlace(iterpost->idx,newtoken);
        }

        index_t hashvalue = getHashIndex(newnode);

        bool repeated;
        BitRGNode *p = rgnode[hashvalue];
        while(p!=NULL) {
            repeated = true;
            index_t i=0;
            for(i=0;i<FIELDCOUNT;++i) {
                unsigned int equp;
                unsigned int equnewnode;
                memcpy(&equp, &p->marking[i], sizeof(unsigned int));
                memcpy(&equnewnode, &newnode->marking[i], sizeof(unsigned int));
                if(equp != equnewnode) {
                    repeated = false;
                    break;
                }
            }
            if(repeated) {
                exist = true;
                delete newnode;
                return p;
            }
            p=p->next;
        }
        addRGNode(newnode);
    }
    MallocExtension::instance()->ReleaseFreeMemory();
    return newnode;
}

BitRGNode *BitRG::RGcreatenode2(BitRGNode *curnode, int tranxnum, bool &exist) {

    BitRGNode *newnode = new BitRGNode;
    //printRGNode(curnode);
    Transition *firingTanx = &ptnet->transition[tranxnum];
    vector<SArc>::iterator iterpre = firingTanx->producer.begin();
    vector<SArc>::iterator preend = firingTanx->producer.end();

    vector<SArc>::iterator iterpost = firingTanx->consumer.begin();
    vector<SArc>::iterator postend = firingTanx->consumer.end();

    if (NUPN) {
        memcpy(newnode->marking, curnode->marking, sizeof(myuint) * FIELDCOUNT);
        for (iterpre; iterpre != preend; iterpre++) {
            newnode->clearPlace(iterpre->idx);
        }

        for (iterpost; iterpost != postend; iterpost++) {
            newnode->writePlace(iterpost->idx);
        }

        //判断是否已经存在该节点
        index_t hashvalue = getHashIndex(newnode);

        bool repeated;
        BitRGNode *p = rgnode[hashvalue];
        while (p != NULL) {
            repeated = true;
            index_t i = 0;
            for (i; i < FIELDCOUNT; i++) {
                unsigned int equp;
                unsigned int equnewnode;
                memcpy(&equp, &p->marking[i], sizeof(unsigned int));
                memcpy(&equnewnode, &newnode->marking[i], sizeof(unsigned int));
                if (equp != equnewnode) {
                    repeated = false;
                    break;
                }
            }

            if (repeated) {
                exist = true;
                delete newnode;
                return p;
            }
            p = p->next;
        }

        //没有重复
//        addRGNode(newnode);
    } else if (SAFE) {
        memcpy(newnode->marking, curnode->marking, sizeof(myuint) * FIELDCOUNT);

        int unit;
        int offset;
        for (iterpre; iterpre != preend; iterpre++) {
            unit = iterpre->idx / (sizeof(myuint) * 8);
            offset = iterpre->idx % (sizeof(myuint) * 8);
            newnode->marking[unit].reset(offset);
        }

        for (iterpost; iterpost != postend; iterpost++) {
            unit = iterpost->idx / (sizeof(myuint) * 8);
            offset = iterpost->idx % (sizeof(myuint) * 8);
            newnode->marking[unit].set(offset);
        }

        index_t hashvalue = getHashIndex(newnode);

        bool repeated;
        BitRGNode *p = rgnode[hashvalue];
        while (p != NULL) {
            repeated = true;
            index_t i = 0;
            for (i; i < FIELDCOUNT; i++) {
                unsigned int equp;
                unsigned int equnewnode;
                memcpy(&equp, &p->marking[i], sizeof(unsigned int));
                memcpy(&equnewnode, &newnode->marking[i], sizeof(unsigned int));
                if (equp != equnewnode) {
                    repeated = false;
                    break;
                }
            }

            if (repeated) {
                exist = true;
                delete newnode;
                return p;
            }
            p = p->next;
        }

        //没有重复
//        addRGNode(newnode);
    } else if (PINVAR) {
        memcpy(newnode->marking,curnode->marking,sizeof(myuint)*FIELDCOUNT);
        for(iterpre;iterpre!=preend;++iterpre) {
            if(ptnet->pinvarExtra[iterpre->idx].significant) {
                index_t remain = newnode->readPlace(iterpre->idx) - iterpre->weight;
                newnode->writePlace(iterpre->idx,remain);
            }
        }
        for(iterpost;iterpost!=postend;++iterpost) {
            if(ptnet->pinvarExtra[iterpost->idx].significant) {
                index_t newtoken = newnode->readPlace(iterpost->idx) + iterpost->weight;
                newnode->writePlace(iterpost->idx,newtoken);
            }
        }

        index_t hashvalue = getHashIndex(newnode);

        bool repeated;
        BitRGNode *p = rgnode[hashvalue];
        while(p!=NULL) {
            repeated = true;
            index_t i=0;
            for(i=0;i<FIELDCOUNT;++i) {
                unsigned int equp;
                unsigned int equnewnode;
                memcpy(&equp, &p->marking[i], sizeof(unsigned int));
                memcpy(&equnewnode, &newnode->marking[i], sizeof(unsigned int));
                if(equp != equnewnode) {
                    repeated = false;
                    break;
                }
            }
            if(repeated) {
                exist = true;
                delete newnode;
                return p;
            }
            p=p->next;
        }
        //addRGNode(newnode);
    }
    else if(LONGBITPLACE) {
        memcpy(newnode->marking,curnode->marking,sizeof(myuint)*FIELDCOUNT);
        for(iterpre;iterpre!=preend;++iterpre) {
            index_t remain = newnode->readPlace(iterpre->idx) - iterpre->weight;
            newnode->writePlace(iterpre->idx,remain);
        }
        for(iterpost;iterpost!=postend;++iterpost) {
            index_t newtoken = newnode->readPlace(iterpost->idx) + iterpost->weight;
            newnode->writePlace(iterpost->idx,newtoken);
        }

        index_t hashvalue = getHashIndex(newnode);

        bool repeated;
        BitRGNode *p = rgnode[hashvalue];
        while(p!=NULL) {
            repeated = true;
            index_t i=0;
            for(i=0;i<FIELDCOUNT;++i) {
                unsigned int equp;
                unsigned int equnewnode;
                memcpy(&equp, &p->marking[i], sizeof(unsigned int));
                memcpy(&equnewnode, &newnode->marking[i], sizeof(unsigned int));
                if(equp != equnewnode) {
                    repeated = false;
                    break;
                }
            }
            if(repeated) {
                exist = true;
                delete newnode;
                return p;
            }
            p=p->next;
        }
        //addRGNode(newnode);
    }
    return newnode;
}

void BitRG::Generate(BitRGNode *node) {
    for(int i=0;i<ptnet->transitioncount;++i) {
        if(node->isFirable(ptnet->transition[i])) {
            bool exist = false;
            BitRGNode *nextnode = RGcreatenode(node,i,exist);
            if(!exist) {
                Generate(nextnode);
            }
        }
    }
}

void ReachabilityGraph::printNodes() {
    set<RGNode>::iterator it;
    for (it = reachabilitySet.begin(); it != reachabilitySet.end(); it++) {
        it->printMarking();
    }
}