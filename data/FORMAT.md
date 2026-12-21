# Input Format

The loader expects two UTF-8/ASCII CSV files with the following headers:

- Stations: `id,name,latitude,longitude,metadata`
- Roads: `source,destination,consumed_kwh,recovered_kwh`

## Parsing rules

- Plain comma-separated fields only (no quoted commas, escape sequences, or multiline values).
- Leading and trailing whitespace around each field is trimmed; trailing empty fields are preserved.
- Blank lines and `#` comment lines after the header are ignored.
- Do not include a UTF-8 BOM.

## Validation rules

- **Stations:** `id` and `name` must be non-empty, and `id` values must be unique. Duplicate `name` values are allowed (queries must then use the station ID). `latitude` and `longitude` are optional, but if one is provided both must be finite numbers in `[-90, 90]` and `[-180, 180]`. `metadata` may be empty.
- **Roads:** `source` and `destination` must reference existing station IDs. `consumed_kwh` and `recovered_kwh` must be finite, non-negative numbers. Reverse directions must be listed explicitly. Parallel edges and self-loops are allowed (a negative-weight self-loop will be rejected later by Johnson's algorithm as a negative cycle).

Errors include the file type (`stations` or `roads`) and line number.
