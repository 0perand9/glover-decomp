#!/usr/bin/env bash
# Undo an uncommitted split_headers.py write: the three old headers back from
# git, every generated module header removed.
cd "$(dirname "$0")/../.."
git checkout -- include/structs.h include/functions.h include/variables.h
git ls-files --others --exclude-standard include | xargs -r rm -f
