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
