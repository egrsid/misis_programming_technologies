#!/usr/bin/env sh
# Локальная самопроверка решения против открытых примеров (examples.ndjson).
#
# Использование:
#   ./selfcheck.sh cpp
set -eu

LANG="${1:-cpp}"
DIR="$(cd "$(dirname "$0")" && pwd)"
EXAMPLES="$DIR/examples.ndjson"
BUILD="${TMPDIR:-/tmp}/selfcheck-$(printf %s "$DIR" | cksum | cut -d" " -f1)"

case "$LANG" in
  cpp)    RUN() {
            cmake -S "$DIR/cpp" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release >/dev/null 2>&1
            cmake --build "$BUILD" --target solution >/dev/null 2>&1
            "$BUILD"/solution
          } ;;
  *)
    echo "usage: $0 cpp" >&2
    exit 2 ;;
esac

[ -f "$EXAMPLES" ] || { echo "нет файла examples.ndjson рядом со скриптом" >&2; exit 2; }
command -v python3 >/dev/null 2>&1 || { echo "нужен python3 для разбора примеров" >&2; exit 2; }

pass=0; fail=0
while IFS= read -r line; do
  [ -n "$line" ] || continue
  id=$(printf '%s' "$line"    | python3 -c 'import sys,json;print(json.load(sys.stdin)["id"])')
  inp=$(printf '%s' "$line"   | python3 -c 'import sys,json;print(json.dumps(json.load(sys.stdin)["input"],ensure_ascii=False))')
  exp=$(printf '%s' "$line"   | python3 -c 'import sys,json;print(json.dumps(json.load(sys.stdin)["expected"],ensure_ascii=False))')

  got=$(printf '%s\n' "$inp" | RUN | tr -d '\r\n' || true)
  norm_got=$(printf '%s' "$got" | python3 -c 'import sys,json;print(json.dumps(json.loads(sys.stdin.read() or "null"),ensure_ascii=False))' 2>/dev/null || printf '%s' "$got")
  if [ "$norm_got" = "$exp" ]; then
    pass=$((pass+1)); printf '  ok   %-18s → %s\n' "$id" "$got"
  else
    fail=$((fail+1)); printf '  FAIL %-18s → got=%s exp=%s\n' "$id" "$got" "$exp"
  fi
done < "$EXAMPLES"

echo "---"
echo "passed: $pass, failed: $fail"
[ "$fail" -eq 0 ]
