#include "core/game/game.h"
#include "core/notation/san.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <iterator>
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
Game::Game(chess::Position initial) : history_{State{std::move(initial),std::nullopt,{},std::nullopt,{},std::nullopt}} {}
const chess::Position& Game::initialPosition() const { return history_.front().position; }
const chess::Position& Game::position() const { return history_[cursor_].position; }
std::optional<chess::Move> Game::lastMove() const { return history_[cursor_].lastMove; }
std::vector<std::size_t> Game::pathToCurrent() const {
    std::vector<std::size_t> path;
    for (std::size_t node = cursor_;;) {
        path.push_back(node);
        if (!history_[node].parent) break;
        node = *history_[node].parent;
    }
    std::reverse(path.begin(), path.end());
    return path;
}
std::size_t Game::currentIndex() const {
    const auto path = pathToCurrent();
    return path.empty() ? 0 : path.size() - 1;
}
std::optional<std::size_t> Game::parentNodeId() const { return history_[cursor_].parent; }
std::vector<std::size_t> Game::childNodeIds() const { return history_[cursor_].children; }
std::optional<std::size_t> Game::parentOf(std::size_t nodeId) const {
    return nodeId < history_.size() ? history_[nodeId].parent : std::nullopt;
}
std::vector<std::size_t> Game::childrenOf(std::size_t nodeId) const {
    return nodeId < history_.size() ? history_[nodeId].children : std::vector<std::size_t>{};
}
std::optional<std::string> Game::sanAt(std::size_t nodeId) const {
    if (nodeId >= history_.size() || !history_[nodeId].lastMove) return std::nullopt;
    return history_[nodeId].san;
}
std::optional<chess::Position> Game::positionAt(std::size_t nodeId) const {
    return nodeId < history_.size() ? std::optional<chess::Position>{history_[nodeId].position} : std::nullopt;
}
std::optional<chess::Move> Game::moveAt(std::size_t nodeId) const {
    return nodeId < history_.size() ? history_[nodeId].lastMove : std::nullopt;
}
std::optional<Outcome> Game::outcomeAt(std::size_t nodeId) const {
    return nodeId < history_.size() ? history_[nodeId].finalOutcome : std::nullopt;
}
std::optional<Outcome> Game::finalOutcome() const { return history_[cursor_].finalOutcome; }
bool Game::selectNode(std::size_t nodeId) {
    if (nodeId >= history_.size()) return false;
    auto node = nodeId;
    while (history_[node].parent) node = *history_[node].parent;
    if (node != 0) return false;
    cursor_ = nodeId;
    claim_.reset(); claimActive_ = false; claimIntended_.reset(); claimIndex_ = 0;
    return true;
}
bool Game::promoteVariation(std::size_t nodeId) {
    if (nodeId >= history_.size() || !history_[nodeId].parent) return false;
    auto& siblings = history_[*history_[nodeId].parent].children;
    const auto found = std::find(siblings.begin(), siblings.end(), nodeId);
    if (found == siblings.end()) return false;
    std::rotate(siblings.begin(), found, std::next(found));
    return true;
}
bool Game::reorderVariations(std::size_t parentId, const std::vector<std::size_t>& childOrder) {
    if (parentId >= history_.size()) return false;
    auto& children = history_[parentId].children;
    if (children.size() != childOrder.size()) return false;
    auto expected = children;
    auto proposed = childOrder;
    std::sort(expected.begin(), expected.end());
    std::sort(proposed.begin(), proposed.end());
    if (expected != proposed) return false;
    children = childOrder;
    return true;
}
std::vector<chess::Move> Game::allMoves() const {
    std::vector<chess::Move> result;
    const auto path = pathToCurrent();
    result.reserve(path.size() > 0 ? path.size() - 1 : 0);
    for (std::size_t i = 1; i < path.size(); ++i) result.push_back(*history_[path[i]].lastMove);
    return result;
}
std::optional<ClaimSnapshot> Game::claimSnapshot() const {
    if (!claim_) return std::nullopt;
    return ClaimSnapshot{*claim_, claimIndex_, claimActive_, claimIntended_};
}
bool Game::hasUnsavedChanges() const {
    return history_.size() > 1 || claim_.has_value() || finalOutcome().has_value();
}
bool Game::canUndo() const {
    return !finalOutcome() && ((claim_ && claimActive_ && claimIndex_ == currentIndex()) || history_[cursor_].parent.has_value());
}
bool Game::canRedo() const {
    return !finalOutcome() && ((claim_ && !claimActive_ && claimIndex_ == currentIndex()) || !history_[cursor_].children.empty());
}
std::vector<std::string> Game::sanHistory() const {
    std::vector<std::string> result;
    const auto path = pathToCurrent();
    result.reserve(path.size() > 0 ? path.size() - 1 : 0);
    for (std::size_t i = 1; i < path.size(); ++i) result.push_back(history_[path[i]].san);
    return result;
}
Status Game::status() const {
    if (const auto outcome = finalOutcome()) return {*outcome,false,false};
    if (claim_ && claimActive_ && claimIndex_ == currentIndex())
        return {*claim_==DrawClaim::Threefold ? Outcome::ClaimedThreefold : Outcome::ClaimedFiftyMove,false,false};
    const auto& p=position(); auto moves=p.legalMoves();
    if (moves.empty()) return {p.inCheck(p.sideToMove()) ? Outcome::Checkmate : Outcome::Stalemate,false,false};
    