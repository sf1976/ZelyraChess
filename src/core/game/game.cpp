#include "core/game/game.h"
#include "core/notation/san.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <queue>
#include <unordered_set>
namespace zelyrachess::game {
namespace {
bool isInsufficientMaterial(const chess::Position& p) {
    int minors=0; bool other=false; int bishopColor=-1; bool bishopsOnly=true; bool sameColor=true;
    for (int r=0;r<8;++r) for (int f=0;f<8;++f) {
        char c=p.at(f,r); c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (!c || c=='k') continue;
        if (c=='b' || c=='n') {
            ++minors;
            if (c=='n') bishopsOnly=false;
            else {
                int color=(f+r)%2;
                if (bishopColor<0) bishopColor=color;
                else if (bishopColor!=color) sameColor=false;
            }
        } else other=true;
    }
    return !other && (minors<=1 || (bishopsOnly && sameColor));
}

bool isLockedPawnBarrier(const chess::Position& p) {
    int whiteKing=-1, blackKing=-1, pawns=0;
    std::array<bool,64> whitePawnAttack{};
    std::array<bool,64> blackPawnAttack{};
    for (int r=0;r<8;++r) for (int f=0;f<8;++f) {
        const char c=p.at(f,r);
        if (!c) continue;
        if (c=='K') { if (whiteKing>=0) return false; whiteKing=r*8+f; }
        else if (c=='k') { if (blackKing>=0) return false; blackKing=r*8+f; }
        else if (c=='P') {
            ++pawns;
            if (r==7) return false;
            const char ahead=p.at(f,r+1);
            if (ahead!='P' && ahead!='p') return false;
            for (int df : {-1,1}) {
                if (f+df<0 || f+df>=8) continue;
                if (p.at(f+df,r+1)=='p') return false;
                whitePawnAttack[static_cast<std::size_t>((r+1)*8+(f+df))]=true;
            }
        } else if (c=='p') {
            ++pawns;
            if (r==0) return false;
            const char ahead=p.at(f,r-1);
            if (ahead!='P' && ahead!='p') return false;
            for (int df : {-1,1}) {
                if (f+df<0 || f+df>=8) continue;
                if (p.at(f+df,r-1)=='P') return false;
                blackPawnAttack[static_cast<std::size_t>((r-1)*8+(f+df))]=true;
            }
        } else {
            return false;
        }
    }
    if (whiteKing<0 || blackKing<0 || pawns==0) return false;
    if (p.inCheck('w') || p.inCheck('b')) return false;
    for (const auto& m : p.legalMoves()) {
        const char piece=p.at(m.from%8,m.from/8);
        if (piece=='P' || piece=='p') return false;
    }
    auto canKingCaptureEnemyPawn=[&](int kingSq, char enemyPawn, const std::array<bool,64>& enemyPawnAttack) {
        std::array<bool,64> reachable{};
        std::queue<int> q;
        reachable[static_cast<std::size_t>(kingSq)]=true;
        q.push(kingSq);
        while (!q.empty()) {
            const int sq=q.front(); q.pop();
            const int f=sq%8, r=sq/8;
            for (int dr=-1;dr<=1;++dr) for (int df=-1;df<=1;++df) {
                if (!dr && !df) continue;
                const int nf=f+df, nr=r+dr;
                if (nf<0 || nf>=8 || nr<0 || nr>=8) continue;
                const int nsq=nr*8+nf;
                const char occ=p.at(nf,nr);
                if (occ==enemyPawn && !enemyPawnAttack[static_cast<std::size_t>(nsq)]) return true;
                if (occ=='P' || occ=='p' || enemyPawnAttack[static_cast<std::size_t>(nsq)]) continue;
                if (!reachable[static_cast<std::size_t>(nsq)]) {
                    reachable[static_cast<std::size_t>(nsq)]=true;
                    q.push(nsq);
                }
            }
        }
        return false;
    };
    if (canKingCaptureEnemyPawn(whiteKing,'p',blackPawnAttack)) return false;
    if (canKingCaptureEnemyPawn(blackKing,'P',whitePawnAttack)) return false;
    return true;
}

bool isBoundedSearchDeadPosition(const chess::Position& root, const std::vector<chess::Move>& rootMoves) {
    // Only prove dead positions when the entire reachable state space fits in a small budget.
    constexpr std::size_t maxBranching=8;
    constexpr std::size_t maxStates=64;
    if (rootMoves.size()>maxBranching) return false;
    int whiteKings=0, blackKings=0;
    for (int r=0;r<8;++r) for (int f=0;f<8;++f) {
        if (root.at(f,r)=='K') ++whiteKings;
        else if (root.at(f,r)=='k') ++blackKings;
    }
    if (whiteKings!=1 || blackKings!=1) return false;
    std::unordered_set<std::string> visited;
    std::queue<chess::Position> frontier;
    visited.insert(root.repetitionKey());
    frontier.push(root);
    bool first=true;
    while (!frontier.empty()) {
        const auto current=frontier.front();
        frontier.pop();
        if (!first && (isInsufficientMaterial(current) || isLockedPawnBarrier(current))) continue;
        const auto moves=first ? rootMoves : current.legalMoves();
        first=false;
        if (moves.empty()) {
            if (current.inCheck(current.sideToMove())) return false;
            continue;
        }
        for (const auto& move : moves) {
            const auto next=current.played(move);
            if (!next) continue;
            auto key=next->repetitionKey();
            if (visited.insert(std::move(key)).second) {
                if (visited.size()>maxStates) return false;
                frontier.push(*next);
            }
        }
    }
    return true;
}
}
Game::Game(chess::Position initial) : history_{State{std::move(initial),std::nullopt,{}}} {}
const chess::Position& Game::initialPosition() const { return history_.front().position; }
const chess::Position& Game::position() const { return history_[index_].position; }
std::optional<chess::Move> Game::lastMove() const { return history_[index_].lastMove; }
std::vector<chess::Move> Game::allMoves() const {
    std::vector<chess::Move> result;
    result.reserve(history_.size() > 0 ? history_.size() - 1 : 0);
    for (std::size_t i = 1; i < history_.size(); ++i) result.push_back(*history_[i].lastMove);
    return result;
}
std::optional<ClaimSnapshot> Game::claimSnapshot() const {
    if (!claim_) return std::nullopt;
    return ClaimSnapshot{*claim_, claimIndex_, claimActive_, claimIntended_};
}
bool Game::hasUnsavedChanges() const { return history_.size()>1 || claim_.has_value() || finalOutcome_.has_value(); }
bool Game::canUndo() const { return !finalOutcome_ && ((claim_ && claimActive_ && claimIndex_==index_) || index_>0); }
bool Game::canRedo() const { return !finalOutcome_ && ((claim_ && !claimActive_ && claimIndex_==index_) || index_+1<history_.size()); }
std::vector<std::string> Game::sanHistory() const {
    std::vector<std::string> result;
    result.reserve(index_);
    for (std::size_t i=1;i<=index_;++i) result.push_back(history_[i].san);
    return result;
}
Status Game::status() const {
    if (finalOutcome_) return {*finalOutcome_,false,false};
    if (claim_ && claimActive_ && claimIndex_==index_)
        return {*claim_==DrawClaim::Threefold ? Outcome::ClaimedThreefold : Outcome::ClaimedFiftyMove,false,false};
    const auto& p=position(); auto moves=p.legalMoves();
    if (moves.empty()) return {p.inCheck(p.sideToMove()) ? Outcome::Checkmate : Outcome::Stalemate,false,false};
    if (isInsufficientMaterial(p)) return {Outcome::InsufficientMaterial,false,false};
    if (isLockedPawnBarrier(p) || isBoundedSearchDeadPosition(p,moves)) return {Outcome::DeadPosition,false,false};
    int repetitions=0; auto key=p.repetitionKey();
    for (std::size_t i=0;i<=index_;++i) if (history_[i].position.repetitionKey()==key) ++repetitions;
    if (p.halfmoveClock()>=150) return {Outcome::SeventyFiveMove,false,false};
    if (repetitions>=5) return {Outcome::FivefoldRepetition,false,false};
    return {Outcome::Ongoing,p.halfmoveClock()>=100,repetitions>=3};
}
bool Game::canClaim(DrawClaim claim, std::optional<chess::Move> intended) const {
    auto current=status();
    if (current.outcome != Outcome::Ongoing) return false;
    if (!intended) return claim==DrawClaim::Threefold ? current.claimThreefold : current.claimFiftyMove;
    auto next=position().played(*intended);
    if (!next) return false;
    // Checkmate ends the game immediately and takes precedence over a draw claim.
    if (next->legalMoves().empty() && next->inCheck(next->sideToMove())) return false;
    if (claim==DrawClaim::FiftyMove) return next->halfmoveClock()>=100;
    auto key=next->repetitionKey();
    int previous=0;
    for (std::size_t i=0;i<=index_;++i) if (history_[i].position.repetitionKey()==key) ++previous;
    return previous>=2;
}
bool Game::claimDraw(DrawClaim claim, std::optional<chess::Move> intended) {
    if (!canClaim(claim,intended)) return false;
    history_.erase(history_.begin()+static_cast<std::ptrdiff_t>(index_+1),history_.end());
    claim_=claim; claimIndex_=index_; claimActive_=true; claimIntended_=intended;
    return true;
}
bool Game::finish(Outcome result) {
    if (status().outcome != Outcome::Ongoing) return false;
    if (result != Outcome::DrawAgreed && result != Outcome::WhiteResigned && result != Outcome::BlackResigned) return false;
    history_.erase(history_.begin()+static_cast<std::ptrdiff_t>(index_+1),history_.end());
    claim_.reset(); claimActive_=false; claimIntended_.reset();
    finalOutcome_=result;
    return true;
}
bool Game::play(chess::Move m) {
    if (status().outcome!=Outcome::Ongoing) return false;
    auto next=position().played(m); if (!next) return false;
    auto san=notation::formatSan(position(),m); if (!san) return false;
    history_.erase(history_.begin()+static_cast<std::ptrdiff_t>(index_+1),history_.end());
    claim_.reset(); claimActive_=false; claimIntended_.reset();
    history_.push_back(State{*next,m,std::move(*san)}); ++index_; return true;
}
bool Game::undo() {
    if (finalOutcome_) return false;
    if (claim_ && claimActive_ && claimIndex_==index_) { claimActive_=false; return true; }
    if (!index_) return false;
    --index_; return true;
}
bool Game::redo() {
    if (finalOutcome_) return false;
    if (claim_ && !claimActive_ && claimIndex_==index_) { claimActive_=true; return true; }
    if (index_+1>=history_.size()) return false;
    ++index_; return true;
}
void Game::reset() { history_.resize(1); index_=0; claim_.reset(); claimActive_=false; claimIntended_.reset(); finalOutcome_.reset(); }
}
