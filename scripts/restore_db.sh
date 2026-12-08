#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 ]]; then
    echo "Usage: $0 <path-to-backup.sql>"
    exit 1
fi

BACKUP_FILE="$1"
if [[ ! -f "${BACKUP_FILE}" ]]; then
    echo "Error: backup file not found: ${BACKUP_FILE}"
    exit 1
fi

DB_HOST="${STOCKFORGE_DB_HOST:-127.0.0.1}"
DB_PORT="${STOCKFORGE_DB_CLASSIC_PORT:-3306}"
DB_USER="${STOCKFORGE_DB_USER:-root}"
DB_PASS="${STOCKFORGE_DB_PASSWORD:-}"

MYSQL_ARGS=(-h "${DB_HOST}" -P "${DB_PORT}" -u "${DB_USER}")
if [[ -n "${DB_PASS}" ]]; then
    MYSQL_ARGS+=("-p${DB_PASS}")
fi

echo "Restoring StockForge database from ${BACKUP_FILE}..."
mysql "${MYSQL_ARGS[@]}" < "${BACKUP_FILE}"
echo "Restore complete."
