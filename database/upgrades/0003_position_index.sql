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
