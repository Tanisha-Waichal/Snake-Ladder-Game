/*  HistoryAnalyzer.java  -  Unit 6 companion of the C++ Snakes & Ladders game
 *
 *  The C++ game appends one line per finished game to history.log:
 *        winner name , winner type , turns , number of players
 *  This program reads that file and prints statistics.
 *
 *  Compile :  javac HistoryAnalyzer.java
 *  Run     :  java HistoryAnalyzer [path-to-history.log]
 *
 *  Unit 6 topics used here
 *    - class and object, access modifiers (public / protected / default / private)
 *    - single inheritance (BotRecord extends GameRecord) and multilevel
 *      inheritance (LuckyBotRecord extends BotRecord) with the extends keyword
 *    - method overriding with super (describe)
 *    - exception handling: try, catch, throw, finally  (+ a user defined exception)
 *
 *  Java vs C++ (what changes compared with the C++ code)
 *    - every class implicitly extends Object, no multiple inheritance of classes
 *    - methods are virtual by default (no 'virtual' keyword needed)
 *    - garbage collector instead of delete / destructors; 'finally' for cleanup
 *    - no pointers: objects are always handled through references
 */
import java.io.BufferedReader;
import java.io.FileNotFoundException;
import java.io.FileReader;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;

/** User defined (checked) exception. */
class InvalidRecordException extends Exception {
    public InvalidRecordException(String message) {
        super(message);
    }
}

/** One finished game. */
class GameRecord {
    private final String winner;          // private   : only this class
    protected final String kind;          // protected : subclasses and the same package
    final int turns;                      // default   : same package only
    public final int players;             // public    : everybody

    public GameRecord(String winner, String kind, int turns, int players) {
        this.winner = winner;
        this.kind = kind;
        this.turns = turns;
        this.players = players;
    }

    public String getWinner() {
        return winner;
    }

    public boolean isBot() {
        return false;
    }

    public String describe() {
        return winner + " (" + kind + ") won in " + turns + " turns, " + players + " players";
    }

    /** Factory: builds the right subclass from one line of the log file. */
    public static GameRecord parse(String line) throws InvalidRecordException {
        String[] f = line.split(",");
        if (f.length != 4) {
            throw new InvalidRecordException("expected 4 fields but found " + f.length + ": " + line);
        }
        try {
            String name = f[0].trim();
            String kind = f[1].trim();
            int turns = Integer.parseInt(f[2].trim());
            int players = Integer.parseInt(f[3].trim());
            if (kind.equals("LUCKY BOT")) {
                return new LuckyBotRecord(name, turns, players);   // upcast to GameRecord
            }
            if (kind.equals("BOT")) {
                return new BotRecord(name, turns, players);
            }
            return new GameRecord(name, kind, turns, players);
        } catch (NumberFormatException e) {
            throw new InvalidRecordException("turns and players must be numbers: " + line);
        }
    }
}

/** Single inheritance. */
class BotRecord extends GameRecord {
    public BotRecord(String winner, int turns, int players) {
        super(winner, "BOT", turns, players);
    }

    protected BotRecord(String winner, String kind, int turns, int players) {
        super(winner, kind, turns, players);
    }

    @Override
    public boolean isBot() {
        return true;
    }

    @Override
    public String describe() {
        return super.describe() + "  [machine win]";           // reuse the parent version
    }
}

/** Multilevel inheritance: GameRecord -> BotRecord -> LuckyBotRecord. */
class LuckyBotRecord extends BotRecord {
    public LuckyBotRecord(String winner, int turns, int players) {
        super(winner, "LUCKY BOT", turns, players);
    }

    @Override
    public String describe() {
        return super.describe() + "  (rolled twice, kept the best)";
    }
}

public class HistoryAnalyzer {

    public static void main(String[] args) {
        String path = (args.length > 0) ? args[0] : "history.log";
        List<GameRecord> games = new ArrayList<GameRecord>();
        BufferedReader reader = null;
        int skipped = 0;

        try {
            reader = new BufferedReader(new FileReader(path));
            String line;
            while ((line = reader.readLine()) != null) {
                if (line.trim().isEmpty()) {
                    continue;
                }
                try {
                    games.add(GameRecord.parse(line));
                } catch (InvalidRecordException e) {          // bad line: report it and carry on
                    skipped++;
                    System.out.println("Skipping bad line -> " + e.getMessage());
                }
            }
        } catch (FileNotFoundException e) {
            System.out.println("No history yet: play a game first (" + path + " not found).");
            return;
        } catch (IOException e) {
            System.out.println("Could not read " + path + ": " + e.getMessage());
            return;
        } finally {
            try {                                             // finally always runs: close the file
                if (reader != null) {
                    reader.close();
                }
            } catch (IOException ignored) {
                // nothing more we can do
            }
        }

        if (games.isEmpty()) {
            System.out.println("The history file contains no games.");
            return;
        }

        int humanWins = 0;
        int botWins = 0;
        int totalTurns = 0;
        GameRecord fastest = games.get(0);
        for (GameRecord g : games) {                          // polymorphism: g may be any subclass
            if (g.isBot()) {
                botWins++;
            } else {
                humanWins++;
            }
            totalTurns += g.turns;
            if (g.turns < fastest.turns) {
                fastest = g;
            }
        }

        System.out.println("===== Snakes & Ladders history =====");
        System.out.println("Games played : " + games.size() + (skipped > 0 ? " (" + skipped + " bad lines skipped)" : ""));
        System.out.println("Human wins   : " + humanWins);
        System.out.println("Bot wins     : " + botWins);
        System.out.printf("Average turns: %.1f%n", (double) totalTurns / games.size());
        System.out.println("Fastest win  : " + fastest.describe());
        System.out.println("Last games:");
        int from = Math.max(0, games.size() - 5);
        for (int i = games.size() - 1; i >= from; i--) {
            System.out.println("  " + games.get(i).describe());   // dynamic dispatch picks the overridden describe()
        }
    }
}
