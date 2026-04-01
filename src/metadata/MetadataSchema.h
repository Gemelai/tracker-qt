#pragma once

namespace Schema {

// SQL to create all tables
constexpr const char *CreateTables = R"SQL(
CREATE TABLE IF NOT EXISTS directory_state (
    path TEXT PRIMARY KEY,
    view_mode INTEGER DEFAULT 1,
    icon_size INTEGER DEFAULT 48,
    primary_sort TEXT DEFAULT 'name',
    secondary_sort TEXT,
    reverse_sort INTEGER DEFAULT 0,
    list_origin_x REAL DEFAULT 0,
    list_origin_y REAL DEFAULT 0,
    icon_origin_x REAL DEFAULT 0,
    icon_origin_y REAL DEFAULT 0,
    window_x REAL DEFAULT -1,
    window_y REAL DEFAULT -1,
    window_w REAL DEFAULT 700,
    window_h REAL DEFAULT 500,
    columns_json TEXT,
    background_image TEXT
);

CREATE TABLE IF NOT EXISTS file_metadata (
    path TEXT PRIMARY KEY,
    parent_dir TEXT NOT NULL,
    name TEXT NOT NULL,
    size INTEGER,
    modified INTEGER,
    created INTEGER,
    mime_type TEXT,
    is_dir INTEGER,
    tags TEXT,
    pose_x REAL DEFAULT -1,
    pose_y REAL DEFAULT -1
);

CREATE INDEX IF NOT EXISTS idx_file_parent ON file_metadata(parent_dir);
CREATE INDEX IF NOT EXISTS idx_file_mime ON file_metadata(mime_type);
CREATE INDEX IF NOT EXISTS idx_file_name ON file_metadata(name);
CREATE INDEX IF NOT EXISTS idx_file_size ON file_metadata(size);
CREATE INDEX IF NOT EXISTS idx_file_modified ON file_metadata(modified);

CREATE TABLE IF NOT EXISTS live_queries (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT,
    predicate TEXT NOT NULL,
    mode INTEGER DEFAULT 0,
    root_paths TEXT,
    mime_filter TEXT,
    created INTEGER
);
)SQL";

} // namespace Schema
