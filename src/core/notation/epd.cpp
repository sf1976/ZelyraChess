#include "core/notation/epd.h"

#include "core/notation/san.h"

#include <algorithm>
#include <array>

namespace zelyrachess::notation {
namespace {
constexpr std::string_view horizontalSpace = " \t";
constexpr std::size_t maxMovesPerOperation = 64;
constexpr std::size_t maxStringOperand = 255;

std::string_view trim(std::string_view text) {
    const auto first = text.find_first_not_of(horizontalSpace);
    if (first == std::string_view::npos) return {};
    return text.substr(first, text.find_last_not_of(horizontalSpace) - first + 1);
}

std::string_view takeWord(std::string_view& text) {
    text = trim(text);
    const auto end = text.find_first_of(horizontalSpace);
    const auto word = text.substr(0, end);
    text.remove_prefix(word.size());
    return word;
}

std::size_t operationEnd(std::string_view text) {
    bool quoted = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (quoted && text[i] == '\\' && i + 1 < text.size()) ++i;
        else if (text[i] == '"') quoted = !quoted;
        else if (!quoted && text[i] == ';') return i;
    }
    return std::string_view::npos;
}

bool printable(std::string_view text) {
    return std::ranges::all_of(text, [](unsigned char ch) { return ch >= 32 && ch <= 126; });
}

std::optional<std::string> stringOperand(std::string_view text) {
    if (text.size() < 2 || text.front() != '"' || text.back() != '"') return std::nullopt;
    text = text.substr(1, text.size() - 2);
    if (!printable(text)) return std::nullopt;
    std::string result;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '"') return std::nullopt;
        if (text[i] == '\\') {
            ++i;
            if (i == text.size() || (text[i] != '\\' && text[i] != '"')) return std::nullopt;
        }
        result += text[i];
    }
    if (result.size() > maxStringOperand) return std::nullopt;
    return result;
}

bool validMetadata(const std::optional<std::string>& text) {
    return !text || (text->size() <= maxStringOperand && printable(*text));
}

bool parseMoves(const chess::Position& position, std::string_view text, std::vector<chess::Move>& moves) {
    for (auto san = takeWord(text); !san.empty(); san = takeWord(text)) {
        if (moves.size() == maxMovesPerOperation) return false;
        const auto move = parseSan(position, san);
        if (!move || std::ranges::find(moves, *move) != moves.end()) return false;
        moves.push_back(*move);
    }
    return true;
}

std::optional<std::string> sanList(const chess::Position& position, std::span<const chess::Move> moves) {
    if (moves.size() > maxMovesPerOperation) return std::nullopt;
    std::vector<std::string> san;
    for (const auto& move : moves) {
        auto value = formatSan(position, move);
        if (!value) return std::nullopt;
        san.push_back(std::move(*value));
    }
    std::ranges::sort(san);
    if (std::adjacent_find(san.begin(), san.end()) != san.end()) return std::nullopt;
    std::string list;
    for (const auto& token : san) {
        if (!list.empty()) list += ' ';
        list += token;
    }
    return list;
}

bool disjoint(const EpdRecord& record) {
    return std::ranges::none_of(record.bestMoves, [&](const chess::Move& move) {
        return std::ranges::find(record.avoidMoves, move) != record.avoidMoves.end();
    });
}

void appendEpdString(std::string& line, std::string_view opcode, const std::string& text) {
    line += ' ';
    line += opcode;
    line += " \"";
    for (const auto ch : text) {
        if (ch == '"' || ch == '\\') line += '\\';
        line += ch;
    }
    line += "\";";
}

void appendCsvCell(std::string& csv, std::string_view text) {
    csv += '"';
    const auto significant = trim(text);
    if (!significant.empty() && std::string_view("=+-@").contains(significant.front())) csv += '\'';
    for (const auto ch : text) {
        if (ch == '"') csv += '"';
        csv += ch;
    }
    csv += '"';
}
} // namespace

std::expected<EpdRecord, EpdError::Reason> parseEpdRecord(std::string_view text) {
    using Reason = EpdError::Reason;
    if (text.size() > epdMaxLineBytes) return std::unexpected(Reason::Limit);
    std::string fen;
    for (int field = 0; field < 4; ++field) {
        const auto token = takeWord(text);
        if (token.empty()) return std::unexpected(Reason::Position);
        if (!fen.empty()) fen += ' ';
        fen += token;
    }
    constexpr std::array<std::string_view, 6> opcodes{"bm", "am", "id", "c0", "hmvc", "fmvn"};
    std::array<std::optional<std::string_view>, opcodes.size()> operands;
    while (!(text = trim(text)).empty()) {
        const auto end = operationEnd(text);
        if (end == std::string_view::npos) return std::unexpected(Reason::Operation);
        auto body = text.substr(0, end);
        text.remove_prefix(end + 1);
        const auto opcode = takeWord(body);
        const auto index = std::ranges::find(opcodes, opcode) - opcodes.begin();
        if (index == static_cast<std::ptrdiff_t>(opcodes.size())) return std::unexpected(Reason::Unsupported);
        if (operands[index]) return std::unexpected(Reason::Duplicate);
        operands[index] = trim(body);
    }
    const auto withoutPlus = [](std::string_view text) {
        return text.starts_with('+') ? text.substr(1) : text;
    };
    const auto half = withoutPlus(operands[4].value_or("0"));
    const auto full = withoutPlus(operands[5].value_or("1"));
    for (const auto number : {half, full})
        if (number.empty() || number.find_first_not_of("0123456789") != std::string_view::npos)
            return std::unexpected(Reason::Operand);
    fen += ' ';
    fen += half;
    fen += ' ';
    fen += full;
    auto position = chess::Position::fromValidatedFen(fen);
    if (!position || full.find_first_not_of('0') == std::string_view::npos)
        return std::unexpected(Reason::Position);

    EpdRecord record{std::move(*position), {}, {}, {}, {}};
    if ((operands[0] && !parseMoves(record.position, *operands[0], record.bestMoves)) ||
        (operands[1] && !parseMoves(record.position, *operands[1], record.avoidMoves)) || !disjoint(record))
        return std::unexpected(Reason::Move);
    if (operands[2] && !(record.id = stringOperand(*operands[2]))) return std::unexpected(Reason::Operand);
    if (operands[3] && !operands[3]->empty() && !(record.comment = stringOperand(*operands[3])))
        return std::unexpected(Reason::Operand);
    return record;
}

std::expected<std::vector<EpdRecord>, EpdError> parseEpd(std::string_view text) {
    using Reason = EpdError::Reason;
    if (text.size() > epdMaxBytes) return std::unexpected(EpdError{Reason::Limit});
    if (text.starts_with("\xef\xbb\xbf")) text.remove_prefix(3);
    std::vector<EpdRecord> records;
    for (std::size_t line = 1; !text.empty(); ++line) {
        const auto end = text.find('\n');
        auto input = text.substr(0, end);
        text.remove_prefix(input.size() + (end != std::string_view::npos));
        if (input.ends_with('\r')) input.remove_suffix(1);
        if (input.size() > epdMaxLineBytes) return std::unexpected(EpdError{Reason::Limit, line});
        if (trim(input).empty()) continue;
        if (records.size() == epdMaxLines) return std::unexpected(EpdError{Reason::Limit, line});
        auto record = parseEpdRecord(input);
        if (!record) return std::unexpected(EpdError{record.error(), line});
        records.push_back(std::move(*record));
    }
    if (records.empty()) return std::unexpected(EpdError{Reason::Empty});
    return records;
}

std::optional<std::string> formatEpdRecord(const EpdRecord& record) {
    const auto& position = record.position;
    if (position.isChess960() || !position.structurallyValid() || !disjoint(record) ||
        !validMetadata(record.id) || !validMetadata(record.comment)) return std::nullopt;
    const auto best = sanList(position, record.bestMoves);
    const auto avoid = sanList(position, record.avoidMoves);
    if (!best || !avoid) return std::nullopt;
    const auto fen = position.toFen();
    const auto fullAt = fen.rfind(' ');
    const auto halfAt = fen.rfind(' ', fullAt - 1);
    std::string text = fen.substr(0, halfAt);
    const auto half = fen.substr(halfAt + 1, fullAt - halfAt - 1);
    const auto full = fen.substr(fullAt + 1);
    if (!avoid->empty()) text += " am " + *avoid + ';';
    if (!best->empty()) text += " bm " + *best + ';';
    if (record.comment) appendEpdString(text, "c0", *record.comment);
    if (full != "1") text += " fmvn " + full + ';';
    if (half != "0") text += " hmvc " + half + ';';
    if (record.id) appendEpdString(text, "id", *record.id);
    if (text.size() > epdMaxLineBytes) return std::nullopt;
    return text;
}

std::optional<std::string> formatEpd(std::span<const EpdRecord> records) {
    if (records.empty() || records.size() > epdMaxLines) return std::nullopt;
    std::string text;
    for (const auto& record : records) {
        const auto line = formatEpdRecord(record);
        if (!line || text.size() + line->size() + 1 > epdMaxBytes) return std::nullopt;
        text += *line;
        text += '\n';
    }
    return text;
}

std::optional<std::string> formatPositionTestCsv(std::span<const EpdRecord> records) {
    if (records.empty() || records.size() > epdMaxLines) return std::nullopt;
    std::string csv = "id,fen,best_moves,avoid_moves,comment\r\n";
    for (const auto& record : records) {
        const auto& position = record.position;
        if (position.isChess960() || !position.structurallyValid() || !disjoint(record) ||
            !validMetadata(record.id) || !validMetadata(record.comment)) return std::nullopt;
        const auto best = sanList(position, record.bestMoves);
        const auto avoid = sanList(position, record.avoidMoves);
        if (!best || !avoid) return std::nullopt;
        appendCsvCell(csv, record.id.value_or(""));
        csv += ',';
        appendCsvCell(csv, position.toFen());
        csv += ',';
        appendCsvCell(csv, *best);
        csv += ',';
        appendCsvCell(csv, *avoid);
        csv += ',';
        appendCsvCell(csv, record.comment.value_or(""));
        csv += "\r\n";
    }
    return csv;
}

} // namespace zelyrachess::notation
