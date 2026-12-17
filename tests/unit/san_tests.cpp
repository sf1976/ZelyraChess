#include "core/notation/san.h"
#include <iostream>
using namespace zelyrachess::chess;
using namespace zelyrachess::notation;
int main() {
    auto start=*Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    if (formatSan(start,{12,28})!="e4" || parseSan(start,"Nf3")!=Move{6,21}) return 1;
    for (auto bad : {"e2e4","e4+","e4!","Nf3+","nf3","O-O","", "e4 "}) if (parseSan(start,bad)) return 2;
    auto castle=*Position::fromValidatedFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    if (formatSan(castle,{4,6})!="O-O" || parseSan(castle,"O-O-O")!=Move{4,2} || parseSan(castle,"0-0")) return 3;
    auto overlap=*Position::fromValidatedFen("4k3/8/8/8/8/8/8/6KR w H - 0 1", true);
    if (formatSan(overlap,{6,6,0,true})!="O-O" ||
        parseSan(overlap,"O-O")!=Move{6,6,0,true}) return 12;
    auto ep=*Position::fromValidatedFen("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    if (formatSan(ep,{36,43})!="exd6" || parseSan(ep,"exd6")!=Move{36,43}) return 4;
    auto promo=*Position::fromValidatedFen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");
    if (formatSan(promo,{48,56,'q'})!="a8=Q+" || parseSan(promo,"a8=N")!=Move{48,56,'n'} || parseSan(promo,"a8=Q")) return 5;
    auto mate=*Position::fromValidatedFen("7k/8/5KQ1/8/8/8/8/8 w - - 0 1");
    if (formatSan(mate,{46,54})!="Qg7#" || parseSan(mate,"Qg7#")!=Move{46,54}) return 6;
    auto ambiguity=*Position::fromValidatedFen("4k3/8/8/8/8/8/8/1N2KN2 w - - 0 1");
    if (formatSan(ambiguity,{1,11})!="Nbd2" || formatSan(ambiguity,{5,11})!="Nfd2" || parseSan(ambiguity,"Nd2")) return 7;
    auto rooks=*Position::fromValidatedFen("4k3/8/8/8/R7/8/8/R3K3 w - - 0 1");
    if (formatSan(rooks,{0,16})!="R1a3" || formatSan(rooks,{24,16})!="R4a3") return 8;
    auto three=*Position::fromValidatedFen("4k3/8/8/8/8/1N6/8/1N2KN2 w - - 0 1");
    if (formatSan(three,{1,11})!="Nb1d2" || parseSan(three,"Nb1d2")!=Move{1,11}) return 11;
    for (const auto* p : {&start,&castle,&ep,&promo,&mate,&ambiguity,&rooks,&three,&overlap})
        for (auto move : p->legalMoves()) { auto text=formatSan(*p,move); if (!text || parseSan(*p,*text)!=move) return 9; }
    if (formatSan(start,{-1,64})) return 10;
}
