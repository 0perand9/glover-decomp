# tryreal.sh -- superseded by linked.sh, which does the same swap and restore,
# builds from any checkout, and compares the result instead of running a
# verify that cannot pass yet.  Kept so `sh tryreal.sh` still does something.
exec sh "$(cd "$(dirname "$0")" && pwd)/linked.sh" "$@"
