#include <iostream>

/*为了测试临时引入*/
#include "specification/AbstractSyntaxTree.h"
#include "model/PetriNet.h"
#include "model/ReachabilityGraph.h"
#include "verification/ModelChecking.h"
#include "specification/Formula.h"

using namespace std;

num_t MARKING_LENGTH;


int main() {
    cout << "Hello, World!" << endl;

    /*specification/AbstractSyntaxTree.h测试*/
//    AbstractSyntaxTree ast1;
//    int startTime = clock();
//    ast1.BuildTree("!(GF(M(p1)=1)->G((M(p2)=1)->F(M(p3)=0)))", new ASTNode);
//    int endTime = clock();
//    cout << "BuildTree cost " << (double)(endTime - startTime)/CLOCKS_PER_SEC << "s" << endl;

    /*model/PetriNet.h测试*/
    PetriNet pn1;
//    pn1.readPNML("C:/Users/10296/Documents/LTLK/Benchmark/ABProtocol.pnml");
    pn1.readPNML("C:/Users/10296/Documents/LTLK/Benchmark/Case1.pnml");
//    pn1.readPNML("C:/Users/10296/Documents/LTLK/Benchmark/DCP-3C-v3.pnml");
    pn1.printPlaces();
    pn1.printTransitions();
    pn1.printArcs();
    //pn1.printGraph();

    /*model/ReachabilityGraph.h测试*/
//    ReachabilityGraph *rg1 = new ReachabilityGraph(&pn1);
//    RGNode *initialRGNode = rg1->generateInitialRGNode();
//    rg1->GenerateRG_FSM(initialRGNode);

    /*verification/ModelChecking.h测试*/
    ModelChecking checker1;
    Formula form1("K1(M(p0)=1)");
    checker1.CheckLTLK(form1, pn1);

    return 0;
}
