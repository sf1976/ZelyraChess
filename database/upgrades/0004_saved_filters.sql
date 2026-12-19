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
