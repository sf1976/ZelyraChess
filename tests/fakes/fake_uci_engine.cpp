#include <iostream>
#include <cstdlib>
#include <string>
#include <chrono>
#include <thread>
int main(int argc,char** argv) {
    const char* configuredMode=std::getenv("ZELYRACHESS_FAKE_UCI_MODE");
    const std::string mode=argc>1?argv[1]:(configuredMode?configuredMode:"normal");
    std::string line;
    int readinessCount=0;
    std::string positionCommand;
    while(std::getline(std::cin,line)) {
        if(line=="uci") {
            if(mode=="timeout") continue;
            if(mode=="exit") return 7;
            if(mode=="huge-output") { std::cout<<std::string(70000,'x')<<std::flush; continue; }
            std::cout<<"id name Zelyra Fake\n"
                     <<"option name Threads type spin default 1 min 1 max 512\n"
                     <<"option name Ponder type check default false\n";
            if (mode!="clock-sequence-no-strength")
                std::cout<<"option name Skill Level type spin default 20 min 0 max 20\n"
                         <<"option name UCI_LimitStrength type check default false\n"
                         <<"option name UCI_Elo type spin default 2500 min 800 max 3200\n";
            std::cout
                     <<"option name Hash type spin default 16 min 1 max 4096\n"
                     <<"option name MultiPV type spin default 1 min 1 max "<<(mode=="low-multipv"?2:8)<<"\n"
                     <<"option name UCI_ShowWDL type check default false\n"
                     <<"option name Style type combo default Normal var Normal var Aggressive var Very Aggressive\n"
                     <<"option name Clear Hash type button\n"
                     <<"option name Book File type string default <empty>\n";
            if(mode!="no-chess960") std::cout<<"option name UCI_Chess960 type check default false\n";
            std::cout<<"uciok\n"<<std::flush;
        } else if(line=="isready") {
            if(mode=="timeout-ready" && ++readinessCount>1) continue;
            std::cout<<"readyok\n"<<std::flush;
        } else if(line.rfind("position ",0)==0) {
            positionCommand=line;
            if(mode=="report-position") std::cout<<"info string position accepted\n"<<std::flush;
            if(mode=="match-clock") std::cout<<"info string received "<<line<<"\n"<<std::flush;
        } else if(line.rfind("setoption ",0)==0) {
            std::cout<<"info string accepted "<<line<<"\n"<<std::flush;
        } else if(line.rfind("go ponder ",0)==0) {
            if(mode=="ponder") std::cout<<"info string ponder started "<<line<<"\n"<<std::flush;
            else std::cout<<"bestmove e2e4 ponder e7e5\n"<<std::flush;
        } else if(line=="ponderhit" && mode=="ponder") {
            if(positionCommand.find(" e2e4 e7e5")!=std::string::npos)
                std::cout<<"info string ponder hit\nbestmove g1f3\n"<<std::flush;
            else std::cout<<"info string ponder hit\nbestmove e7e5\n"<<std::flush;
        } else if(line=="go depth 4" || line.rfind("go depth ",0)==0 || line.rfind("go wtime ",0)==0) {
            if(mode=="analysis-crash") return 9;
            if(mode=="match-checkmate") {
                if(positionCommand.find(" moves f2f3 e7e5 g2g4")!=std::string::npos)
                    std::cout<<"bestmove d8h4\n"<<std::flush;
                else if(positionCommand.find(" moves f2f3 e7e5")!=std::string::npos)
                    std::cout<<"bestmove g2g4\n"<<std::flush;
                else if(positionCommand.find(" moves f2f3")!=std::string::npos)
                    std::cout<<"bestmove e7e5\n"<<std::flush;
                else std::cout<<"bestmove f2f3\n"<<std::flush;
            }
            else if(mode=="match-clock" && line.rfind("go wtime ",0)==0) {
                std::cout<<"info string received "<<line<<"\n";
                if(positionCommand.find(" moves e2e4")!=std::string::npos) std::cout<<"bestmove e7e5\n";
                else std::cout<<"bestmove e2e4\n";
                std::cout<<std::flush;
            }
            else if(mode=="match" || mode=="match-pause" || mode=="match-speed") {
                if(mode=="match-pause" && positionCommand.find(" moves e2e4 e7e5")!=std::string::npos)
                    std::cout<<"info string waiting for match cancellation\n"<<std::flush;
                else if(mode=="match-speed" && positionCommand.find(" moves e2e4 e7e5")!=std::string::npos)
                    std::cout<<"bestmove d2d4\n"<<std::flush;
                else if(positionCommand.find(" moves e2e4")!=std::string::npos)
                    std::cout<<"bestmove e7e5\n"<<std::flush;
                else std::cout<<"bestmove e2e4\n"<<std::flush;
            }
            else if(mode=="match-fail-pause") {
                if(positionCommand.find(" moves e2e4 e7e5")!=std::string::npos) return 8;
                if(positionCommand.find(" moves e2e4")!=std::string::npos) std::cout<<"bestmove e7e5\n"<<std::flush;
                else std::cout<<"bestmove e2e4\n"<<std::flush;
            }
            else if(mode=="malformed-bestmove") std::cout<<"bestmove a1z9\n"<<std::flush;
            else if(mode=="illegal-bestmove") std::cout<<"bestmove e2e5\n"<<std::flush;
            else if(mode=="ponder" && line.rfind("go wtime ",0)==0)
                std::cout<<"info string ponder clock started "<<line<<"\n"<<std::flush;
            else if(mode=="report-clock" && line.rfind("go wtime ",0)==0)
                std::cout<<"info string received "<<line<<"\nbestmove e2e4\n"<<std::flush;
            else if((mode=="clock-sequence" || mode=="clock-sequence-no-strength") && line.rfind("go wtime ",0)==0) {
                std::cout<<"info string received "<<line<<"\n";
                if(positionCommand.find(" moves e2e4 e7e5")!=std::string::npos) std::cout<<"bestmove g1f3\n";
                else std::cout<<"bestmove e2e4\n";
                std::cout<<std::flush;
            }
            else if(mode=="move-now") {
                if(positionCommand.find(" moves e2e4 e7e5 g1f3 b8c6")!=std::string::npos)
                    std::cout<<"info string received "<<line<<"\nbestmove f1b5\n"<<std::flush;
                else if(positionCommand.find(" moves e2e4 e7e5")!=std::string::npos)
                    std::cout<<"info string received "<<line<<"\nbestmove g1f3\n"<<std::flush;
                else std::cout<<"info string waiting for move now\n"<<std::flush;
            }
            else if(mode=="multipv")
                std::cout<<"info depth 4 multipv 1 score cp 23 nodes 100 pv e2e4 e7e5\n"
                         <<"info depth 4 multipv 2 score cp -15 nodes 80 pv d2d4 d7d5\n"
                         <<"bestmove e2e4 ponder e7e5\n"<<std::flush;
            else if(mode=="analysis-delay") {
                std::cout<<"info depth 4 score cp 23 nodes 100 pv e2e4 e7e5\n"<<std::flush;
                std::this_thread::sleep_for(std::chrono::milliseconds(250));
                std::cout<<"bestmove e2e4 ponder e7e5\n"<<std::flush;
            }
            else if(mode=="wdl")
                std::cout<<"info depth 4 score cp -24 wdl 320 410 270 pv e2e4 e7e5\n"
                         <<"bestmove e2e4 ponder e7e5\n"<<std::flush;
            else if(mode=="premove-delay" && line.rfind("go wtime ",0)==0) {
                std::cout<<"info string premove search started\n"<<std::flush;
                std::this_thread::sleep_for(std::chrono::milliseconds(1200));
                if(positionCommand.find(" moves e2e4")!=std::string::npos) std::cout<<"bestmove e7e5\n"<<std::flush;
                else std::cout<<"bestmove a1a1\n"<<std::flush;
            }
            else if(mode=="delay-clock" && line.rfind("go wtime ",0)==0) {
                std::cout<<"info string clock search started\n"<<std::flush;
                std::this_thread::sleep_for(std::chrono::milliseconds(400));
                const bool blackToMove=positionCommand.find(" moves e2e4")!=std::string::npos;
                std::cout<<"bestmove "<<(blackToMove?"e7e5":"e2e4")<<"\n"<<std::flush;
            }
            else if(mode=="ponder" && positionCommand.find("c7c5")!=std::string::npos)
                std::cout<<"info depth 4 score cp 12 nodes 100 pv g1f3\nbestmove g1f3\n"<<std::flush;
            else if(mode=="ponder" && positionCommand.find(" moves e2e4")!=std::string::npos)
                std::cout<<"info depth 4 score cp 12 nodes 100 pv e7e5\nbestmove e7e5 ponder g1f3\n"<<std::flush;
            else if(mode=="alternating-moves" && positionCommand.find(" moves e2e4")!=std::string::npos)
                std::cout<<"info depth 4 score cp 12 nodes 100 pv e7e5\nbestmove e7e5\n"<<std::flush;
            else std::cout<<"info depth 4 seldepth 7 score cp 23 nodes 100 nps 4000 time 25 pv e2e4 e7e5\nbestmove e2e4 ponder e7e5\n"<<std::flush;
        } else if(line=="go infinite") {
            std::cout<<"info depth 3 score cp 15 nodes 30 nps 900 pv e2e4 e7e5\n"<<std::flush;
        } else if(line=="stop") {
            if(mode!="delay-clock") std::cout<<"bestmove e2e4 ponder e7e5\n"<<std::flush;
        } else if(line=="quit" && mode!="ignore-quit") return 0;
    }
    return 0;
}
