#include "core/notation/pgn.h"

#include "core/notation/san.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <limits>
#include <sstream>
#include <string>
#include <utility>

namespace zelyrachess::notation {
namespace {

constexpr std::size_t kMaxInputBytes = 8U * 1024U * 1024U;
constexpr std::size_t kMaxTokens = 1'000'000;
constexpr std::size_t kMaxCommentBytes = 64U * 1024U;
constexpr std::size_t kMaxPlies = 250'000;
constexpr std::size_t kMaxVariationDepth = 32;
constexpr std::string_view kStartFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

enum class TokenKind { Tag, Comment, Symbol, MoveNumber, Nag, Open, Close };
struct Token {
    TokenKind kind;
    std::size_t offset;
    std::string first;
    std::string second;
};
struct LexResult {
    std::vector<Token> tokens;
    std::optional<PgnError> error;
};

bool isResult(std::string_view value) {
    return value == "1-0" || value == "0-1" || value == "1/2-1/2" || value == "*";
}

bool isTagCharacter(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '_';
}

LexResult lex(std::string_view input) {
    LexResult result;
    std::size_t i = 0;
    auto fail = [&](std::size_t offset, std::string message) {
        result.error = PgnError{offset, std::move(message)};
    };
    auto add = [&](Token token) {
        if (result.tokens.size() >= kMaxTokens) {
            fail(token.offset, "PGN exceeds the token limit");
            return false;
        }
        result.tokens.push_back(std::move(token));
        return true;
    };
    while (i < input.size() && !result.error) {
        const unsigned char c = static_cast<unsigned char>(input[i]);
        if (std::isspace(c)) { ++i; continue; }
        const std::size_t start = i;
        if (input[i] == '[') {
            ++i;
            while (i < input.size() && std::isspace(static_cast<unsigned char>(input[i]))) ++i;
            const std::size_t nameStart = i;
            while (i < input.size()) {
                const unsigned char n = static_cast<unsigned char>(input[i]);
                if (!isTagCharacter(n)) break;
                ++i;
            }
            if (i == nameStart) { fail(start, "Invalid or missing PGN tag name"); break; }
            std::string name(input.substr(nameStart, i - nameStart));
            if (i >= input.size() || !std::isspace(static_cast<unsigned char>(input[i]))) {
                fail(i, "Expected whitespace after PGN tag name"); break;
            }
            while (i < input.size() && std::isspace(static_cast<unsigned char>(input[i]))) ++i;
            if (i >= input.size() || input[i] != '"') { fail(i, "Expected quoted PGN tag value"); break; }
            ++i;
            std::string value;
            bool closed = false;
            while (i < input.size()) {
                const char ch = input[i++];
                if (ch == '"') { closed = true; break; }
                if (ch == '\\') {
                    if (i >= input.size() || (input[i] != '\\' && input[i] != '"')) {
                        fail(i - 1, "Invalid escape in PGN tag value"); break;
                    }
                    value.push_back(input[i++]);
                } else value.push_back(ch);
                if (value.size() > kMaxCommentBytes) { fail(start, "PGN tag value exceeds 64 KiB"); break; }
            }
            if (result.error) break;
            if (!closed) { fail(start, "Unterminated PGN tag value"); break; }
            while (i < input.size() && std::isspace(static_cast<unsigned char>(input[i]))) ++i;
            if (i >= input.size() || input[i] != ']') { fail(i, "Expected ']' after PGN tag pair"); break; }
            ++i;
            add(Token{TokenKind::Tag, start, std::move(name), std::move(value)});
            continue;
        }
        if (input[i] == '{') {
            ++i;
            std::string comment;
            bool closed = false;
            while (i < input.size()) {
                char ch = input[i++];
                if (ch == '}' ) { closed = true; break; }
                if (ch == '\\' && i < input.size() && input[i] == '}') { comment.push_back('}'); ++i; }
                else comment.push_back(ch);
                if (comment.size() > kMaxCommentBytes) { fail(start, "PGN comment exceeds 64 KiB"); break; }
            }
            if (result.error) break;
            if (!closed) { fail(start, "Unterminated brace comment"); break; }
            add(Token{TokenKind::Comment, start, std::move(comment), {}});
            continue;
        }
        if (input[i] == ';') {
            ++i;
            const std::size_t textStart = i;
            while (i < input.size() && input[i] != '\n' && input[i] != '\r') ++i;
            if (i - textStart > kMaxCommentBytes) { fail(start, "PGN comment exceeds 64 KiB"); break; }
            add(Token{TokenKind::Comment, start, std::string(input.substr(textStart, i - textStart)), {}});
            continue;
        }
        if (input[i] == '(') { ++i; add(Token{TokenKind::Open, start, {}, {}}); continue; }
        if (input[i] == ')') { ++i; add(Token{TokenKind::Close, start, {}, {}}); continue; }
        if (input[i] == '$') {
            ++i;
            const std::size_t digits = i;
            while (i < input.size() && std::isdigit(static_cast<unsigned char>(input[i]))) ++i;
            if (i == digits) { fail(start, "Expected a numeric annotation glyph after '$'"); break; }
            unsigned nag = 0;
            auto [end, ec] = std::from_chars(input.data() + digits, input.data() + i, nag);
            if (ec != std::errc{} || end != input.data() + i || nag > 255) { fail(start, "NAG must be between $0 and $255"); break; }
            add(Token{TokenKind::Nag, start, std::to_string(nag), {}});
            continue;
        }
        if (std::isdigit(c)) {
            std::size_t endDigits = i;
            while (endDigits < input.size() && std::isdigit(static_cast<unsigned char>(input[endDigits]))) ++endDigits;
            if (endDigits < input.size() && input[endDigits] == '.') {
                i = endDigits;
                while (i < input.size() && input[i] == '.') ++i;
                add(Token{TokenKind::MoveNumber, start, std::string(input.substr(start, i - start)), {}});
                continue;
            }
        }
        while (i < input.size()) {
            const char ch = input[i];
            if (std::isspace(static_cast<unsigned char>(ch)) || ch == '[' || ch == ']' || ch == '(' || ch == ')' ||
                ch == '{' || ch == '}' || ch == ';' || ch == '$') break;
            if (ch == '.' && i > start && std::all_of(input.begin() + static_cast<std::ptrdiff_t>(start),
                                                      input.begin() + static_cast<std::ptrdiff_t>(i),
                                                      [](unsigned char digit) { return std::isdigit(digit); })) break;
            ++i;
        }
        if (i == start) { fail(start, "Unexpected character in PGN"); break; }
        add(Token{TokenKind::Symbol, start, std::string(input.substr(start, i - start)), {}});
    }
    return result;
}

std::optional<unsigned> fullmoveNumber(const chess::Position& position) {
    const std::string fen = position.toFen();
    std::size_t begin = 0;
    for (int field = 0; field < 5; ++field) {
        begin = fen.find(' ', begin);
        if (begin == std::string::npos) return std::nullopt;
        ++begin;
    }
    unsigned value = 0;
    const auto [end, ec] = std::from_chars(fen.data() + begin, fen.data() + fen.size(), value);
    if (ec != std::errc{} || end != fen.data() + fen.size() || value == 0) return std::nullopt;
    return value;
}

struct ParseLineResult {
    PgnLine line;
    chess::Position endPosition;
    bool closed = false;
    std::optional<std::string> result;
    std::optional<PgnError> error;
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

    PgnParseResult parse() {
        if (tokens_.empty()) return failure(0, "PGN input contains no game");
        PgnGame game{ {}, *chess::Position::fromFen(kStartFen), {}, "*" };
        std::size_t tagBytes = 0;
        while (peek() && peek()->kind == TokenKind::Tag) {
            const Token token = *take();
            if (tagBytes > 256U * 1024U - std::min<std::size_t>(256U * 1024U, token.first.size() + token.second.size()))
                return failure(token.offset, "PGN tag section exceeds 256 KiB");
            tagBytes += token.first.size() + token.second.size();
            if (!validTagName(token.first)) return failure(token.offset, "Invalid PGN tag name");
            if (std::any_of(game.tags.begin(), game.tags.end(), [&](const PgnTag& tag) { return tag.name == token.first; }))
                return failure(token.offset, "Duplicate PGN tag: " + token.first);
            game.tags.push_back({token.first, token.second});
        }
        const auto* setup = findTag(game.tags, "SetUp");
        const auto* fen = findTag(game.tags, "FEN");
        const auto* variant = findTag(game.tags, "Variant");
        if (variant && variant->value != "Standard" && variant->value != "Chess960")
            return failure(0, "Unsupported PGN variant: " + variant->value);
        bool fileCastlingRights = false;
        if (fen) {
            std::istringstream fields(fen->value);
            std::string boardField, sideField, rightsField;
            if (fields >> boardField >> sideField >> rightsField)
                fileCastlingRights = rightsField.find_first_of("ABCDEFGHabcdefgh") != std::string::npos;
        }
        const bool chess960 = (variant && variant->value == "Chess960") || fileCastlingRights;
        if (variant && variant->value == "Standard" && fileCastlingRights)
            return failure(0, "Standard PGN variant cannot use Chess960 file-letter castling rights");
        if ((setup && setup->value != "0" && setup->value != "1") ||
            (fen && (!setup || setup->value != "1")) || (setup && setup->value == "1" && !fen))
            return failure(0, "SetUp and FEN tags are inconsistent");
        if (variant && variant->value == "Chess960" && !fen)
            return failure(0, "Chess960 PGN requires SetUp=\"1\" and a FEN tag");
        if (fen) {
            auto initial = chess::Position::fromValidatedFen(fen->value, chess960);
            if (!initial) return failure(0, "FEN tag is not a structurally valid position");
            game.initialPosition = *initial;
        }
        auto parsed = parseLine(game.initialPosition, false, 0);
        if (parsed.error) return {std::nullopt, std::move(parsed.error)};
        game.mainline = std::move(parsed.line);
        if (parsed.result) {
            game.result = *parsed.result;
            game.hasExplicitResult = true;
        }
        while (peek() && peek()->kind == TokenKind::Comment) ++index_;
        if (peek()) return failure(peek()->offset, "Unexpected token after PGN game");
        if (const auto* resultTag = findTag(game.tags, "Result"); resultTag && resultTag->value != game.result)
            return failure(0, "Result tag does not match the movetext result");
        return {std::move(game), std::nullopt};
    }

private:
    static bool validTagName(std::string_view name) {
        return !name.empty() && std::all_of(name.begin(), name.end(), isTagCharacter);
    }
    static const PgnTag* findTag(const std::vector<PgnTag>& tags, std::string_view name) {
        const auto it = std::find_if(tags.begin(), tags.end(), [&](const PgnTag& tag) { return tag.name == name; });
        return it == tags.end() ? nullptr : &*it;
    }
    const Token* peek() const { return index_ < tokens_.size() ? &tokens_[index_] : nullptr; }
    const Token* take() { return index_ < tokens_.size() ? &tokens_[index_++] : nullptr; }
    PgnParseResult failure(std::size_t offset, std::string message) const {
        return {std::nullopt, PgnError{offset, std::move(message)}};
    }
    ParseLineResult lineFailure(const chess::Position& position, std::size_t offset, std::string message) const {
        return {{}, position, false, std::nullopt, PgnError{offset, std::move(message)}};
    }
    static std::optional<unsigned> annotationSuffix(std::string& san) {
        if (san.empty()) return std::nullopt;
        const char last = san.back();
        if (last != '!' && last != '?') return std::nullopt;
        san.pop_back();
        if (!san.empty() && (san.back() == '!' || san.back() == '?')) {
            const char prior = san.back(); san.pop_back();
            if (prior == '!' && last == '!') return 3;
            if (prior == '?' && last == '?') return 4;
            if (prior == '!' && last == '?') return 5;
            return 6;
        }
        return last == '!' ? 1U : 2U;
    }
    std::optional<PgnError> validateMoveNumber(const Token& token, const chess::Position& position) const {
        const auto dots = token.first.find('.');
        const auto numberText = std::string_view(token.first).substr(0, dots);
        const auto dotCount = token.first.size() - dots;
        unsigned number = 0;
        const auto [end, ec] = std::from_chars(numberText.data(), numberText.data() + numberText.size(), number);
        const auto expected = fullmoveNumber(position);
        if (ec != std::errc{} || end != numberText.data() + numberText.size() || !expected || number != *expected ||
            (dotCount != 1 && dotCount != 3) || (position.sideToMove() == 'w' && dotCount != 1) ||
            (position.sideToMove() == 'b' && dotCount != 3))
            return PgnError{token.offset, "Move number does not match the current side and position"};
        return std::nullopt;
    }
    ParseLineResult parseLine(const chess::Position& initial, bool nested, std::size_t depth) {
        if (depth > kMaxVariationDepth) return lineFailure(initial, peek() ? peek()->offset : 0, "PGN variation nesting exceeds 32");
        ParseLineResult result{{}, initial, false, std::nullopt, std::nullopt};
        chess::Position position = initial;
        std::optional<chess::Position> lastBefore;
        while (const Token* token = peek()) {
            if (token->kind == TokenKind::Comment) {
                take();
                if (result.line.plies.empty()) result.line.leadingComments.push_back(token->first);
                else result.line.plies.back().comments.push_back(token->first);
                continue;
            }
            if (token->kind == TokenKind::Open) {
                if (result.line.plies.empty() || !lastBefore)
                    return lineFailure(position, token->offset, "RAV has no preceding move to replace");
                take();
                auto variation = parseLine(*lastBefore, true, depth + 1);
                if (variation.error) return variation;
                if (!variation.closed || variation.line.plies.empty())
                    return lineFailure(position, token->offset, "RAV must contain at least one move and a closing ')'");
                result.line.plies.back().variations.push_back(std::move(variation.line));
                continue;
            }
            if (token->kind == TokenKind::Close) {
                if (!nested) return lineFailure(position, token->offset, "Unmatched ')' in PGN movetext");
                if (result.line.plies.empty()) return lineFailure(position, token->offset, "Empty PGN variation");
                take(); result.closed = true; result.endPosition = position; return result;
            }
            if (token->kind == TokenKind::MoveNumber) {
                take();
                if (auto error = validateMoveNumber(*token, position)) return {{}, position, false, std::nullopt, std::move(error)};
                continue;
            }
            if (token->kind == TokenKind::Nag) {
                if (result.line.plies.empty()) return lineFailure(position, token->offset, "NAG has no preceding move");
                take();
                unsigned value = 0;
                std::from_chars(token->first.data(), token->first.data() + token->first.size(), value);
                result.line.plies.back().nags.push_back(value);
                continue;
            }
            if (token->kind == TokenKind::Tag) return lineFailure(position, token->offset, "PGN tag pair appears after movetext began");
            if (token->kind != TokenKind::Symbol) return lineFailure(position, token->offset, "Unexpected PGN token");
            if (isResult(token->first)) {
                if (nested) return lineFailure(position, token->offset, "Game result cannot appear inside a RAV");
                if (result.line.plies.empty() && token->first != "*")
                    return lineFailure(position, token->offset, "A decisive result requires at least one move");
                result.result = token->first;
                take(); result.endPosition = position; return result;
            }
            if (totalPlies_ >= kMaxPlies) return lineFailure(position, token->offset, "PGN exceeds the 250,000-ply limit");
            std::string san = token->first;
            const auto nag = annotationSuffix(san);
            const auto move = parseSan(position, san);
            if (!move) return lineFailure(position, token->offset, "Illegal or invalid SAN move: " + token->first);
            const auto next = position.played(*move);
            if (!next) return lineFailure(position, token->offset, "SAN move could not be applied");
            PgnPly ply{*move, {}, {}, {}};
            if (nag) ply.nags.push_back(*nag);
            result.line.plies.push_back(std::move(ply));
            ++totalPlies_;
            lastBefore = position;
            position = *next;
            take();
        }
        if (nested) return lineFailure(position, tokens_.empty() ? 0 : tokens_.back().offset, "Unterminated PGN variation");
        result.endPosition = position;
        return result;
    }

    std::vector<Token> tokens_;
    std::size_t index_ = 0;
    std::size_t totalPlies_ = 0;
};

bool validTagName(std::string_view name) {
    return !name.empty() && std::all_of(name.begin(), name.end(), isTagCharacter);
}

void setError(PgnError* error, std::string message) {
    if (error) *error = PgnError{0, std::move(message)};
}

std::string escapedTag(std::string_view value) {
    std::string escaped;
    for (char c : value) {
        if (c == '\\' || c == '"') escaped.push_back('\\');
        escaped.push_back(c);
    }
    return escaped;
}

std::string fenForPgn(const chess::Position& position) {
    const auto fen = position.toFen();
    if (!position.isChess960()) return fen;
    std::istringstream input(fen);
    std::string board, side, rights, ep, halfmove, fullmove;
    if (!(input >> board >> side >> rights >> ep >> halfmove >> fullmove)) return fen;
    if (rights == "-") return fen;
    bool whiteKingSide = false, whiteQueenSide = false;
    bool blackKingSide = false, blackQueenSide = false;
    for (const char right : rights) {
        if (right >= 'A' && right <= 'H') {
            const int rookFile = right - 'A';
            int kingFile = -1;
            for (int file = 0; file < 8; ++file) if (position.at(file, 0) == 'K') { kingFile = file; break; }
            if (kingFile >= 0) (rookFile > kingFile ? whiteKingSide : whiteQueenSide) = true;
        } else if (right >= 'a' && right <= 'h') {
            const int rookFile = right - 'a';
            int kingFile = -1;
            for (int file = 0; file < 8; ++file) if (position.at(file, 7) == 'k') { kingFile = file; break; }
            if (kingFile >= 0) (rookFile > kingFile ? blackKingSide : blackQueenSide) = true;
        } else if (right == 'K') whiteKingSide = true;
        else if (right == 'Q') whiteQueenSide = true;
        else if (right == 'k') blackKingSide = true;
        else if (right == 'q') blackQueenSide = true;
    }
    std::string xfenRights;
    if (whiteKingSide) xfenRights += 'K';
    if (whiteQueenSide) xfenRights += 'Q';
    if (blackKingSide) xfenRights += 'k';
    if (blackQueenSide) xfenRights += 'q';
    if (xfenRights.empty()) xfenRights = "-";
    return board + ' ' + side + ' ' + xfenRights + ' ' + ep + ' ' + halfmove + ' ' + fullmove;
}

std::string escapedComment(std::string_view value) {
    std::string escaped;
    for (char c : value) {
        if (c == '}') escaped.push_back('\\');
        escaped.push_back(c);
    }
    return escaped;
}

class Formatter {
public:
    explicit Formatter(PgnError* error) : error_(error) {}
    std::optional<std::string> format(const PgnGame& game) {
        if (!isResult(game.result)) { setError(error_, "Invalid PGN game result"); return std::nullopt; }
        if (!game.initialPosition.structurallyValid()) { setError(error_, "Initial position is structurally invalid"); return std::nullopt; }
        std::vector<PgnTag> tags = game.tags;
        std::size_t tagBytes = 0;
        if (tags.size() > kMaxTokens) { setError(error_, "PGN exceeds the tag count limit"); return std::nullopt; }
        for (std::size_t i = 0; i < tags.size(); ++i) {
            if (!validTagName(tags[i].name)) { setError(error_, "Invalid PGN tag name"); return std::nullopt; }
            if (tags[i].value.size() > kMaxCommentBytes || tagBytes > 256U * 1024U -
                std::min<std::size_t>(256U * 1024U, tags[i].name.size() + tags[i].value.size())) {
                setError(error_, "PGN tag section exceeds its size limit"); return std::nullopt;
            }
            tagBytes += tags[i].name.size() + tags[i].value.size();
            if (std::any_of(tags.begin(), tags.begin() + static_cast<std::ptrdiff_t>(i),
                            [&](const PgnTag& tag) { return tag.name == tags[i].name; })) {
                setError(error_, "Duplicate PGN tag: " + tags[i].name); return std::nullopt;
            }
        }
        auto variantIt = std::find_if(tags.begin(), tags.end(), [](const PgnTag& tag) { return tag.name == "Variant"; });
        if (variantIt == tags.end() && game.initialPosition.isChess960())
            tags.push_back({"Variant", "Chess960"});
        else if (variantIt != tags.end() &&
                 variantIt->value != (game.initialPosition.isChess960() ? "Chess960" : "Standard")) {
            setError(error_, "Variant tag does not match the initial position"); return std::nullopt;
        }
        auto resultTag = std::find_if(tags.begin(), tags.end(), [](const PgnTag& tag) { return tag.name == "Result"; });
        if (resultTag == tags.end()) tags.push_back({"Result", game.result});
        else if (resultTag->value != game.result) { setError(error_, "Result tag does not match the game result"); return std::nullopt; }
        const auto startPosition = chess::Position::fromValidatedFen(kStartFen);
        const bool standardInitialPosition = startPosition && startPosition->toFen() == game.initialPosition.toFen();
        auto setupIt = std::find_if(tags.begin(), tags.end(), [](const PgnTag& tag) { return tag.name == "SetUp"; });
        auto fenIt = std::find_if(tags.begin(), tags.end(), [](const PgnTag& tag) { return tag.name == "FEN"; });
        if (!standardInitialPosition && fenIt == tags.end()) {
            if (setupIt != tags.end() && setupIt->value != "1") {
                setError(error_, "Non-standard initial position requires SetUp=\"1\""); return std::nullopt;
            }
            if (setupIt == tags.end()) tags.push_back({"SetUp", "1"});
            tags.push_back({"FEN", fenForPgn(game.initialPosition)});
        }
        const auto* fenTag = std::find_if(tags.begin(), tags.end(), [](const PgnTag& tag) { return tag.name == "FEN"; }) == tags.end()
            ? nullptr : &*std::find_if(tags.begin(), tags.end(), [](const PgnTag& tag) { return tag.name == "FEN"; });
        const auto* setupTag = std::find_if(tags.begin(), tags.end(), [](const PgnTag& tag) { return tag.name == "SetUp"; }) == tags.end()
            ? nullptr : &*std::find_if(tags.begin(), tags.end(), [](const PgnTag& tag) { return tag.name == "SetUp"; });
        const auto parsedFen = fenTag
            ? chess::Position::fromValidatedFen(fenTag->value, game.initialPosition.isChess960())
            : std::optional<chess::Position>{};
        if ((fenTag && (!setupTag || setupTag->value != "1")) || (setupTag && setupTag->value == "1" && !fenTag) ||
            (fenTag && (!parsedFen || parsedFen->toFen() != game.initialPosition.toFen()))) {
            setError(error_, "SetUp/FEN tags do not describe the initial position"); return std::nullopt;
        }
        tagBytes = 0;
        for (const auto& tag : tags) {
            if (tag.value.size() > kMaxCommentBytes || tagBytes > 256U * 1024U -
                std::min<std::size_t>(256U * 1024U, tag.name.size() + tag.value.size())) {
                setError(error_, "PGN tag section exceeds its size limit"); return std::nullopt;
            }
            tagBytes += tag.name.size() + tag.value.size();
        }
        std::string output;
        for (const auto& tag : tags)
            if (!append(output, "[" + tag.name + " \"" + escapedTag(tag.value) + "\"]\n")) return std::nullopt;
        if (!append(output, "\n")) return std::nullopt;
        chess::Position position = game.initialPosition;
        std::size_t emittedPlies = 0;
        if (!writeLine(game.mainline, position, 0, emittedPlies, output)) return std::nullopt;
        if (!output.empty() && output.back() != '\n' && !append(output, " ")) return std::nullopt;
        if (!append(output, game.result) || !append(output, "\n")) return std::nullopt;
        return output;
    }
private:
    bool append(std::string& output, std::string_view text) {
        if (text.size() > kMaxInputBytes - std::min(kMaxInputBytes, output.size())) {
            setError(error_, "Serialized PGN exceeds 8 MiB"); return false;
        }
        output.append(text);
        return true;
    }
    bool writeComment(std::string_view comment, std::string& output) {
        if (comment.size() > kMaxCommentBytes) { setError(error_, "PGN comment exceeds 64 KiB"); return false; }
        const auto escaped = escapedComment(comment);
        return append(output, "{") && append(output, escaped) && append(output, "}");
    }
    bool writeLine(const PgnLine& line, chess::Position position, std::size_t depth,
                   std::size_t& total, std::string& output) {
        if (depth > kMaxVariationDepth) { setError(error_, "PGN variation nesting exceeds 32"); return false; }
        for (const auto& comment : line.leadingComments) {
            if (!writeComment(comment, output)) return false;
            output.push_back(' ');
        }
        for (std::size_t i = 0; i < line.plies.size(); ++i) {
            const auto& ply = line.plies[i];
            if (++total > kMaxPlies) { setError(error_, "PGN exceeds the 250,000-ply limit"); return false; }
            const auto number = fullmoveNumber(position);
            if (!number) { setError(error_, "Could not read fullmove number from position"); return false; }
            if (position.sideToMove() == 'w' || i == 0) {
                if (!append(output, std::to_string(*number)) ||
                    !append(output, position.sideToMove() == 'w' ? ". " : "... ")) return false;
            }
            const auto san = formatSan(position, ply.move);
            if (!san) { setError(error_, "PGN tree contains an illegal move"); return false; }
            if (!append(output, *san)) return false;
            const auto before = position;
            const auto next = position.played(ply.move);
            if (!next) { setError(error_, "PGN move could not be applied"); return false; }
            for (const unsigned nag : ply.nags) {
                if (nag > 255) { setError(error_, "NAG is outside the PGN $0 to $255 range"); return false; }
                if (!append(output, " $" + std::to_string(nag))) return false;
            }
            for (const auto& comment : ply.comments) {
                if (!append(output, " ")) return false;
                if (!writeComment(comment, output)) return false;
            }
            for (const auto& variation : ply.variations) {
                if (variation.plies.empty()) { setError(error_, "PGN variation must contain a move"); return false; }
                if (!append(output, " (")) return false;
                if (!writeLine(variation, before, depth + 1, total, output)) return false;
                if (!append(output, ")")) return false;
            }
            if (!append(output, " ")) return false;
            position = *next;
        }
        return true;
    }
    PgnError* error_;
};

} // namespace

PgnParseResult parsePgn(std::string_view input) {
    if (input.size() > kMaxInputBytes) return {std::nullopt, PgnError{kMaxInputBytes, "PGN input exceeds 8 MiB"}};
    auto tokens = lex(input);
    if (tokens.error) return {std::nullopt, std::move(tokens.error)};
    return Parser(std::move(tokens.tokens)).parse();
}

std::optional<std::string> formatPgn(const PgnGame& game, PgnError* error) {
    return Formatter(error).format(game);
}

} // namespace zelyrachess::notation
