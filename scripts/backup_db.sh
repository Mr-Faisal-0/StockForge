#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
BACKUP_DIR="${REPO_ROOT}/backups"
mkdir -p "${BACKUP_DIR}"

DB_HOST="${STOCKFORGE_DB_HOST:-127.0.0.1}"
DB_PORT="${STOCKFORGE_DB_CLASSIC_PORT:-3306}"
DB_USER="${STOCKFORGE_DB_USER:-root}"
DB_PASS="${STOCKFORGE_DB_PASSWORD:-}"
DB_NAME="${STOCKFORGE_DB_NAME:-stockforge}"

TIMESTAMP="$(date +"%Y%m%d_%H%M%S")"
OUT_FILE="${1:-${BACKUP_DIR}/stockforge_${TIMESTAMP}.sql}"

DUMP_ARGS=(
    -h "${DB_HOST}"
    -P "${DB_PORT}"
    -u "${DB_USER}"
    --single-transaction
    --set-gtid-purged=OFF
    --routines
    --triggers
    --events
    --databases "${DB_NAME}"
)
if [[ -n "${DB_PASS}" ]]; then
    DUMP_ARGS+=("-p${DB_PASS}")
fi

echo "Creating consistent MySQL backup of '${DB_NAME}' -> ${OUT_FILE}"
mysqldump "${DUMP_ARGS[@]}" > "${OUT_FILE}"
ls -lh "${OUT_FILE}"
echo "Backup complete."
