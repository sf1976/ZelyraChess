ALTER TABLE games ADD COLUMN deleted_at TEXT;
ALTER TABLE games ADD COLUMN time_control TEXT;
ALTER TABLE games ADD COLUMN source_name TEXT;
ALTER TABLE games ADD COLUMN arbiter TEXT;
ALTER TABLE games ADD COLUMN opening_name TEXT;
ALTER TABLE games ADD COLUMN custom_fields_json TEXT;
ALTER TABLE games ADD COLUMN move_hash TEXT CHECK (move_hash IS NULL OR length(move_hash) = 64);

ALTER TABLE players ADD COLUMN fide_id TEXT;

CREATE TABLE player_aliases (
    alias_name TEXT PRIMARY KEY NOT NULL COLLATE NOCASE CHECK (length(alias_name) BETWEEN 1 AND 512),
    canonical_player_id INTEGER NOT NULL REFERENCES players(id) ON DELETE CASCADE,
    created_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ', 'now'))
);

CREATE INDEX games_deleted_at_idx ON games(deleted_at);
CREATE INDEX games_move_hash_idx ON games(move_hash) WHERE move_hash IS NOT NULL;
CREATE INDEX players_fide_id_idx ON players(fide_id) WHERE fide_id IS NOT NULL;
CREATE INDEX player_aliases_canonical_idx ON player_aliases(canonical_player_id);
