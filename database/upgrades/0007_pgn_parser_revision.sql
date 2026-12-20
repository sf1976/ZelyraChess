ALTER TABLE pgn_import_progress
    ADD COLUMN parser_revision INTEGER NOT NULL DEFAULT 1 CHECK (parser_revision > 0);
