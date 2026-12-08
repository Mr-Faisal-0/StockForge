#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

DB_HOST="${STOCKFORGE_DB_HOST:-127.0.0.1}"
DB_PORT="${STOCKFORGE_DB_CLASSIC_PORT:-3306}"
DB_USER="${STOCKFORGE_DB_USER:-root}"
DB_PASS="${STOCKFORGE_DB_PASSWORD:-}"

MYSQL_ARGS=(-h "${DB_HOST}" -P "${DB_PORT}" -u "${DB_USER}")
if [[ -n "${DB_PASS}" ]]; then
    MYSQL_ARGS+=("-p${DB_PASS}")
fi

echo "Initializing StockForge MySQL schema..."
mysql "${MYSQL_ARGS[@]}" < "${REPO_ROOT}/sql/schema.sql"

echo "Loading StockForge seed dataset..."
mysql "${MYSQL_ARGS[@]}" < "${REPO_ROOT}/sql/seed.sql"

echo "StockForge database setup complete."
