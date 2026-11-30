#!/bin/bash
# Check the latest CI run for the AuraLB branch and print the compile errors
# as annotations, because the raw log CDN is not reachable from the sandbox.
cd /home/user/AuraLB || exit 1

RUN="${1:-$(gh run list --branch arena/3d248543-auralb --limit 1 --json databaseId --jq '.[0].databaseId')}"
echo "run: $RUN"

STATUS=$(gh api "repos/BHAI-DHEERAJ/AuraLB/actions/runs/$RUN" --jq '.status + " " + .conclusion')
echo "status: $STATUS"

SUITE=$(gh api "repos/BHAI-DHEERAJ/AuraLB/actions/runs/$RUN" --jq .check_suite_id 2>/dev/null)
if [ -n "$SUITE" ] && [ "$SUITE" != "null" ]; then
  for CR in $(gh api "repos/BHAI-DHEERAJ/AuraLB/check-suites/$SUITE/check-runs" --jq '.check_runs[].id' 2>/dev/null); do
    gh api "repos/BHAI-DHEERAJ/AuraLB/check-runs/$CR/annotations" --jq '.[] | .message' 2>/dev/null \
      | grep -v "Node.js 20 is deprecated" \
      | grep -v "Artifact storage quota" \
      | grep -v "More info on storage limits"
  done
fi
