CREATE TABLE database_metadata (
    key TEXT PRIMARY KEY NOT NULL,
    value TEXT NOT NULL
);

CREATE TABLE players (
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL,
    federation_code TEXT,
    birth_year INTEGER CHECK (birth_year IS NULL OR birth_year BETWEEN 1800 AND 2200),
    sex TEXT CHECK (sex IS NULL OR sex IN ('female', 'male', 'other', 'unknown'))
);

CREATE TABLE events (
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL,
    site TEXT,
    start_date TEXT,
    end_date TEXT,
    country_code TEXT,
    event_type TEXT
);

CREATE TABLE games (
    id INTEGER PRIMARY KEY,
    event_id INTEGER REFERENCES events(id) ON DELETE SET NULL,
    white_player_id INTEGER REFERENCES players(id) ON DELETE SET NULL,
    black_player_id INTEGER REFERENCES players(id) ON DELETE SET NULL,
    played_on TEXT,
    round TEXT,
    result TEXT NOT NULL DEFAULT '*'
        CHECK (result IN ('1-0', '0-1', '1/2-1/2', '*')),
    white_elo INTEGER CHECK (white_elo IS NULL OR white_elo BETWEEN 0 AND 4000),
    black_elo INTEGER CHECK (black_elo IS NULL OR black_elo BETWEEN 0 AND 4000),
    eco TEXT CHECK (eco IS NULL OR length(eco) BETWEEN 3 AND 4),
    variant TEXT NOT NULL DEFAULT 'standard'
        CHECK (variant IN ('standard', 'chess960')),
    start_fen TEXT,
    ply_count INTEGER NOT NULL DEFAULT 0 CHECK (ply_count >= 0),
    pgn TEXT NOT NULL DEFAULT '',
    source_sha256 TEXT CHECK (source_sha256 IS NULL OR length(source_sha256) = 64)
);

CREATE INDEX games_played_on_idx ON games(played_on);
CREATE INDEX games_white_player_date_idx ON games(white_player_id, played_on);
CREATE INDEX games_black_player_date_idx ON games(black_player_id, played_on);
CREATE INDEX games_event_round_idx ON games(event_id, round);
CREATE INDEX games_result_idx ON games(result);
CREATE INDEX games_eco_idx ON games(eco);
CREATE UNIQUE INDEX games_source_sha256_idx ON games(source_sha256) WHERE source_sha256 IS NOT NULL;

CREATE INDEX players_name_nocase_idx ON players(name COLLATE NOCASE);
CREATE INDEX events_identity_idx ON events(name COLLATE NOCASE, site, start_date);

CREATE TABLE game_positions (
    game_id INTEGER NOT NULL REFERENCES games(id) ON DELETE CASCADE,
    position_hash TEXT NOT NULL CHECK (length(position_hash) = 16),
    position_key TEXT NOT NULL,
    material_signature TEXT NOT NULL CHECK (length(material_signature) = 24),
    first_ply INTEGER NOT NULL CHECK (first_ply >= 0),
    PRIMARY KEY (game_id, position_hash, position_key)
);

CREATE INDEX game_positions_hash_idx ON game_positions(position_hash, position_key, game_id);
CREATE INDEX game_positions_material_idx ON game_positions(material_signature, game_id);

CREATE TABLE saved_game_filters (
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL COLLATE NOCASE UNIQUE CHECK (length(name) BETWEEN 1 AND 128),
    player_name TEXT CHECK (player_name IS NULL OR length(player_name) BETWEEN 1 AND 512),
    minimum_elo INTEGER CHECK (minimum_elo IS NULL OR minimum_elo BETWEEN 0 AND 4000),
    maximum_elo INTEGER CHECK (maximum_elo IS NULL OR maximum_elo BETWEEN 0 AND 4000),
    eco TEXT CHECK (eco IS NULL OR length(eco) BETWEEN 3 AND 4),
    date_from TEXT,
    date_to TEXT,
    result TEXT CHECK (result IS NULL OR result IN ('1-0', '0-1', '1/2-1/2', '*')),
    event_name TEXT CHECK (event_name IS NULL OR length(event_name) BETWEEN 1 AND 512),
    CHECK (minimum_elo IS NULL OR maximum_elo IS NULL OR minimum_elo <= maximum_elo),
    CHECK (date_from IS NULL OR date_to IS NULL OR date_from <= date_to)
);

CREATE TABLE game_analysis (
    game_id INTEGER NOT NULL REFERENCES games(id) ON DELETE CASCADE,
    ply INTEGER NOT NULL CHECK (ply BETWEEN 0 AND 20000),
    engine_fingerprint TEXT NOT NULL CHECK (length(engine_fingerprint) = 64),
    depth INTEGER NOT NULL CHECK (depth BETWEEN 1 AND 256),
    multipv INTEGER NOT NULL CHECK (multipv BETWEEN 1 AND 8),
    position_fen TEXT NOT NULL CHECK (length(position_fen) BETWEEN 1 AND 256),
    chess960 INTEGER NOT NULL CHECK (chess960 IN (0, 1)),
    score_type TEXT NOT NULL CHECK (score_type IN ('cp', 'mate')),
    score_white INTEGER NOT NULL CHECK (score_white BETWEEN -1000000 AND 1000000),
    pv_uci_json TEXT NOT NULL CHECK (length(pv_uci_json) <= 65536),
    info_json TEXT NOT NULL CHECK (length(info_json) <= 262144),
    provenance_json TEXT NOT NULL CHECK (length(provenance_json) BETWEEN 2 AND 1048576),
    updated_utc TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')),
    PRIMARY KEY (game_id, ply, engine_fingerprint, depth, multipv)
);

CREATE INDEX game_analysis_lookup_idx ON game_analysis(game_id, ply, depth DESC);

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

CREATE TABLE pgn_import_progress (
    source_path TEXT NOT NULL,
    source_sha256 TEXT NOT NULL CHECK (length(source_sha256) = 64),
    record_limit INTEGER NOT NULL CHECK (record_limit >= 0),
    source_size INTEGER NOT NULL CHECK (source_size >= 0),
    next_offset INTEGER NOT NULL CHECK (next_offset BETWEEN 0 AND source_size),
    processed_games INTEGER NOT NULL CHECK (processed_games >= 0),
    completed INTEGER NOT NULL CHECK (completed IN (0, 1)),
    updated_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ', 'now')),
    PRIMARY KEY (source_path, source_sha256, record_limit)
);
