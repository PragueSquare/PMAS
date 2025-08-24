//
// Created by 10296 on 2023/4/2.
//

#include <iostream>
#include <fstream>

#include "PetriNet.h"

using namespace std;
using namespace tinyxml2;
/*网元素*/
bool Transition::operator < (const Transition& other) const {
    // 基于transition的唯一标识进行比较
    return id < other.id;
}


/*PN*/
PetriNet::PetriNet() {
    places = nullptr;
    transitions = nullptr;
    arcs = nullptr;

    placeCount = 0;
    transitionCount = 0;
    arcCount = 0;
}

PetriNet::~PetriNet() {
//    delete places;
//    delete transitions;
//    delete arcs;
    delete [] places;
    delete [] transitions;
    delete [] arcs;
}



index_t PetriNet::getIndex(string id, bool &isPlace) {
    map<string, index_t>::iterator it;
    it = placeMap.find(id);
    if (it != placeMap.end()) {
        isPlace = true;
        return it->second;
    } else {
        it = transitionMap.find(id);
        if (it != transitionMap.end()) {
            isPlace = false;
            return it->second;
        }
    }
    return INDEX_ERROR;
}

index_t PetriNet::getPIndex(string pid) {
    map<string, index_t>::iterator it;
    it = placeMap.find(pid);
    if (it != placeMap.end()) {
        return it->second;
    } else {
        return INDEX_ERROR;
    }
}

index_t PetriNet::getTIndex(string tid) {
    map<string, index_t>::iterator it;
    it = transitionMap.find(tid);
    if (it != transitionMap.end()) {
        return it->second;
    } else {
        return INDEX_ERROR;
    }
}

void PetriNet::readPNML(char *fileName) {
    XMLDocument *doc = new XMLDocument(fileName);
    /*文件载入有误*/
    if (doc->LoadFile(fileName) != 0) {//LoadFile: Returns XML_SUCCESS (0) on success, or an errorID.
        cerr << doc->ErrorStr() << endl;
    }

    XMLElement *root = doc->RootElement();
    /*根节点为空*/
    if (root == nullptr) {
        cerr << "Failed to load the file: no root element!" << endl;
        doc->Clear();
    }

    XMLElement *net = root->FirstChildElement("net");
    XMLElement *page = net->FirstChildElement("page");

    /*首先获取Petri网中元素个数，为数组分配空间*/
    while (page) {
        XMLElement *pnElement = page->FirstChildElement();
        while (pnElement) {
            string value = pnElement->Value();
            if (value == "place") {
                ++placeCount;
            } else if (value == "transition") {
                ++transitionCount;
            } else if (value == "arc") {//这里暂时采用比较严谨的处理方式
                ++arcCount;
            }
            pnElement = pnElement->NextSiblingElement();
        }
        page = page->NextSiblingElement();
    }

    places = new Place[placeCount];
    transitions = new Transition[transitionCount];
    arcs = new Arc[arcCount];

    /*给全局变量赋值*/
    MARKING_LENGTH = placeCount;

    cout << "PlaceCount = " << placeCount << endl;
    cout << "TCount = " << transitionCount << endl;
    cout << "ACount = " << arcCount << endl;

    /*Petri网元素(在表中的)索引*/
    index_t pIndex = 0;
    index_t tIndex = 0;
    index_t aIndex = 0;

    page = net->FirstChildElement("page");
    while (page) {
        XMLElement *pnElement = page->FirstChildElement();
        while (pnElement) {
            string value = pnElement->Value();

            //库所
            //<place id="?">[<initialMarking><text>?</text></initialMarking>]<name><text>?</text></name></place>
            //再设置一个属性表示库所所属agent？每个agent拥有一组索引范围内的库所。更简单的方法是设置一个元素，直接指出来这个对应关系。
            if (value == "place") {
                Place &p = places[pIndex];
                const XMLAttribute *id = pnElement->FirstAttribute();
                p.id = id->Value();
                XMLElement *initialMarking = pnElement->FirstChildElement("initialMarking");
                if (!initialMarking) {
                    p.initialMarking = false;
                } else {
                    /*此时text中token数只能为1*/
                    p.initialMarking = true;
                }
                placeMap.insert(pair<string, index_t>(p.id, pIndex));
                ++pIndex;
            }
            //agent对应的库所。每个agent拥有一组索引范围内的库所。比较简单的方法是设置一个元素，直接指出来这个对应关系。
            //<agent_Places id="?">[<startingIndex><text>?</text></startingIndex>]<endingIndex><text>?</text></endingIndex></agent_Places>
            else if (value == "agent_Places") {
                const XMLAttribute *id = pnElement->FirstAttribute();
                string agentId= id->Value();
                index_t startingIndex = stoi(pnElement->FirstChildElement()->Value());
                index_t endingIndex = stoi(pnElement->LastChildElement()->Value());
                agent_Places.insert(pair<string, pair<index_t, index_t>>(agentId, pair<index_t, index_t>(startingIndex, endingIndex)));
                ++agentCount;
            }
            //变迁
            //<transition id="?"><name><text>?</text></name></transition>
            else if (value == "transition") {
                Transition &t = transitions[tIndex];
                const XMLAttribute *id = pnElement->FirstAttribute();
                t.id = id->Value();
                transitionMap.insert(pair<string, index_t>(t.id, tIndex));
                ++tIndex;
            }
            //弧
            //<arc id="?" source="?" target="?"/>
            else if (value == "arc") {
                Arc &a = arcs[aIndex];
                const XMLAttribute *attr = pnElement->FirstAttribute();
                a.id = attr->Value();
                attr = attr->Next();
                a.sourceId = attr->Value();
                attr = attr->Next();
                a.targetId = attr->Value();
                ++aIndex;
            }

            pnElement = pnElement->NextSiblingElement();
        }

        page = page->NextSiblingElement();
    }


    bool isP2t;
    for (int i = 0; i < arcCount; ++i) {
        index_t sourceIdx = getIndex(arcs[i].sourceId, isP2t);
        if (sourceIdx != INDEX_ERROR) {
            arcs[i].isP2t = isP2t;
            arcs[i].sourceIdx = sourceIdx;
            if (isP2t) {
                index_t targetIdx = getTIndex(arcs[i].targetId);
                if (targetIdx != INDEX_ERROR) {
                    arcs[i].targetIdx = targetIdx;
                    places[sourceIdx].postSet.push_back(targetIdx);
                    transitions[targetIdx].preSet.push_back(sourceIdx);
                }
            } else {
                index_t targetIdx = getPIndex(arcs[i].targetId);
                if (targetIdx != INDEX_ERROR) {
                    arcs[i].targetIdx = targetIdx;
                    transitions[sourceIdx].postSet.push_back(targetIdx);
                    places[targetIdx].preSet.push_back(sourceIdx);
                }
            }
        }
    }

    /*释放内存*/
    delete doc;

}

void PetriNet::printPlaces() {
    ofstream outPlaces("C:/Users/10296/Documents/LTLK/Benchmark/places.txt", ios::out);
    outPlaces << "Place total is " << placeCount << endl;
    for (int i = 0; i < placeCount; ++i) {
        const Place &p = places[i];
        outPlaces << endl << i << endl;
        outPlaces << "id: " << p.id << endl;
        outPlaces << "initialMarking: " << p.initialMarking << endl;
        outPlaces << "preSet: ";
        for (int j = 0; j < p.preSet.size(); ++j) {//写到这里感觉preSet还需要用vector来存储吗？
            outPlaces << p.preSet[j] << " ";
        }
        outPlaces << endl;
        outPlaces << "postSet: ";
        for (int j = 0; j < p.postSet.size(); ++j) {//同样，postSet还需要用vector来存储吗？
            outPlaces << p.postSet[j] << " ";
        }
        outPlaces << endl;
    }
}

void PetriNet::printTransitions() {
    ofstream outPlaces("C:/Users/10296/Documents/LTLK/Benchmark/transitions.txt", ios::out);
    outPlaces << "Transition total is " << transitionCount << endl;
    for (int i = 0; i < transitionCount; ++i) {
        const Transition &t = transitions[i];
        outPlaces << endl << i << endl;
        outPlaces << "id: " << t.id << endl;
        outPlaces << "preSet: ";
        for (int j = 0; j < t.preSet.size(); ++j) {//写到这里感觉preSet还需要用vector来存储吗？
            outPlaces << t.preSet[j] << " ";
        }
        outPlaces << endl;
        outPlaces << "postSet: ";
        for (int j = 0; j < t.postSet.size(); ++j) {//同样，postSet还需要用vector来存储吗？
            outPlaces << t.postSet[j] << " ";
        }
        outPlaces << endl;
    }
}

void PetriNet::printArcs() {
    ofstream outPlaces("C:/Users/10296/Documents/LTLK/Benchmark/arcs.txt", ios::out);
    outPlaces << "Arc total is " << arcCount << endl;
    for (int i = 0; i < arcCount; ++i) {
        const Arc &a = arcs[i];
        outPlaces << endl << i << endl;
        outPlaces << "id: " << a.id << endl;
        outPlaces << "source is " << a.sourceId << "(" << a.sourceIdx << ") and target is " << a.targetId << "(" << a.targetIdx << ")" << endl;
    }
}

void Petri::computeUnitMarkLen() {
    index_t i = 0;
    index_t temp_len = 0;

    unittable[0].mark_sp = 0;
    unittable[0].mark_length = ceil(log2(unittable[i].size + 1));
    temp_len = unittable[0].mark_sp + unittable[0].mark_length;

    for (i = 1; i < unitcount; i++) {
        unittable[i].mark_sp = temp_len;
        unittable[i].mark_length = ceil(log2(unittable[i].size + 1));
        temp_len = temp_len + unittable[i].mark_length;
    }

    //compute every place's patterns
    for(int i=0;i<placecount;++i) {
        NUPN_extra &pe = placeExtra[i];
        const Unit &uu = unittable[place[i].myunit];
        pe.intnum = uu.mark_sp / 32;
        pe.intoffset = uu.mark_sp % 32;
        if(pe.intoffset+uu.mark_length > 32)
            pe.cutoff = true;
        pe.low_read_mask = (((unsigned int)1<<uu.mark_length)-1) << pe.intoffset;
        pe.low_zero_mask = ~(pe.low_read_mask);
        pe.low_write_mask = (place[i].myoffset+1) << pe.intoffset;

        if(pe.cutoff) {
            pe.high_read_mask = (((unsigned int)1<<uu.mark_length)-1) >> (32-pe.intoffset);
            pe.high_zero_mask = ~(pe.high_read_mask);
            pe.high_write_mask = (place[i].myoffset+1) >> (32-pe.intoffset);
        }
    }
}


//判断当前网是否为SAFE网
void Petri::judgeSAFE() {
    if (NUPN || LONGBITPLACE) {
        SAFE = false;
        return;
    }
    char filename[] = "GenericPropertiesVerdict.xml";

    for (int i = 0; i < arccount; ++i) {
        if (arc[i].weight > 1) {
            SAFE = false;
            return;
        }
    }

    ifstream infile(filename, ios::in);
    if (!infile) {
        SAFE = false;
        return;
    }

    TiXmlDocument *mydoc = new TiXmlDocument(filename);
    if (!mydoc->LoadFile()) {
        cerr << mydoc->ErrorDesc() << endl;
    }

    //获得根元素
    TiXmlElement *root = mydoc->RootElement();
    if (root == NULL) {
        cerr << "Failed to load file: no root element!" << endl;
        mydoc->Clear();
    }

    TiXmlElement *verdict = root->FirstChildElement("verdict");
    while (verdict) {
        TiXmlAttribute *attr = verdict->FirstAttribute();
        attr = attr->Next();
        string value = attr->Value();
        if (value == "SAFE") {
            attr = attr->Next();
            string isafe = attr->Value();
            if (isafe == "true") {
                SAFE = true;
            } else {
                SAFE = false;
            }
            return;
        }
        verdict = verdict->NextSiblingElement();
    }
}

void Petri::checkarc() {
    for (int i = 0; i < arccount; i++) {
        if (arc[i].isp2t)  //place->transition
        {
            if (place[arc[i].source_idx].id != arc[i].source_id) {
                cerr << "Error! Arc Check Failed @" << arc[i].source_id << endl;
                exit(-1);
            }

            if (transition[arc[i].target_idx].id != arc[i].target_id) {
                cerr << "Error! Arc Check Failed @" << arc[i].target_id << endl;
                exit(-1);
            }
        } else {
            if (transition[arc[i].source_idx].id != arc[i].source_id) {
                cerr << "Error! Arc Check Failed @" << arc[i].source_id << endl;
                exit(-1);
            }

            if (place[arc[i].target_idx].id != arc[i].target_id) {
                cerr << "Error! Arc Check Failed @" << arc[i].target_id << endl;
                exit(-1);
            }
        }
    }
//    cout << "Arc Check Passed! ^_^" << endl;
    delete [] arc;
}

/*void printPlace();
 * function:按以下格式打印出所有的库所：
 * Total places：
 *
 * id：
 * index:
 * hashvalue:
 * initialMarking:
 * producer:
 * consumer:
id:p19
index:0
hashvalue:0
initialMarking0
producer:t21
consumer:t13

 * */
void Petri::printPlace() {
    ofstream outplace("places.txt", ios::out);
    outplace << "Total places：" << placecount << endl;

    int i;
    for (i = 0; i < placecount; i++) {
        const Place &p = place[i];//设置为const是为了防止改变变量值
        const NUPN_extra &pe = placeExtra[i];
        outplace << endl;
        outplace << i << endl;
        outplace << "id:" << p.id << endl;//p不是指针吗？？？
        outplace << "initialMarking:" << p.initialMarking << endl;
        if(NUPN) {
            outplace << "myUnit:" << p.myunit << endl;
            outplace << "myOffset:" << p.myoffset << endl;
            outplace << "cutoff:" << (pe.cutoff?"TRUE":"FALSE") << endl;
            outplace << "intnum:" << pe.intnum << endl;
            outplace << "intoffset:" << pe.intoffset << endl;
            outplace << "low_read_mask:" <<hex<< pe.low_read_mask << endl;
            outplace << "low_zero_mask:" <<hex<< pe.low_zero_mask << endl;
            outplace << "low_write_mask:" <<hex<< pe.low_write_mask << endl;
            if(pe.cutoff) {
                outplace << "high_read_mask:" <<hex<< pe.high_read_mask << endl;
                outplace << "high_zero_mask:" <<hex<< pe.high_zero_mask << endl;
                outplace << "high_write_mask:" <<hex<< pe.high_write_mask << endl;
            }
        }
        outplace << "producer:";
        vector<SArc>::const_iterator iterp;
        for (iterp = p.producer.begin(); iterp != p.producer.end(); iterp++) {
            outplace << transition[iterp->idx].id << " ";
        }
        outplace << endl;
        outplace << "consumer:";

        vector<SArc>::const_iterator iterc;
        for (iterc = p.consumer.begin(); iterc != p.consumer.end(); iterc++) {
            outplace << transition[iterc->idx].id << " ";
        }
        outplace << endl;
    }
}

/*void printTransition()
 * function:打印出所有的变迁信息
 * 打印格式：
 * Total Transitions：
 *
 * id:
 * index:
 * hashvalue:
 * producer:
 * consumer:
 * */
void Petri::printTransition() {
    ofstream outTransition("transition.txt", ios::out);
    outTransition << "Total transitions:" << transitioncount << endl;

    int i;
    for (i = 0; i < transitioncount; i++) {
        Transition &t = transition[i];
        outTransition << endl;
        outTransition << i << endl;
        outTransition << "id:" << t.id << endl;

        outTransition << "producer:";
        vector<SArc>::iterator iterp;
        for (iterp = t.producer.begin(); iterp != t.producer.end(); iterp++) {
            outTransition << "(" << iterp->weight << "," << place[iterp->idx].id << ") ";
        }
        outTransition << endl;
        outTransition << "consumer:";

        vector<SArc>::iterator iterc;
        for (iterc = t.consumer.begin(); iterc != t.consumer.end(); iterc++) {
            outTransition << "(" << iterc->weight << "," << place[iterc->idx].id << ") ";
        }
        outTransition << endl;
    }

}

void Petri::printGraph() {
    ofstream outGraph("PetriNetGraph.dot", ios::out);
    outGraph << "digraph PetriNet{" << endl;
    //先定义库所
    outGraph << '\t' << "rankdir=LR" << endl;
    index_t i = 0;
    for (i = 0; i < placecount; i++) {
        outGraph << '\t' << place[i].id << " [shape=circle]" << endl;
    }

    //再定义变迁
    for (i = 0; i < transitioncount; i++) {
        outGraph << '\t' << transition[i].id << " [shape=box]" << endl;
    }

    outGraph << endl;

    //打印边关系
    for (i = 0; i < arccount; i++) {
        outGraph << '\t' << arc[i].source_id << "->" << arc[i].target_id << " [label=\"" << arc[i].weight << "\"]"<< endl;
    }
    outGraph << "}" << endl;
    string command = "dot -Tpng PetriNetGraph.dot -o PetriNetGraph.png";
    system(command.c_str());
}

void Petri::printUnit() {
    index_t i = 0;
    ofstream outUnit("unit.txt", ios::out);

    outUnit << "单元总数：" << unitcount << endl;
    outUnit << endl;
    for (i; i < unitcount; i++) {
        outUnit << "id: " << unittable[i].uid << endl;
        outUnit << "size: " << unittable[i].size << endl;
        outUnit << "Mark_Length: " << unittable[i].mark_length << endl;
        outUnit << "mark_sp: " << unittable[i].mark_sp << endl;
        outUnit << "startpos: " << unittable[i].startpos << endl;
        outUnit << endl;
    }
}

void Petri::printTransition2CSV() {
    ofstream outTransition("transition.csv", ios::out);

    int i;
    for (i = 0; i < transitioncount; i++) {
        Transition &t = transition[i];
        outTransition << t.id << ",";

        vector<SArc>::iterator iterp;
        for (iterp = t.producer.begin(); iterp != t.producer.end(); iterp++) {
            outTransition <<place[iterp->idx].id << ",";
        }
        outTransition << "XXX,";
        vector<SArc>::iterator iterc;
        for (iterc = t.consumer.begin(); iterc != t.consumer.end(); iterc++) {
            outTransition << place[iterc->idx].id << ",";
        }
        outTransition << endl;
    }
}

//void Petri::computeDI() {
//    /*iterate over places*/
//    for(index_t i=0;i<placecount;++i) {
//        Place &p=place[i];
//        vector<SArc>::iterator coniter1,coniter2,proiter;
//        /*计算decreasing set*/
//        for(coniter1=p.consumer.begin();coniter1!=p.consumer.end();++coniter1) {
//            vector<SArc>::iterator backiter;
//            weight_t backweight;
//            for(backiter=transition[coniter1->idx].consumer.begin();backiter!=transition[coniter1->idx].consumer.end();++backiter) {
//                if(backiter->idx == i)
//                    break;
//            }
//            if(backiter == transition[coniter1->idx].consumer.end()) {
//                backweight = 0;
//            }
//            else {
//                backweight = backiter->weight;
//            }
//            /*如果送回这个库所的token数比取出来的多，就没有decrease关系*/
//            if(backweight >= coniter1->weight) {
//                continue;
//            }
//            for(coniter2=p.consumer.begin();coniter2!=p.consumer.end();++coniter2) {
//                if(backweight<coniter2->weight) {
//                    transition[coniter1->idx].decreasing.insert(coniter2->idx);
//                }
//            }
//        }
//        /*计算increasing set*/
//        for(proiter=p.producer.begin();proiter!=p.producer.end();++proiter) {
//            vector<SArc>::iterator backiter;
//            weight_t backweight;
//            for(backiter=p.consumer.begin();backiter!=p.consumer.end();++backiter) {
//                if(backiter->idx == proiter->idx)
//                    break;
//            }
//            if(backiter == p.consumer.end()) {
//                backweight = 0;
//            }
//            else {
//                backweight = backiter->weight;
//            }
//            if(backweight>=proiter->weight) {
//                continue;
//            }
//            for(coniter1=p.consumer.begin();coniter1!=p.consumer.end();++coniter1) {
//                transition[proiter->idx].increasing.insert(coniter1->idx);
//            }
//        }
//    }
//}

/* 计算得到P不变量 以及 重要库所
 * 得到关联矩阵
 * 将矩阵进行行阶梯转化
 * 其中的主元就是重要库所
 * 自由变量是非重要库所
 * P不变量 通过对行最简的矩阵 依次赋值可得
 * 对其中一个自由变量赋1 其余自由变量赋0
 * 求得主元的值 即为一个P不变量
 * （从矩阵的最后一行 依次往上求即可）
 * */
int Petri::computePinvariant() {

    float **matrix=NULL;
    short int **input=NULL;
    short int **output=NULL;
    ComputeRref *m=NULL;
    pinvarExtra = new Place_PINVAR_info[placecount];
    eq_var = new Equation_variables[placecount];

    signal(SIGALRM, handler);
    alarm(COMPUTE_P_INVAR_TIME);
    int r=setjmp(petrienv);

    if(r==0){
        //关联矩阵
        matrix = new float *[transitioncount];
        if(matrix == NULL)
            longjmp(petrienv,1);
        memset(matrix, 0, transitioncount * sizeof(float *));

        for (int i = 0; i < transitioncount; i++) {
            matrix[i] = new float[placecount];
            if(matrix[i] == NULL) {
                longjmp(petrienv,1);
            }
            memset(matrix[i], 0, placecount * sizeof(float));
        }

        //输入矩阵
        input = new short *[transitioncount];
        if(input == NULL) {
            longjmp(petrienv,1);
        }
        memset(input,0,transitioncount*sizeof(short *));
        for (int i = 0; i < transitioncount; i++) {
            input[i] = new short[placecount];
            if(input[i] == NULL) {
                longjmp(petrienv,1);
            }
            memset(input[i], 0, placecount * sizeof(short));
        }

        //输出矩阵
        output = new short *[transitioncount];
        if(output == NULL) {
            longjmp(petrienv,1);
        }
        memset(output,0,transitioncount*sizeof(short *));
        for (int i = 0; i < transitioncount; i++) {
            output[i] = new short[placecount];
            if(output[i] == NULL) {
                longjmp(petrienv,1);
            }
            memset(output[i], 0, placecount * sizeof(short));
        }

        //维护输出矩阵
        for (int i = 0; i < transitioncount; i++) {
            short tmp = transition[i].consumer.size();
            for (int j = 0; j < tmp; j++) {
                int row = i;
                int placeidx = transition[i].consumer[j].idx;
                int col = placeidx;
                short weight = transition[i].consumer[j].weight;
                output[row][col] = weight;
            }
        }

        //维护输入矩阵
        for (int i = 0; i < placecount; i++) {
            short tmp = place[i].consumer.size();
            for (int j = 0; j < tmp; j++) {
                int row = i;
                int tranidx = place[i].consumer[j].idx;
                int col = tranidx;
                short weight = place[i].consumer[j].weight;
                input[col][row] = weight;
            }
        }

        //A+ — A- = matrix
        for (int i = 0; i < transitioncount; i++) {
            for (int j = 0; j < placecount; j++) {
                matrix[i][j] = output[i][j] - input[i][j];
            }
        }

//        printIncidenceMatrix(matrix);

        //释放A+  A- 矩阵
        for (int i = 0; i < transitioncount; i++) {
            delete [] input[i];
            delete [] output[i];
        }
        delete [] input;
        delete [] output;
        MallocExtension::instance()->ReleaseFreeMemory();

        //计算行阶梯 得到的matrix是行阶梯形式的
        m = new ComputeRref(transitioncount, placecount, matrix);
        m->rref();
        delete m;
        m=NULL;

//        printIncidenceMatrix(matrix);

        //初始化
        for (int i = 0; i < placecount; i++) {
            eq_var[i].mainvar = false;
        }

        //判断秩 并且找出主元/自由变量
        RankOfmatrix = 0;
        for (int i = 0; i < transitioncount; i++) {
            for (int j = 0; j < placecount; j++) {
                if (fabs(matrix[i][j]) > 1e-6) {
                    RankOfmatrix++;
                    pinvarExtra[j].significant = true;
                    eq_var[j].mainvar = true;
                    break;
                }
            }
        }

        if ((double)RankOfmatrix / placecount > 0.9) {
            //释放关联矩阵
            for (int i = 0; i < transitioncount; i++) {
                delete [] matrix[i];
            }
            delete [] matrix;
            MallocExtension::instance()->ReleaseFreeMemory();
            return -1;
        }

        //初始化 保存P不变量的数组
        Pinvar = new float *[placecount - RankOfmatrix];
        if(Pinvar == NULL) {
            longjmp(petrienv,1);
        }
        memset(Pinvar,0,(placecount - RankOfmatrix)*sizeof(float *));

        for (int i = 0; i < placecount - RankOfmatrix; i++) {
            Pinvar[i] = new float[placecount];
            if(Pinvar[i] == NULL) {
                longjmp(petrienv,1);
            }
            memset(Pinvar[i], 0, placecount*sizeof(float));
        }

        /*对自由变量赋值 得到所有变量的值(求P不变量)
         * 自由变量的个数是n-r   (placecount-RankOfmatrix)
         * 依次对自由变量 一个赋1 其余自由变量赋0
         * */
        for (int i = 0; i < placecount - RankOfmatrix; i++) {
            short free_count = 0;
            //依次对自由变量 一个赋1 其余自由变量赋0
            for (int j = 0; j < placecount; j++) {
                if (free_count == i && !eq_var[j].mainvar) {
                    eq_var[j].variable = 1;
                    pinvarExtra[j].pinvarLink = i;
                    free_count++;
                } else if (!eq_var[j].mainvar) {
                    eq_var[j].variable = 0;
                    free_count++;
                }
            }

            /*从矩阵的底部开始 往上求主元的值
             *找到第一个非零的变量 对其求值
             * */
            for (int k = transitioncount - 1; k >= 0; k--) {
                for (int p = 0; p < placecount; p++) {
                    if (matrix[k][p] == 0)continue;
                    else //对第一个非0的变量 求得其值(此为主元)
                    {
                        //求得p到最后一个变量的和
                        float sum = 0.0;
                        for (int o = p + 1; o < placecount; o++) {
                            sum += matrix[k][o] * eq_var[o].variable;
                        }
                        eq_var[p].variable = (-sum) / matrix[k][p];
                        break;
                    }
                }
            }
            //将该P不变量写到二维数组中
            for (int j = 0; j < placecount; j++) {
                if (eq_var[j].variable == -0)
                    eq_var[j].variable = 0;
                Pinvar[i][j] = eq_var[j].variable;
            }
        }

//        printPinvar();

        //释放关联矩阵
        for (int i = 0; i < transitioncount; i++) {
            delete [] matrix[i];
        }
        delete [] matrix;
        MallocExtension::instance()->ReleaseFreeMemory();

        alarm(0);
        return 1;
    }
    else{
        if(!matrix)
        {
            //释放关联矩阵
            for (int i = 0; i < transitioncount; i++) {
                if(!matrix[i])
                    delete [] matrix[i];
            }
            delete [] matrix;
        }
        if(!input)
        {
            for (int i = 0; i < transitioncount; i++) {
                if(!input[i])
                    delete [] input[i];
            }
            delete [] input;
        }
        if(!output)
        {
            for (int i = 0; i < transitioncount; i++) {
                if(!output[i])
                    delete [] output[i];
            }
            delete [] output;
        }
        if(!m)
            delete m;
        MallocExtension::instance()->ReleaseFreeMemory();
        return -1;
    }
}

void Petri::printIncidenceMatrix(float **matrix) {
    /*test print*/
    cout << "placecount:" << placecount << endl;
    cout << "transitioncount:" << transitioncount << endl;
    cout << endl;
    for (int i = 0; i < transitioncount; i++) {
        for (int j = 0; j < placecount; j++) {
            printf("%8.3f", matrix[i][j]);
        }
        cout << endl;
    }

}

void Petri::printPinvar() {
    /*test print*/
    cout << "**********************************************" << endl;
    cout << "P-invar:" << endl;
    for (int i = 0; i < placecount - RankOfmatrix; i++) {
        for (int j = 0; j < placecount; j++)
            printf("%7.1f", Pinvar[i][j]);
        cout << endl;
    }
    cout << "**********************************************" << endl;
    cout << "RankOfmatrix:" << RankOfmatrix << endl;
}

void Petri::judgePINVAR() {
    if(NUPN || SAFE) {
        PINVAR = false;
        return;
    }
    if(computePinvariant() == 1) {
        PINVAR = true;
        computeBound();
        if(!PINVAR) {
            destroyPINVAR();
            delete [] pinvarExtra;
        }
    }
    else {
        PINVAR = false;
        delete [] pinvarExtra;
    }
    delete [] eq_var;
    MallocExtension::instance()->ReleaseFreeMemory();
}

void Petri::computeBound() {
    NUM_t *bound = new NUM_t [placecount];
    weightsum0 = new int[placecount - RankOfmatrix];
    for(int i=0;i<placecount;++i) {
        if(LONGBITPLACE)
            bound[i] = MAXUINT32;
        else
            bound[i] = MAXUNSHORT16;
    }
    memset(weightsum0,0,sizeof(int)*(placecount-RankOfmatrix));

    /*calculate i*m0*/
    for(int i=0;i<placecount-RankOfmatrix;++i) {
        float sum = 0;
        for(int j=0;j<placecount;++j) {
            sum += Pinvar[i][j] * place[j].initialMarking;
        }
        weightsum0[i] = sum>0?(int)(sum+0.5):(int)(sum-0.5);
    }

    /*筛选出semi-positive P不变量*/
    vector<int> semi_positive_index;
    for(int i = 0; i < placecount - RankOfmatrix; ++i) {
        bool posflag = true;
        for(int j=0;j<placecount;++j) {
            if(Pinvar[i][j] < 0) {
                posflag = false;
                break;
            }
        }
        if(posflag) {
            semi_positive_index.push_back(i);
        }
    }

    for(int i=0;i<semi_positive_index.size();++i) {
        for(int k=0; k<placecount; ++k) {
            if(Pinvar[semi_positive_index[i]][k]<1e-6 || pinvarExtra[k].significant==false)
                continue;
            else {
                double bb = ceil((double)weightsum0[semi_positive_index[i]]/Pinvar[semi_positive_index[i]][k]);
                if((NUM_t)bb<bound[k]) {
                    bound[k] = (NUM_t)bb;
                }
            }
        }
    }

    NUM_t bitcounter = 0;
    for(int j=0;j<placecount;++j) {
        Place_PINVAR_info &pinvarInfo = pinvarExtra[j];
        if(pinvarInfo.significant) {
            pinvarInfo.startpos = bitcounter;
            pinvarInfo.length = ceil(log2(bound[j]+1));
            pinvarInfo.intnum = pinvarInfo.startpos / 32;
            pinvarInfo.intoffset = pinvarInfo.startpos % 32;
            bitcounter += pinvarInfo.length;
            if(pinvarInfo.intoffset+pinvarInfo.length>32)
                pinvarInfo.cutoff = true;
        }
    }

    if((double)bitcounter/(16*placecount) > 0.8) {
        delete [] weightsum0;
        PINVAR = false;
    }
    delete [] bound;
    MallocExtension::instance()->ReleaseFreeMemory();
}

/*应该先完成Graphviz的安装，并且把对应的路径加入到系统的PATH中。*/
void PetriNet::printGraph() {
    ofstream outGraph("C:/Users/10296/Documents/LTLK/Benchmark/PetriNetGraph.dot", ios::out);
    outGraph << "digraph PetriNet{" << endl;
    //先定义库所
    outGraph << '\t' << "rankdir=LR" << endl;
    index_t i = 0;
    for (i = 0; i < placeCount; i++) {
        outGraph << '\t' << places[i].id << " [shape=circle]" << endl;
    }

    //再定义变迁
    for (i = 0; i < transitionCount; i++) {
        outGraph << '\t' << transitions[i].id << " [shape=box]" << endl;
    }

    outGraph << endl;

    //打印边关系
    for (i = 0; i < arcCount; i++) {
        outGraph << '\t' << arcs[i].sourceId << "->" << arcs[i].targetId << " [label=\"" << 1 << "\"]"<< endl;
    }
    outGraph << "}" << endl;
    string command = "dot -Tpng C:/Users/10296/Documents/LTLK/Benchmark/PetriNetGraph.dot -o C:/Users/10296/Documents/LTLK/Benchmark/PetriNetGraph.png";
    system(command.c_str());
}
