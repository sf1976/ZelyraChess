#pragma once

#include "learning/learning_model.h"
#include <vector>

namespace zelyrachess::learning {

// 1.5.2: Interactive fundamentals courses covering board, coordinates, legal moves,
// special moves (castling, en passant, promotion), checkmate, draws (stalemate & rules),
// algebraic notation, clock & tournament rules — all verified against the chess core.
inline LearningCourse builtInFundamentalsCourse(bool german) {
    LearningCourse course;
    course.id = QStringLiteral("zelyra-fundamentals-v1");
    course.title = german ? QStringLiteral("Grundlagenkurs: Brett, Regeln, Sonderzüge & Uhr")
                          : QStringLiteral("Fundamentals: Board, Rules, Special Moves & Clock");
    course.description = german
        ? QStringLiteral("Interaktiver Komplettkurs zu Brett, Koordinaten, legalen Zügen, Sonderzügen, Matt, Remis, Notation sowie Schachuhr und Turnierregeln. Alle Stellungen und Züge werden direkt gegen den Schachkern geprüft.")
        : QStringLiteral("Interactive complete course on board, coordinates, legal moves, special moves, checkmate, draws, notation, clock, and tournament rules. Every position and move is verified against the chess core.");
    course.language = german ? QStringLiteral("de") : QStringLiteral("en");
    course.version = QStringLiteral("1.1.0");
    course.source = QStringLiteral("ZelyraChess Built-in Curriculum");
    course.license = QStringLiteral("CC-BY-SA-4.0");

    auto makeEx = [&](QString id, QString title, QString objective, QString fen,
                      QStringList uci, QStringList texts, QString kind, QString topic,
                      int difficulty, QString explanation,
                      bool reqMate = false, bool reqStalemate = false) {
        LearningExercise ex;
        ex.id = std::move(id);
        ex.title = std::move(title);
        ex.objective = std::move(objective);
        ex.fen = std::move(fen);
        ex.acceptedMovesUci = std::move(uci);
        ex.acceptedTextAnswers = std::move(texts);
        ex.exerciseKind = std::move(kind);
        ex.topic = std::move(topic);
        ex.difficulty = difficulty;
        ex.requireCheckmate = reqMate;
        ex.requireStalemate = reqStalemate;
        ex.explanation = std::move(explanation);
        ex.source = course.source;
        ex.license = course.license;
        ex.language = course.language;
        ex.dataVersion = course.version;
        return ex;
    };

    const QString startFen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

    // Chapter 1: Board & Coordinates
    LearningChapter chBoard;
    chBoard.id = QStringLiteral("ch-board-coordinates");
    chBoard.title = german ? QStringLiteral("Kapitel 1: Brett & Koordinaten")
                           : QStringLiteral("Chapter 1: Board & Coordinates");

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-board-setup");
        l.title = german ? QStringLiteral("Brettaufbau & Grundstellung")
                         : QStringLiteral("Board orientation & starting setup");
        l.objective = german ? QStringLiteral("Auf welchem Feld steht die weiße Dame in der Grundstellung? (Koordinate eingeben, z. B. d1)")
                             : QStringLiteral("On which square does the White queen start? (Enter coordinate, e.g. d1)");
        l.summary = german ? QStringLiteral("Merksatz: Unten rechts liegt immer ein helles Feld (h1 für Weiß), und die Dame steht auf ihrer eigenen Farbe.")
                           : QStringLiteral("Rule of thumb: A light square is always in the bottom-right corner (h1 for White), and the queen starts on her own color.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-coord-queen"),
            german ? QStringLiteral("Startfeld der weißen Dame") : QStringLiteral("White queen starting square"),
            l.objective,
            startFen,
            {},
            {QStringLiteral("d1")},
            QStringLiteral("coordinate"),
            QStringLiteral("coordinates"),
            1,
            german ? QStringLiteral("Richtig! Die weiße Dame startet auf dem hellen Feld d1, die schwarze Dame auf dem dunklen Feld d8.")
                   : QStringLiteral("Correct! The White queen starts on the light square d1, and the Black queen on the dark square d8.")));
        chBoard.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-coordinates-center");
        l.title = german ? QStringLiteral("Koordinaten & Zentrumsfelder")
                         : QStringLiteral("Coordinates & center squares");
        l.objective = german ? QStringLiteral("Ziehe den weißen Königsbauern zwei Felder ins Zentrum (e2e4 oder e4).")
                             : QStringLiteral("Advance the White king's pawn two squares into the center (e2e4 or e4).");
        l.summary = german ? QStringLiteral("Linien laufen von a bis h, Reihen von 1 bis 8. Die vier Zentrumsfelder sind d4, e4, d5 und e5.")
                           : QStringLiteral("Files run from a to h, ranks from 1 to 8. The four center squares are d4, e4, d5, and e5.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-coord-e2e4"),
            german ? QStringLiteral("Eröffnungszug ins Zentrum") : QStringLiteral("Opening move into the center"),
            l.objective,
            startFen,
            {QStringLiteral("e2e4")},
            {},
            QStringLiteral("move"),
            QStringLiteral("coordinates"),
            1,
            german ? QStringLiteral("e2-e4 besetzt das Zentrumsfeld e4 und öffnet Diagonalen für Dame und Läufer.")
                   : QStringLiteral("e2-e4 occupies the center square e4 and opens diagonals for the queen and bishop.")));
        chBoard.lessons.push_back(std::move(l));
    }

    // Chapter 2: Legal Moves & Check Defense
    LearningChapter chLegal;
    chLegal.id = QStringLiteral("ch-legal-moves");
    chLegal.title = german ? QStringLiteral("Kapitel 2: Legale Züge & Schachabwehr")
                           : QStringLiteral("Chapter 2: Legal Moves & Defending Check");

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-knight-jump");
        l.title = german ? QStringLiteral("Springerzug in der Grundstellung")
                         : QStringLiteral("Knight jump from the starting position");
        l.objective = german ? QStringLiteral("Entwickle den weißen Königsspringer auf sein natürlichstes Zentrumsfeld f3 (g1f3 oder Nf3).")
                             : QStringLiteral("Develop the White kingside knight to its natural square f3 (g1f3 or Nf3).");
        l.summary = german ? QStringLiteral("Der Springer ist die einzige Figur, die über eigene und gegnerische Figuren springen darf.")
                           : QStringLiteral("The knight is the only piece that can jump over friendly and opposing pieces.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-legal-nf3"),
            german ? QStringLiteral("Springerentwicklung nach f3") : QStringLiteral("Knight development to f3"),
            l.objective,
            startFen,
            {QStringLiteral("g1f3")},
            {QStringLiteral("sf3")},
            QStringLiteral("move"),
            QStringLiteral("legal-moves"),
            1,
            german ? QStringLiteral("Sg1-f3 springt über die eigene Bauernreihe und kontrolliert die Zentrumsfelder d4 und e5.")
                   : QStringLiteral("Ng1-f3 jumps over the pawns and controls the central squares d4 and e5.")));
        chLegal.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-escape-check");
        l.title = german ? QStringLiteral("Schachgebot regelkonform abwehren")
                         : QStringLiteral("Defending against check legally");
        l.objective = german ? QStringLiteral("Der weiße König steht im Schach durch den Turm auf e8. Schlage den Turm oder weiche regelkonform aus (z. B. d1e1).")
                             : QStringLiteral("The White king is in check from the rook on e8. Block or escape check legally (e.g. d1e1).");
        l.summary = german ? QStringLiteral("Im Schach sind nur drei Antworten legal: Angreifer schlagen, eine Figur dazwischenziehen oder mit dem König ausweichen.")
                           : QStringLiteral("When in check, only three responses are legal: capture the attacker, interpose a piece, or move the king to a safe square.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-legal-check-block"),
            german ? QStringLiteral("Schachgebot abwehren") : QStringLiteral("Block or evade check"),
            l.objective,
            QStringLiteral("4r1k1/5ppp/8/8/8/8/5PPP/3R1K2 w - - 0 1"),
            {QStringLiteral("d1e1"), QStringLiteral("f1g1")},
            {},
            QStringLiteral("move"),
            QStringLiteral("legal-moves"),
            2,
            german ? QStringLiteral("Sowohl Td1-e1 (Dazwischenziehen) als auch Kf1-g1 (Ausweichen) heben das Schachgebot regelkonform auf.")
                   : QStringLiteral("Both Rd1-e1 (interposing) and Kf1-g1 (stepping out of check) legally resolve the check.")));
        chLegal.lessons.push_back(std::move(l));
    }

    // Chapter 3: Special Moves
    LearningChapter chSpecial;
    chSpecial.id = QStringLiteral("ch-special-moves");
    chSpecial.title = german ? QStringLiteral("Kapitel 3: Sonderzüge (Rochade, En passant, Umwandlung)")
                             : QStringLiteral("Chapter 3: Special Moves (Castling, En Passant, Promotion)");

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-castling");
        l.title = german ? QStringLiteral("Kurze Rochade") : QStringLiteral("Kingside castling");
        l.objective = german ? QStringLiteral("Bringe den weißen König per kurzer Rochade in Sicherheit (e1g1 oder O-O).")
                             : QStringLiteral("Bring the White king to safety by castling kingside (e1g1 or O-O).");
        l.summary = german ? QStringLiteral("Rochieren ist nur erlaubt, wenn König und Turm noch nicht gezogen haben, die Felder dazwischen frei sind und der König weder im Schach steht noch über ein bedrohtes Feld zieht.")
                           : QStringLiteral("Castling is legal only if neither king nor rook has moved, the squares between them are empty, and the king is not in check and does not cross an attacked square.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-special-castle"),
            german ? QStringLiteral("Kurze Rochade ausführen") : QStringLiteral("Execute kingside castling"),
            l.objective,
            QStringLiteral("r1bqk2r/pppp1ppp/2n2n2/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4"),
            {QStringLiteral("e1g1")},
            {QStringLiteral("o-o"), QStringLiteral("0-0")},
            QStringLiteral("move"),
            QStringLiteral("special-moves"),
            2,
            german ? QStringLiteral("Die kurze Rochade (0-0 / e1g1) bringt den König auf g1 in Sicherheit und aktiviert den Turm auf f1.")
                   : QStringLiteral("Kingside castling (O-O / e1g1) shelters the king on g1 and activates the rook on f1.")));
        chSpecial.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-en-passant");
        l.title = german ? QStringLiteral("En passant (Schlagen im Vorübergehen)")
                         : QStringLiteral("En passant capture");
        l.objective = german ? QStringLiteral("Schwarz hat soeben d7-d5 gespielt. Schlage den Bauern en passant (e5d6 oder exd6).")
                             : QStringLiteral("Black has just played d7-d5. Capture the pawn en passant (e5d6 or exd6).");
        l.summary = german ? QStringLiteral("Zieht ein gegnerischer Bauer im Doppelschritt neben deinen Bauern auf der 5. (bzw. 4.) Reihe, darfst du ihn genau im unmittelbar nächsten Zug en passant schlagen.")
                           : QStringLiteral("When an opposing pawn advances two squares beside your pawn on the 5th (or 4th) rank, you may capture it en passant only on the very next move.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-special-ep"),
            german ? QStringLiteral("En-passant-Schlagzug") : QStringLiteral("En passant capture"),
            l.objective,
            QStringLiteral("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1"),
            {QStringLiteral("e5d6")},
            {},
            QStringLiteral("move"),
            QStringLiteral("special-moves"),
            2,
            german ? QStringLiteral("exd6 (e5d6) schlägt den schwarzen Bauern auf d5 im Vorübergehen – das Zielfeld ist das übersprungene Feld d6.")
                   : QStringLiteral("exd6 (e5d6) captures the Black pawn on d5 en passant by landing on the skipped square d6.")));
        chSpecial.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-underpromotion");
        l.title = german ? QStringLiteral("Unterverwandlung zum Springer")
                         : QStringLiteral("Underpromotion to a knight");
        l.objective = german ? QStringLiteral("Verwandle den Bauern auf e7 in einen Springer, um sofort Matt zu setzen (e7e8n).")
                             : QStringLiteral("Promote the pawn on e7 to a knight to deliver immediate checkmate (e7e8n).");
        l.summary = german ? QStringLiteral("Ein Bauer auf der letzten Reihe kann in Dame, Turm, Läufer oder Springer verwandelt werden – manchmal ist der Springer entscheidend.")
                           : QStringLiteral("A pawn reaching the last rank can promote to a queen, rook, bishop, or knight — sometimes a knight is decisive.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-special-underpromo"),
            german ? QStringLiteral("Springer-Unterverwandlung mit Matt") : QStringLiteral("Knight underpromotion mate"),
            l.objective,
            QStringLiteral("5brb/4Ppkp/8/6K1/8/8/8/8 w - - 0 1"),
            {QStringLiteral("e7e8n")},
            {},
            QStringLiteral("move"),
            QStringLiteral("special-moves"),
            3,
            german ? QStringLiteral("e8=S# (e7e8n) gibt ersticktes Schachmatt gegen den König auf g7! Eine Dame auf e8 würde nicht einmal Schach geben.")
                   : QStringLiteral("e8=N# (e7e8n) delivers smothered checkmate to the king on g7! Promoting to a queen wouldn't even give check."),
            /*reqMate=*/true));
        chSpecial.lessons.push_back(std::move(l));
    }

    // Chapter 4: Checkmate & Draws
    LearningChapter chMateDraw;
    chMateDraw.id = QStringLiteral("ch-mate-and-draw");
    chMateDraw.title = german ? QStringLiteral("Kapitel 4: Schachmatt & Remisarten")
                              : QStringLiteral("Chapter 4: Checkmate & Draws");

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-queen-mate");
        l.title = german ? QStringLiteral("Matt mit Dame & König")
                         : QStringLiteral("Checkmate with queen and king");
        l.objective = german ? QStringLiteral("Setze den schwarzen König mit Unterstützung des eigenen Königs in einem Zug matt (g6g7 oder Qg7#).")
                             : QStringLiteral("Deliver checkmate in one move with queen supported by your king (g6g7 or Qg7#).");
        l.summary = german ? QStringLiteral("Schachmatt liegt vor, wenn der König im Schach steht und kein einziger legaler Zug das Schach aufheben kann.")
                           : QStringLiteral("Checkmate occurs when the king is in check and no legal move can escape it.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-mate-queen"),
            german ? QStringLiteral("Damenmatt auf g7") : QStringLiteral("Queen checkmate on g7"),
            l.objective,
            QStringLiteral("7k/8/5KQ1/8/8/8/8/8 w - - 0 1"),
            {QStringLiteral("g6g7")},
            {},
            QStringLiteral("move"),
            QStringLiteral("checkmate"),
            1,
            german ? QStringLiteral("Dg7# ist Matt: Der weiße König auf f6 deckt die Dame, sodass Schwarz nicht schlagen und nicht fliehen kann.")
                   : QStringLiteral("Qg7# is checkmate: the White king on f6 protects the queen and takes away all escape squares."),
            /*reqMate=*/true));
        chMateDraw.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-stalemate");
        l.title = german ? QStringLiteral("Patt (Remis) erkennen")
                         : QStringLiteral("Recognizing stalemate (draw)");
        l.objective = german ? QStringLiteral("Welcher Zug der weißen Dame setzt den schwarzen König auf h8 ohne Schachgebot patt? (g5g6)")
                             : QStringLiteral("Which White queen move leaves the Black king on h8 with no legal moves and not in check? (g5g6)");
        l.summary = german ? QStringLiteral("Patt entsteht, wenn die Partei am Zug nicht im Schach steht, aber keinen einzigen legalen Zug hat. Die Partie endet sofort remis.")
                           : QStringLiteral("Stalemate occurs when the side to move is not in check yet has no legal move. The game ends immediately in a draw.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-draw-stalemate"),
            german ? QStringLiteral("Pattstellung erkennen") : QStringLiteral("Spotting a stalemate move"),
            l.objective,
            QStringLiteral("7k/5K2/8/6Q1/8/8/8/8 w - - 0 1"),
            {QStringLiteral("g5g6")},
            {},
            QStringLiteral("move"),
            QStringLiteral("draw"),
            2,
            german ? QStringLiteral("Dg6 nimmt dem König auf h8 alle Felder (g8, g7, h7), gibt aber kein Schach – sofortiges Patt (Remis). Im Gewinnfall unbedingt vermeiden!")
                   : QStringLiteral("Qg6 takes away g8, g7, and h7 without giving check — immediate stalemate (draw). Always watch out for this in winning endgames!"),
            /*reqMate=*/false,
            /*reqStalemate=*/true));
        chMateDraw.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-draw-rules");
        l.title = german ? QStringLiteral("50-Züge-Regel & dreimalige Stellungswiederholung")
                         : QStringLiteral("50-move rule & threefold repetition");
        l.objective = german ? QStringLiteral("Nach wie vielen vollen Zügen ohne Bauernzug und ohne Schlagzug darf Remis beansprucht werden? (Zahl eingeben, z. B. 50)")
                             : QStringLiteral("After how many full moves without a pawn move or capture may a draw be claimed? (Enter number, e.g. 50)");
        l.summary = german ? QStringLiteral("Neben Patt und unzureichendem Material führen auch dreimalige identische Stellungswiederholung und 50 Züge ohne Bauernzug/Schlag zum Remisanspruch.")
                           : QStringLiteral("Besides stalemate and insufficient material, threefold repetition and 50 moves without a pawn move or capture allow a draw claim.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-draw-50move"),
            german ? QStringLiteral("50-Züge-Regel") : QStringLiteral("50-move rule"),
            l.objective,
            QStringLiteral("8/8/4k3/8/8/4K3/8/8 w - - 98 100"),
            {},
            {QStringLiteral("50"), QStringLiteral("50 züge"), QStringLiteral("50 moves")},
            QStringLiteral("rule"),
            QStringLiteral("draw"),
            2,
            german ? QStringLiteral("Nach 50 vollen Zügen (100 Halbzügen) ohne Bauernzug oder Schlagzug kann Remis beansprucht werden; nach 75 Zügen tritt es automatisch ein.")
                   : QStringLiteral("After 50 full moves (100 plies) without a pawn move or capture, either side may claim a draw; after 75 moves it is automatic.")));
        chMateDraw.lessons.push_back(std::move(l));
    }

    // Chapter 5: Algebraic Notation, Clock & Tournament Rules
    LearningChapter chNotationClock;
    chNotationClock.id = QStringLiteral("ch-notation-and-clock");
    chNotationClock.title = german ? QStringLiteral("Kapitel 5: Notation, Schachuhr & Turnierregeln")
                                   : QStringLiteral("Chapter 5: Notation, Clock & Tournament Rules");

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-notation-san");
        l.title = german ? QStringLiteral("Algebraische Notation (SAN) lesen & schreiben")
                         : QStringLiteral("Reading & writing algebraic notation (SAN)");
        l.objective = german ? QStringLiteral("Wie lautet die Kurznotation (SAN) für die lange Rochade? (O-O-O oder 0-0-0)")
                             : QStringLiteral("What is the standard algebraic notation (SAN) for queenside castling? (O-O-O or 0-0-0)");
        l.summary = german ? QStringLiteral("In der algebraischen Notation stehen K/D/T/L/S (engl. K/Q/R/B/N) für Figuren, x für Schlagen, + für Schach, # für Matt, 0-0 für kurze und 0-0-0 für lange Rochade.")
                           : QStringLiteral("In algebraic notation, K/Q/R/B/N denote pieces, x denotes capture, + check, # checkmate, O-O kingside castling, and O-O-O queenside castling.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-notation-ooo"),
            german ? QStringLiteral("Symbol für lange Rochade") : QStringLiteral("Symbol for queenside castling"),
            l.objective,
            QStringLiteral("r3k2r/pppppppp/8/8/8/8/PPPPPPPP/R3K2R w KQkq - 0 1"),
            {QStringLiteral("e1c1")},
            {QStringLiteral("o-o-o"), QStringLiteral("0-0-0")},
            QStringLiteral("notation"),
            QStringLiteral("notation"),
            2,
            german ? QStringLiteral("0-0-0 (bzw. O-O-O, in UCI e1c1) bezeichnet die lange Rochade am Damenflügel.")
                   : QStringLiteral("O-O-O (or 0-0-0, UCI e1c1) denotes queenside castling.")));
        chNotationClock.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-clock-rules");
        l.title = german ? QStringLiteral("Schachuhr, Inkrement & Berührt–geführt")
                         : QStringLiteral("Chess clock, increment & touch-move");
        l.objective = german ? QStringLiteral("Bei einer Bedenkzeit von 15+10: Wie viele Sekunden Bonus (Inkrement) gibt es pro ausgeführtem Zug? (Zahl eingeben)")
                             : QStringLiteral("In a 15+10 time control, how many bonus seconds (increment) are added per completed move? (Enter number)");
        l.summary = german ? QStringLiteral("Turnierregeln im Überblick: Die Uhr wird mit derselben Hand gedrückt, mit der gezogen wurde. Absichtliches Berühren einer eigenen Figur verpflichtet zum Zug mit dieser Figur („Berührt – geführt“). Bei Zeitüberschreitung gewinnt der Gegner, sofern er noch mattsetzen kann.")
                           : QStringLiteral("Tournament basics: press the clock with the same hand used to move. Intentionally touching your own piece obliges you to move it (touch-move). Running out of time loses unless the opponent has no legal sequence to checkmate.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-clock-increment"),
            german ? QStringLiteral("Fischer-Inkrement verstehen") : QStringLiteral("Understanding Fischer increment"),
            l.objective,
            startFen,
            {},
            {QStringLiteral("10"), QStringLiteral("10s"), QStringLiteral("10 sekunden"), QStringLiteral("10 seconds")},
            QStringLiteral("rule"),
            QStringLiteral("clock-rules"),
            2,
            german ? QStringLiteral("15+10 bedeutet 15 Minuten Startbedenkzeit plus 10 Sekunden Fischer-Inkrement nach jedem abgeschlossenen Zug.")
                   : QStringLiteral("15+10 means 15 minutes base time plus 10 seconds Fischer increment added after each completed move.")));
        chNotationClock.lessons.push_back(std::move(l));
    }

    course.chapters.push_back(std::move(chBoard));
    course.chapters.push_back(std::move(chLegal));
    course.chapters.push_back(std::move(chSpecial));
    course.chapters.push_back(std::move(chMateDraw));
    course.chapters.push_back(std::move(chNotationClock));
    return course;
}

inline std::vector<LearningCourse> builtInAllCourses(bool german) {
    auto courses = builtInStarterCourses(german);
    courses.push_back(builtInFundamentalsCourse(german));
    return courses;
}

} // namespace zelyrachess::learning
