#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
echo 'SATURN MOBILE — private GitHub source upload'
echo 'This does not run a cloud build, change billing, or modify your Deep Dig repository.'
echo 'Create a NEW PRIVATE repository named saturn-mobile under your own account.'
echo 'Do not initialize it with a README, license or .gitignore.'
echo 'New repository: https://github.com/new'
echo
read -r -p 'Paste the new repository HTTPS URL: ' repo
repo="${repo%.git}.git"
if [[ ! "$repo" =~ ^https://github\.com/[A-Za-z0-9_-]+/saturn-mobile\.git$ ]]; then
  echo 'Expected https://github.com/YOUR-USERNAME/saturn-mobile.git. Nothing uploaded.'
  exit 1
fi
echo "Destination: $repo"
read -r -p 'Confirm this is your NEW, EMPTY, PRIVATE repository (type PRIVATE): ' confirm
if [[ "$confirm" != PRIVATE ]]; then echo 'Cancelled.'; exit 1; fi
# Do not push from an existing Git checkout, or accidentally modify a parent repository.
if [[ -e .git ]] || git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  echo 'This directory is already in a Git checkout. Use a fresh extraction of this ZIP.'
  exit 1
fi
remote_refs="$(git ls-remote "$repo")"
if [[ -n "$remote_refs" ]]; then
  echo 'Repository is not empty. Stopped without uploading.'
  exit 1
fi
git init
git symbolic-ref HEAD refs/heads/main
git add -- .
git -c user.name='Saturn Mobile' -c user.email='saturn-mobile@users.noreply.github.com' commit -m 'Add Saturn Mobile iOS source and manual unsigned build'
git remote add origin "$repo"
git push -u origin main
echo
echo "Source uploaded. No build was started."
echo "First check billing: https://github.com/settings/billing"
echo "Then open ${repo%.git}/actions and manually run Build Saturn iPhone."
echo 'If GitHub requests credentials, use existing authenticated Git or a repo-scoped token as instructed in START-HERE.txt. Never paste passwords/tokens into chat.'
