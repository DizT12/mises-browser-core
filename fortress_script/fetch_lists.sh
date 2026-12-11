#!/usr/bin/env bash
# Fetch & gabungkan EasyList/EasyPrivacy/uBO lists ke fortress_lists/
set -euo pipefail
DIR="$(dirname "$0")/../chromium_src/components/fortress_shield/fortress_lists"
mkdir -p "$DIR"

curl -sf https://easylist.to/easylist/easylist.txt -o /tmp/easylist.txt
curl -sf https://easylist.to/easylist/easyprivacy.txt -o /tmp/easyprivacy.txt

python3 - "$DIR" <<'PY'
import sys, os
d = sys.argv[1]
ads, track = [], []
for src, bucket in (("/tmp/easylist.txt", ads), ("/tmp/easyprivacy.txt", track)):
    for line in open(src, encoding="utf-8", errors="ignore"):
        line = line.strip()
        if not line or line.startswith(("!", "[", "@@")):
            continue
        if line.startswith("||") and line.endswith("^"):
            host = line[2:-1].split("/")[0]
            bucket.append(host)
open(os.path.join(d, "ads_easylist.txt"), "w").write("\n".join(sorted(set(ads))))
open(os.path.join(d, "analytics_easyprivacy.txt"), "w").write("\n".join(sorted(set(track))))
print(f"ads={len(set(ads))} analytics={len(set(track))}")
PY
echo "Lists siap."
