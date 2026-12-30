#!/bin/sh
# One-time cleanup: delete the 346 dead pre-rename husk-named duplicate
# paths left behind by the husk -> AppleDroid rename (connector snapshot
# pushes cannot batch-delete). Every path in cleanup-husk-list.txt has a
# renamed AppleDroid counterpart that the build actually uses; the dead
# copies were only excluded in project.yml. Run from build_ipa.sh on main;
# removes itself and its list in the same commit, so it runs exactly once.
set -eu
cd "$(dirname "$0")/.."

LIST=tools/cleanup-husk-list.txt
[ -f "$LIST" ] || exit 0

echo "== Cleanup: removing dead pre-rename husk duplicates =="
# Paths contain no spaces (verified when the list was generated).
# shellcheck disable=SC2046
git rm -q --ignore-unmatch -- $(cat "$LIST")
git rm -q --ignore-unmatch -- "$LIST" tools/cleanup_husk.sh

if git diff --cached --quiet; then
    echo "cleanup: nothing to delete"
    exit 0
fi

git config user.name "github-actions[bot]"
git config user.email "41898282+github-actions[bot]@users.noreply.github.com"
git commit -q -m "cleanup: delete 346 dead pre-rename husk duplicates"
# GITHUB_TOKEN pushes do not retrigger workflows, so no build loop; the
# current run continues and builds the cleaned tree as proof.
git push origin HEAD:main
echo "cleanup: pushed deletion commit"
