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
