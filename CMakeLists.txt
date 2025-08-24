cmake_minimum_required(VERSION 3.23)
project(PMAS)

set(CMAKE_CXX_STANDARD 14)

add_executable(PMAS main.cpp specification/AbstractSyntaxTree.h verification/ModelChecking.h specification/Formula.h verification/ModelChecking.cpp model/ReachabilityGraph.h model/ReachabilityGraph.cpp model/PetriNet.h specification/Formula.cpp model/PetriNet.cpp specification/AbstractSyntaxTree.cpp plugInComponent/tinyxml2.h plugInComponent/tinyxml2.cpp specification/Tableau.h specification/Tableau.cpp specification/Product.h specification/Product.cpp)
