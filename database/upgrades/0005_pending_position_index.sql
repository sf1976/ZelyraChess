ALTER TABLE games ADD COLUMN inline_position_index INTEGER NOT NULL DEFAULT 0
    CHECK (inline_position_index IN (0, 1));

CREATE TABLE pending_position_index (
    game_id INTEGER PRIMARY KEY REFERENCES games(id) ON DELETE CASCADE
);

INSERT INTO pending_position_index(game_id)
SELECT g.id FROM games g
WHERE NOT EXISTS (SELECT 1 FROM game_positions p WHERE p.game_id = g.id);

CREATE TRIGGER games_enqueue_position_index AFTER INSERT ON games
WHEN NEW.inline_position_index = 0 BEGIN
    INSERT INTO pending_position_index(game_id) VALUES (NEW.id);
END;

CREATE TRIGGER games_invalidate_position_index AFTER UPDATE OF pgn ON games
WHEN OLD.pgn IS NOT NEW.pgn BEGIN
    DELETE FROM game_positions WHERE game_id = NEW.id;
    INSERT OR IGNORE INTO pending_position_index(game_id) VALUES (NEW.id);
END;

CREATE TRIGGER game_positions_requeue_on_delete AFTER DELETE ON game_positions
WHEN EXISTS (SELECT 1 FROM games WHERE id = OLD.game_id) BEGIN
    INSERT OR IGNORE INTO pending_position_index(game_id) VALUES (OLD.game_id);
END;
