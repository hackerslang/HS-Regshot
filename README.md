# HS-Regshot
An improved version of Regshot

## JSON comparison reports

When an HTML comparison report is generated, Regshot also creates a UTF-8
JSON file with the same base name in the output directory. Existing JSON files
are never overwritten; if the companion file cannot be created, Regshot reports
an error and retains the HTML report. Text reports are unchanged.

The JSON contains `comment`, two `shots` (each with `date_time`, `computer`,
and `username`), `total_changes`, and `changes`. The latter contains a stable
category for each added, deleted, or modified type, including empty categories.
Each category has a `count` and an `entries` array; each entry's `lines` array
contains the same formatted result strings used in the HTML report, before HTML
line wrapping. Modified entries may contain both old and new values in their
lines. These strings follow the existing report formatting and settings, including
any configured binary-data output limit.
