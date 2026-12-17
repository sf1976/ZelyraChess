CREATE INDEX players_name_nocase_idx ON players(name COLLATE NOCASE);
CREATE INDEX events_identity_idx ON events(name COLLATE NOCASE, site, start_date);
