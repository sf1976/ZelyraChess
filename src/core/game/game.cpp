#include "core/game/game.h"
#include <algorithm>
#include <cctype>
namespace zelyrachess::game {
Game::Game(chess::Position initial) : history_{std::move(initial)} {}
const chess::Position& Game::position() const { return history_[index_]; }
Status Game::status() const {
    if (claim_ && claimActive_ && claimIndex_==index_)
        return {*claim_==DrawClaim::Threefold ? Outcome::ClaimedThreefold : Outcome::ClaimedFiftyMove,false,false};
    const auto& p=position(); auto moves=p.legalMoves();
    if (moves.empty()) return {p.inCheck(p.sideToMove()) ? Outcome::Checkmate : Outcome::Stalemate,false,false};
    // Recognize only proven dead material classes, not every possible dead position.
    int minors=0; bool other=false; int bishopColor=-1; bool bishopsOnly=true; bool sameColor=true;
    for (int r=0;r<8;++r) for (int f=0;f<8;++f) {
        char c=p.at(f,r); c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (!c || c=='k') continue;
        if (c=='b' || c=='n') { ++minors; if (c=='n') bishopsOnly=false; else { int color=(f+r)%2; if (bishopColor<0) bishopColor=color; else if (bishopColor!=color) sameColor=false; } }
        else other=true;
    }
    if (!other && (minors<=1 || (bishopsOnly && sameColor))) return {Outcome::InsufficientMaterial,false,false};
    int repetitions=0; auto key=p.repetitionKey();
    for (std::size_t i=0;i<=index_;++i) if (history_[i].repetitionKey()==key) ++repetitions;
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
    if (claim==DrawClaim::FiftyMove) return next->halfmoveClock()>=100;
    auto key=next->repetitionKey();
    int previous=0;
    for (std::size_t i=0;i<=index_;++i) if (history_[i].repetitionKey()==key) ++previous;
    return previous>=2;
}
bool Game::claimDraw(DrawClaim claim, std::optional<chess::Move> intended) {
    if (!canClaim(claim,intended)) return false;
    history_.erase(history_.begin()+static_cast<std::ptrdiff_t>(index_+1),history_.end());
    claim_=claim; claimIndex_=index_; claimActive_=true;
    return true;
}
bool Game::play(chess::Move m) {
    if (status().outcome!=Outcome::Ongoing) return false;
    auto next=position().played(m); if (!next) return false;
    history_.erase(history_.begin()+static_cast<std::ptrdiff_t>(index_+1),history_.end());
    claim_.reset(); claimActive_=false;
    history_.push_back(*next); ++index_; return true;
}
bool Game::undo() {
    if (claim_ && claimActive_ && claimIndex_==index_) { claimActive_=false; return true; }
    if (!index_) return false;
    --index_; return true;
}
bool Game::redo() {
    if (claim_ && !claimActive_ && claimIndex_==index_) { claimActive_=true; return true; }
    if (index_+1>=history_.size()) return false;
    ++index_; return true;
}
void Game::reset() { history_.resize(1); index_=0; claim_.reset(); claimActive_=false; }
}
