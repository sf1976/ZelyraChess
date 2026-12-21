#pragma once

#include "learning/fundamentals_courses.h"
#include "learning/learning_model.h"
#include <vector>

namespace zelyrachess::learning {

// 1.5.5: Expanded training modules (tactics, mating patterns, coordinates, candidate moves,
// calculation, defense, attack, time management, pawn structures, position evaluation).
inline LearningCourse builtInAdvancedTrainingCourse(bool german) {
    LearningCourse course;
    course.id = QStringLiteral("zelyra-training-modules-v1");
    course.title = german ? QStringLiteral("Trainingsmodule: Taktik, Berechnung, Angriff & Bewertung")
                          : QStringLiteral("Training Modules: Tactics, Calculation, Attack & Evaluation");
    course.description = german
        ? QStringLiteral("Zehn systematische Trainingsmodule für Taktik, Mattbilder, Koordinaten, Kandidatenzüge, Variantenberechnung, Verteidigung, Angriff, Zeitmanagement, Bauernstrukturen und Stellungsbewertung.")
        : QStringLiteral("Ten structured training modules covering tactics, mating patterns, coordinates, candidate moves, calculation, defense, attack, time management, pawn structures, and evaluation.");
    course.language = german ? QStringLiteral("de") : QStringLiteral("en");
    course.version = QStringLiteral("1.0.0");
    course.source = QStringLiteral("ZelyraChess Built-in Curriculum");
    course.license = QStringLiteral("CC-BY-SA-4.0");

    auto makeEx = [&](QString id, QString title, QString objective, QString fen,
                      QStringList uci, QStringList texts, QString kind, QString topic,
                      int difficulty, QString explanation, bool reqMate = false) {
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
        ex.explanation = std::move(explanation);
        ex.source = course.source;
        ex.license = course.license;
        ex.language = course.language;
        ex.dataVersion = course.version;
        return ex;
    };

    // Chapter 1: Tactics, Mating Patterns & Coordinates
    LearningChapter ch1;
    ch1.id = QStringLiteral("ch-tactics-mate-coords");
    ch1.title = german ? QStringLiteral("Kapitel 1: Taktik, Mattbilder & Koordinaten")
                       : QStringLiteral("Chapter 1: Tactics, Mating Patterns & Coordinates");

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-tm-fork");
        l.title = german ? QStringLiteral("Taktik: Königsgabel mit dem Springer") : QStringLiteral("Tactics: Royal knight fork");
        l.objective = german ? QStringLiteral("Spiele die entscheidende Springergabel auf König und Turm (e5c6 oder Nc6+).")
                             : QStringLiteral("Play the decisive knight fork attacking king and rook (e5c6 or Nc6+).");
        l.summary = german ? QStringLiteral("Doppelangriffe mit Schach lassen dem Gegner keine Zeit zur Rettung der zweiten Figur.")
                           : QStringLiteral("Double attacks with check leave the opponent no tempo to save the second piece.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-tm-fork-1"), l.title, l.objective,
            QStringLiteral("r3k3/8/8/4N3/8/8/8/4K3 w - - 0 1"),
            {QStringLiteral("e5c6")}, {}, QStringLiteral("move"), QStringLiteral("tactics"), 2,
            german ? QStringLiteral("Sc6+ (e5c6) gabelt König e8 und Turm a8.")
                   : QStringLiteral("Nc6+ (e5c6) forks the king on e8 and the rook on a8.")));
        ch1.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-tm-arabian-mate");
        l.title = german ? QStringLiteral("Mattbild: Arabisches Matt (Turm + Springer)")
                         : QStringLiteral("Mating pattern: Arabian mate (Rook + Knight)");
        l.objective = german ? QStringLiteral("Vollende das Arabische Matt am Brettrand (a7h7 oder Rh7#).")
                             : QStringLiteral("Complete the Arabian mate on the edge of the board (a7h7 or Rh7#).");
        l.summary = german ? QStringLiteral("Turm und Springer harmonieren ideal: Der Springer deckt den Turm und nimmt gleichzeitig das diagonale Fluchtfeld.")
                           : QStringLiteral("Rook and knight coordinate smoothly: the knight protects the rook while covering the diagonal escape square.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-tm-arabian-1"), l.title, l.objective,
            QStringLiteral("7k/R7/5N2/8/8/8/8/6K1 w - - 0 1"),
            {QStringLiteral("a7h7")}, {}, QStringLiteral("move"), QStringLiteral("mating-patterns"), 2,
            german ? QStringLiteral("Th7# ist das klassische Arabische Matt: Sf6 deckt h7 und kontrolliert g8.")
                   : QStringLiteral("Rh7# delivers the classic Arabian mate: Nf6 defends h7 and covers g8."),
            /*reqMate=*/true));
        ch1.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-tm-coords-diag");
        l.title = german ? QStringLiteral("Koordinaten: Lange Diagonale benennen")
                         : QStringLiteral("Coordinates: Naming the long diagonal");
        l.objective = german ? QStringLiteral("Auf welchem Eckfeld endet die helle lange Diagonale, die auf a8 beginnt? (Koordinate eingeben, z. B. h1)")
                             : QStringLiteral("On which corner square does the light long diagonal starting on a8 end? (Enter coordinate, e.g. h1)");
        l.summary = german ? QStringLiteral("Sichere Brettvisualisierung beschleunigt Variantenberechnung und Taktikerkennung.")
                           : QStringLiteral("Fast board visualization speeds up calculation and tactical pattern recognition.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-tm-coord-1"), l.title, l.objective,
            QStringLiteral("b7/8/8/8/8/8/8/4K2k w - - 0 1"),
            {}, {QStringLiteral("h1")}, QStringLiteral("coordinate"), QStringLiteral("coordinates"), 2,
            german ? QStringLiteral("Die helle lange Diagonale verläuft von a8 über d5/e4 bis h1.")
                   : QStringLiteral("The light long diagonal runs from a8 through d5/e4 down to h1.")));
        ch1.lessons.push_back(std::move(l));
    }

    // Chapter 2: Candidate Moves, Calculation, Defense & Attack
    LearningChapter ch2;
    ch2.id = QStringLiteral("ch-calc-defense-attack");
    ch2.title = german ? QStringLiteral("Kapitel 2: Kandidatenzüge, Berechnung, Verteidigung & Angriff")
                       : QStringLiteral("Chapter 2: Candidate Moves, Calculation, Defense & Attack");

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-tm-candidates");
        l.title = german ? QStringLiteral("Kandidatenzüge: Forcierte Züge zuerst prüfen")
                         : QStringLiteral("Candidate moves: Checks, captures, threats first");
        l.objective = german ? QStringLiteral("Finde den forcierten Schachzug, der sofort Material gewinnt (d1d8 oder Qd8+).")
                             : QStringLiteral("Find the forcing check that wins material immediately (d1d8 or Qd8+).");
        l.summary = german ? QStringLiteral("Prüfe bei der Auswahl von Kandidatenzügen systematisch zuerst Schachgebote, dann Schlagzüge und danach konkrete Drohungen.")
                           : QStringLiteral("When listing candidate moves, systematically check checks first, then captures, then concrete threats.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-tm-cand-1"), l.title, l.objective,
            QStringLiteral("6k1/5ppp/8/8/8/8/r4PPP/3Q2K1 w - - 0 1"),
            {QStringLiteral("d1d8")}, {}, QStringLiteral("move"), QStringLiteral("candidate-moves"), 2,
            german ? QStringLiteral("Dd8# (d1d8) setzt sogar sofort Matt – deshalb gehören Schachgebote immer an erste Stelle der Kandidatenzüge.")
                   : QStringLiteral("Qd8# (d1d8) is immediate checkmate — always inspect checks first among candidate moves."),
            /*reqMate=*/true));
        ch2.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-tm-calculation");
        l.title = german ? QStringLiteral("Variantenberechnung: Ablenkung berechnen")
                         : QStringLiteral("Calculation: Deflecting the defender");
        l.objective = german ? QStringLiteral("Die schwarze Dame auf e7 deckt e8. Lenke sie mit einem gewinnbringenden Schlagzug ab (e1e7 oder Rxe7).")
                             : QStringLiteral("The Black queen on e7 defends e8. Capture or deflect to win cleanly (e1e7 or Rxe7).");
        l.summary = german ? QStringLiteral("Saubere Variantenberechnung endet erst in einer ruhigen Stellung ohne taktische Gegenschläge.")
                           : QStringLiteral("Accurate calculation continues until the position is quiet with no tactical counter-blows.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-tm-calc-1"), l.title, l.objective,
            QStringLiteral("6k1/4qppp/8/8/8/8/5PPP/4R1K1 w - - 0 1"),
            {QStringLiteral("e1e7")}, {}, QStringLiteral("move"), QStringLiteral("calculation"), 3,
            german ? QStringLiteral("Te1xe7 gewinnt die ungedeckte Dame und droht gleichzeitig Grundreihenmatt.")
                   : QStringLiteral("Re1xe7 wins the undefended queen while maintaining the back-rank threat.")));
        ch2.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-tm-defense");
        l.title = german ? QStringLiteral("Verteidigung: Luftloch gegen Grundreihenmatt")
                         : QStringLiteral("Defense: Creating luft against back-rank mate");
        l.objective = german ? QStringLiteral("Schwarz droht ...Td1#. Schaffe mit dem h-Bauern ein Luftloch für den König (h2h3 oder h3).")
                             : QStringLiteral("Black threatens ...Rd1#. Create luft for your king with the h-pawn (h2h3 or h3).");
        l.summary = german ? QStringLiteral("Gute Verteidigung erkennt gegnerische Drohungen rechtzeitig und neutralisiert sie ohne strukturelle Schwächen.")
                           : QStringLiteral("Sound defense spots opponent threats early and neutralizes them with minimal concessions.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-tm-def-1"), l.title, l.objective,
            QStringLiteral("3r2k1/5ppp/8/8/8/8/5PPP/6K1 w - - 0 1"),
            {QStringLiteral("h2h3"), QStringLiteral("g2g3"), QStringLiteral("f2f3")}, {},
            QStringLiteral("move"), QStringLiteral("defense"), 2,
            german ? QStringLiteral("h2-h3 (oder g2-g3) gibt dem König ein sicheres Fluchtfeld und verhindert ...Td1#.")
                   : QStringLiteral("h2-h3 (or g2-g3) creates a safe escape square and prevents ...Rd1#.")));
        ch2.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-tm-attack");
        l.title = german ? QStringLiteral("Angriff: Läuferopfer auf h7 vorbereiten")
                         : QStringLiteral("Attack: Classic bishop strike on h7");
        l.objective = german ? QStringLiteral("Leite den Königsangriff mit dem klassischen Opfer auf h7 ein (d3h7 oder Bxh7+).")
                             : QStringLiteral("Launch the kingside attack with the classic bishop sacrifice on h7 (d3h7 or Bxh7+).");
        l.summary = german ? QStringLiteral("Ein erfolgreicher Königsangriff vereint Übermacht am Angriffsflügel mit offenen Linien.")
                           : QStringLiteral("A successful kingside attack combines local piece superiority with open lines.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-tm-atk-1"), l.title, l.objective,
            QStringLiteral("r1bq1rk1/ppp2ppp/2n1p3/3pP3/3P4/3B1N2/PPP2PPP/R1BQ1RK1 w - - 0 8"),
            {QStringLiteral("d3h7")}, {}, QStringLiteral("move"), QStringLiteral("attack"), 3,
            german ? QStringLiteral("Lxh7+! Kxh7 Sg5+ gefolgt von Dh5 bildet das klassische griechische Geschenk.")
                   : QStringLiteral("Bxh7+! Kxh7 Ng5+ followed by Qh5 is the classic Greek Gift sacrifice.")));
        ch2.lessons.push_back(std::move(l));
    }

    // Chapter 3: Time Management, Pawn Structures & Evaluation
    LearningChapter ch3;
    ch3.id = QStringLiteral("ch-time-pawns-eval");
    ch3.title = german ? QStringLiteral("Kapitel 3: Zeitmanagement, Bauernstrukturen & Stellungsbewertung")
                       : QStringLiteral("Chapter 3: Time Management, Pawn Structures & Evaluation");

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-tm-time");
        l.title = german ? QStringLiteral("Zeitmanagement: Kritische Momente erkennen")
                         : QStringLiteral("Time management: Identifying critical moments");
        l.objective = german ? QStringLiteral("Wann sollte in einer Turnierpartie am meisten Bedenkzeit investiert werden: bei erzwungenen Rückschlägen oder bei strukturellen/taktischen Wendepunkten? (Antwort: wendepunkt oder kritisch)")
                             : QStringLiteral("When should you invest the most clock time: on forced recaptures or on critical structural/tactical turning points? (Answer: critical)");
        l.summary = german ? QStringLiteral("Spare Zeit bei forcierten Zügen und investiere sie gezielt in kritische Stellungen, in denen sich der Partiecharakter ändert.")
                           : QStringLiteral("Save time on forced recaptures and invest it in critical positions where the character of the game changes.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-tm-time-1"), l.title, l.objective,
            QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"),
            {}, {QStringLiteral("kritisch"), QStringLiteral("wendepunkt"), QStringLiteral("critical"), QStringLiteral("turning point")},
            QStringLiteral("rule"), QStringLiteral("time-management"), 2,
            german ? QStringLiteral("In kritischen Wendepunkten (Strukturwechsel, Figurenopfer, Übergang ins Endspiel) lohnt sich tiefe Berechnung am meisten.")
                   : QStringLiteral("Deep calculation pays off most at critical turning points (structural changes, sacrifices, endgame transitions).")));
        ch3.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-tm-pawns");
        l.title = german ? QStringLiteral("Bauernstruktur: Isolierten Damenbauern blockieren")
                         : QStringLiteral("Pawn structure: Blockading an isolated queen's pawn");
        l.objective = german ? QStringLiteral("Besetze das ideale Blockadefeld direkt vor dem isolierten schwarzen d5-Bauern mit dem Springer (f3d4 oder Nd4).")
                             : QStringLiteral("Occupy the ideal blockade square directly in front of Black's isolated d5 pawn with your knight (f3d4 or Nd4).");
        l.summary = german ? QStringLiteral("Das Feld direkt vor einem isolierten Bauern kann nie von gegnerischen Bauern angegriffen werden – ideal für einen Springer.")
                           : QStringLiteral("The square directly in front of an isolated pawn can never be attacked by enemy pawns — an ideal outpost for a knight.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-tm-pawn-1"), l.title, l.objective,
            QStringLiteral("r2q1rk1/pp3ppp/2n1pn2/3p4/8/2N2N2/PP2BPPP/R2Q1RK1 w - - 0 11"),
            {QStringLiteral("f3d4")}, {}, QStringLiteral("move"), QStringLiteral("pawn-structures"), 3,
            german ? QStringLiteral("Sd4 blockiert den Isolani auf d5 dauerhaft und aktiviert den Springer im Zentrum.")
                   : QStringLiteral("Nd4 permanently blockades the isolated d5 pawn and centralizes the knight.")));
        ch3.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-tm-eval");
        l.title = german ? QStringLiteral("Stellungsbewertung: Figurenaktivität & Material")
                         : QStringLiteral("Position evaluation: Piece activity & material");
        l.objective = german ? QStringLiteral("Welcher Faktor entscheidet eine Stellung zuerst, wenn alle anderen Faktoren gleich sind: Königssicherheit oder ein Randbauer? (Antwort: königssicherheit oder king safety)")
                             : QStringLiteral("Which factor outweighs a flank pawn when evaluating a middlegame: king safety or a rook pawn? (Answer: king safety)");
        l.summary = german ? QStringLiteral("Systematische Stellungsbewertung prüft fünf Kernfaktoren: Königssicherheit, Material, Figurenaktivität, Bauernstruktur und Raum.")
                           : QStringLiteral("Systematic evaluation checks five core factors: king safety, material, piece activity, pawn structure, and space.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-tm-eval-1"), l.title, l.objective,
            QStringLiteral("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"),
            {}, {QStringLiteral("königssicherheit"), QStringLiteral("koenigssicherheit"), QStringLiteral("king safety")},
            QStringLiteral("rule"), QStringLiteral("evaluation"), 2,
            german ? QStringLiteral("Königssicherheit hat oberste Priorität: Ein ungeschützter König wiegt im Mittelspiel schwerer als ein einzelner Randbauer.")
                   : QStringLiteral("King safety comes first: an exposed king in the middlegame outweighs a single flank pawn.")));
        ch3.lessons.push_back(std::move(l));
    }

    course.chapters.push_back(std::move(ch1));
    course.chapters.push_back(std::move(ch2));
    course.chapters.push_back(std::move(ch3));
    return course;
}

// 1.5.6: Strategy, opening & endgame courses (opposition, key squares, zugzwang,
// and license-checked Syzygy 3-4 tablebase-backed endgame exercises).
inline LearningCourse builtInStrategyAndEndgameCourse(bool german) {
    LearningCourse course;
    course.id = QStringLiteral("zelyra-strategy-endgame-v1");
    course.title = german ? QStringLiteral("Strategie, Eröffnung & Endspiel (Opposition, Zugzwang, Tablebase)")
                          : QStringLiteral("Strategy, Opening & Endgame (Opposition, Zugzwang, Tablebase)");
    course.description = german
        ? QStringLiteral("Aufbaukurs zu Eröffnungsprinzipien, strategischen Vorposten sowie zentralen Endspielkonzepten: Opposition, Schlüsselfelder, Zugzwang und lizenzgeprüfte Syzygy-Endspielaufgaben.")
        : QStringLiteral("Intermediate course covering opening principles, strategic outposts, and essential endgame concepts: opposition, key squares, zugzwang, and license-verified Syzygy endgame tasks.");
    course.language = german ? QStringLiteral("de") : QStringLiteral("en");
    course.version = QStringLiteral("1.0.0");
    course.source = QStringLiteral("ZelyraChess Built-in Curriculum");
    course.license = QStringLiteral("CC-BY-SA-4.0");

    auto makeEx = [&](QString id, QString title, QString objective, QString fen,
                      QStringList uci, QString topic, int difficulty, QString explanation,
                      QString customSource = {}, QString customLicense = {}, bool reqMate = false) {
        LearningExercise ex;
        ex.id = std::move(id);
        ex.title = std::move(title);
        ex.objective = std::move(objective);
        ex.fen = std::move(fen);
        ex.acceptedMovesUci = std::move(uci);
        ex.exerciseKind = QStringLiteral("move");
        ex.topic = std::move(topic);
        ex.difficulty = difficulty;
        ex.requireCheckmate = reqMate;
        ex.explanation = std::move(explanation);
        ex.source = customSource.isEmpty() ? course.source : std::move(customSource);
        ex.license = customLicense.isEmpty() ? course.license : std::move(customLicense);
        ex.language = course.language;
        ex.dataVersion = course.version;
        return ex;
    };

    // Chapter 1: Opening & Strategy
    LearningChapter chOpenStrat;
    chOpenStrat.id = QStringLiteral("ch-opening-strategy");
    chOpenStrat.title = german ? QStringLiteral("Kapitel 1: Eröffnungsprinzipien & Strategie")
                               : QStringLiteral("Chapter 1: Opening Principles & Strategy");

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-se-opening-dev");
        l.title = german ? QStringLiteral("Eröffnung: Schnelle Entwicklung & Druck auf f7")
                         : QStringLiteral("Opening: Rapid development & pressure on f7");
        l.objective = german ? QStringLiteral("Entwickle den weißfeldrigen Läufer aktiv auf die Diagonale a2–g8 (f1c4 oder Bc4).")
                             : QStringLiteral("Develop the light-squared bishop actively onto the a2–g8 diagonal (f1c4 or Bc4).");
        l.summary = german ? QStringLiteral("Zentrum besetzen, Leichtfiguren aktiv entwickeln und früh rochieren sind die Grundpfeiler gesunder Eröffnungsbehandlung.")
                           : QStringLiteral("Control the center, develop minor pieces actively, and castle early — the pillars of sound opening play.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-se-open-1"), l.title, l.objective,
            QStringLiteral("r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3"),
            {QStringLiteral("f1c4"), QStringLiteral("f1b5")}, QStringLiteral("opening"), 2,
            german ? QStringLiteral("Lc4 (Italienisch) bzw. Lb5 (Spanisch) entwickelt eine Leichtfigur, bereitet die kurze Rochade vor und übt Druck im Zentrum aus.")
                   : QStringLiteral("Bc4 (Italian) or Bb5 (Ruy Lopez) develops a minor piece, prepares kingside castling, and exerts central pressure.")));
        chOpenStrat.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-se-outpost");
        l.title = german ? QStringLiteral("Strategie: Starken Vorposten auf d5 besetzen")
                         : QStringLiteral("Strategy: Occupying a strong outpost on d5");
        l.objective = german ? QStringLiteral("Springe mit dem c3-Springer in den unvertreibbaren Vorposten auf d5 (c3d5 oder Nd5).")
                             : QStringLiteral("Place the c3 knight into the permanent outpost on d5 (c3d5 or Nd5).");
        l.summary = german ? QStringLiteral("Ein Vorposten ist ein Feld in der gegnerischen Hälfte, das von keinem gegnerischen Bauern mehr angegriffen werden kann.")
                           : QStringLiteral("An outpost is a square in the opponent's half that can no longer be attacked by enemy pawns.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-se-outpost-1"), l.title, l.objective,
            QStringLiteral("r2q1rk1/pp1nbppp/3p4/4p3/4P3/2N2N2/PPP2PPP/R2Q1RK1 w - - 0 11"),
            {QStringLiteral("c3d5")}, QStringLiteral("strategy"), 3,
            german ? QStringLiteral("Sd5 dominiert das Brett, da Schwarz weder einen c- noch einen e-Bauern auf der 6. Reihe hat, um ihn zu vertreiben.")
                   : QStringLiteral("Nd5 dominates the board because Black has no c- or e-pawn on the 6th rank to challenge it.")));
        chOpenStrat.lessons.push_back(std::move(l));
    }

    // Chapter 2: Endgame Mastery (Opposition, Key Squares, Zugzwang, Syzygy Tablebase)
    LearningChapter chEndgame;
    chEndgame.id = QStringLiteral("ch-endgame-mastery");
    chEndgame.title = german ? QStringLiteral("Kapitel 2: Endspiel (Opposition, Schlüsselfelder, Zugzwang & Tablebase)")
                             : QStringLiteral("Chapter 2: Endgame (Opposition, Key Squares, Zugzwang & Tablebase)");

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-se-opposition");
        l.title = german ? QStringLiteral("Endspiel: Direkte Opposition einnehmen")
                         : QStringLiteral("Endgame: Taking direct opposition");
        l.objective = german ? QStringLiteral("Ziehe mit dem weißen König direkt gegenüber dem schwarzen König, um die Opposition zu gewinnen (d6e6 oder Ke6).")
                             : QStringLiteral("Step directly opposite the Black king to seize direct opposition (d6e6 or Ke6).");
        l.summary = german ? QStringLiteral("Stehen sich beide Könige mit einem Feld Abstand gegenüber, hat die Seite, die NICHT am Zug ist, die Opposition.")
                           : QStringLiteral("When both kings face each other with one square between them, the side NOT to move holds the opposition.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-se-opp-1"), l.title, l.objective,
            QStringLiteral("4k3/8/3K4/4P3/8/8/8/8 w - - 0 1"),
            {QStringLiteral("d6e6")}, QStringLiteral("endgame-opposition"), 3,
            german ? QStringLiteral("Ke6! nimmt die direkte Opposition. Nach Kf8 oder Kd8 dringt der weiße König entscheidend auf die 7. Reihe ein.")
                   : QStringLiteral("Ke6! takes direct opposition. After Kf8 or Kd8, White's king invades decisively on the 7th rank.")));
        chEndgame.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-se-keysquares");
        l.title = german ? QStringLiteral("Endspiel: Schlüsselfelder erobern")
                         : QStringLiteral("Endgame: Reaching the key squares");
        l.objective = german ? QStringLiteral("Betritt mit dem König ein Schlüsselfeld vor deinem Bauern auf e5 (e4d5 oder e4f5).")
                             : QStringLiteral("Advance your king onto a key square ahead of your e5 pawn (e4d5 or e4f5).");
        l.summary = german ? QStringLiteral("Für einen Bauern auf der 5. Reihe sind die drei Felder auf der 6. Reihe (d6, e6, f6) die Schlüsselfelder; davor liegen d5/f5 als Sprungbretter.")
                           : QStringLiteral("Advancing the king ahead of the pawn onto its key squares guarantees promotion regardless of opposition.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-se-key-1"), l.title, l.objective,
            QStringLiteral("4k3/8/8/4P3/4K3/8/8/8 w - - 0 1"),
            {QStringLiteral("e4d5"), QStringLiteral("e4f5")}, QStringLiteral("endgame-key-squares"), 3,
            german ? QStringLiteral("Kd5! (oder Kf5!) bringt den König vor den Bauern und sichert die Kontrolle über die Schlüsselfelder auf der 6. Reihe.")
                   : QStringLiteral("Kd5! (or Kf5!) places the king in front of the pawn and secures control of the 6th-rank key squares.")));
        chEndgame.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-se-zugzwang");
        l.title = german ? QStringLiteral("Endspiel: Zugzwang herbeiführen")
                         : QStringLiteral("Endgame: Forcing zugzwang");
        l.objective = german ? QStringLiteral("Bringe Schwarz mit einem präzisen Königszug in Zugzwang, sodass das Feld e7 geräumt werden muss (d5d6 oder Kd6).")
                             : QStringLiteral("Put Black into zugzwang with a precise king move so Black must yield e7 (d5d6 or Kd6).");
        l.summary = german ? QStringLiteral("Im Zugzwang verschlechtert jeder legale Zug des Gegners seine Stellung – ein zentrales Motiv in Bauern- und Turmendspielen.")
                           : QStringLiteral("In zugzwang, every legal move worsens the opponent's position — a central motif in pawn and rook endgames.");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-se-zug-1"), l.title, l.objective,
            QStringLiteral("3k4/8/4P3/3K4/8/8/8/8 w - - 0 1"),
            {QStringLiteral("d5d6")}, QStringLiteral("endgame-zugzwang"), 3,
            german ? QStringLiteral("Kd6! setzt Schwarz in Zugzwang: Nach ...Ke8 folgt e7 Kf7 Kd7 und der Bauer wandelt unaufhaltsam um.")
                   : QStringLiteral("Kd6! puts Black in zugzwang: after ...Ke8, e7 Kf7 Kd7 promotes the pawn by force.")));
        chEndgame.lessons.push_back(std::move(l));
    }

    {
        LearningLesson l;
        l.id = QStringLiteral("lesson-se-tablebase-krk");
        l.title = german ? QStringLiteral("Tablebase-Endspiel (Syzygy 3-4): Turm & König Matt")
                         : QStringLiteral("Tablebase Endgame (Syzygy 3-4): Rook & King Mate");
        l.objective = german ? QStringLiteral("Setze den schwarzen König im 3-Figuren-Syzygy-Endspiel (KRvK) sofort matt (h1h8 oder Rh8#).")
                             : QStringLiteral("Deliver immediate checkmate in this 3-piece Syzygy endgame (KRvK) (h1h8 or Rh8#).");
        l.summary = german ? QStringLiteral("Lizenzgeprüfte Endspielaufgabe aus dem mitgelieferten 3–4-Figuren-Syzygy-Bestand (KRvK, DTZ=1).")
                           : QStringLiteral("License-verified endgame exercise backed by the bundled 3–4-piece Syzygy tablebase (KRvK, DTZ=1).");
        l.exercises.push_back(makeEx(
            QStringLiteral("ex-se-tb-krk"), l.title, l.objective,
            QStringLiteral("5k2/8/5K2/8/8/8/8/7R w - - 0 1"),
            {QStringLiteral("h1h8")}, QStringLiteral("endgame-tablebase"), 2,
            german ? QStringLiteral("Th8# setzt im KRvK-Tablebase-Endspiel sofort Matt (DTZ = 1).")
                   : QStringLiteral("Rh8# delivers immediate checkmate in the KRvK tablebase endgame (DTZ = 1)."),
            QStringLiteral("ZelyraChess Bundled Syzygy 3-4 Tablebase (KRvK)"),
            QStringLiteral("CC0-1.0"),
            /*reqMate=*/true));
        chEndgame.lessons.push_back(std::move(l));
    }

    course.chapters.push_back(std::move(chOpenStrat));
    course.chapters.push_back(std::move(chEndgame));
    return course;
}

inline std::vector<LearningCourse> builtInCurriculumCourses(bool german) {
    auto courses = builtInAllCourses(german);
    courses.push_back(builtInAdvancedTrainingCourse(german));
    courses.push_back(builtInStrategyAndEndgameCourse(german));
    return courses;
}

} // namespace zelyrachess::learning
