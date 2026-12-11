// Fortress Shield — rule compilation & matching (Chromium 105)
#include "components/fortress_shield/fortress_rules.h"

#include <fstream>
#include <unordered_map>
#include <unordered_set>

#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "net/base/registry_controlled_domains/registry_controlled_domain.h"

namespace fortress_shield {
namespace fortress_rules {

namespace {

using SuffixSet = std::unordered_set<std::string>;

struct CompiledLists {
  // hostname suffix -> category (mis. "doubleclick.net" -> kAds)
  std::unordered_map<std::string, FortressCategory> suffix_map;
  // pattern substring match sederhana (mis. "/analytics.js")
  std::unordered_map<std::string, FortressCategory> path_patterns;
  SuffixSet allow_suffixes;  // filter EasyList @@ whitelist
};

CompiledLists& Get() {
  static CompiledLists lists;
  return lists;
}

FortressCategory CategoryFromFilename(const std::string& name) {
  if (name.find("ads") != std::string::npos) return FortressCategory::kAds;
  if (name.find("analytics") != std::string::npos) return FortressCategory::kAnalytics;
  if (name.find("fingerprint") != std::string::npos) return FortressCategory::kFingerprint;
  if (name.find("replay") != std::string::npos) return FortressCategory::kSessionReplay;
  if (name.find("font") != std::string::npos) return FortressCategory::kFontTracking;
  if (name.find("push") != std::string::npos) return FortressCategory::kPushTracking;
  if (name.find("badware") != std::string::npos) return FortressCategory::kBadware;
  return FortressCategory::kUnknown;
}

}  // namespace

bool CompileDirectory(const base::FilePath& dir) {
  auto& lists = Get();
  lists.suffix_map.clear();
  lists.path_patterns.clear();
  lists.allow_suffixes.clear();

  base::FileEnumerator files(dir, false, base::FileEnumerator::FILES,
                             FILE_PATH_LITERAL("*.txt"));
  for (auto file = files.Next(); !file.empty(); file = files.Next()) {
    const FortressCategory cat = CategoryFromFilename(files.GetInfo().GetName().AsUTF8Unsafe());
    std::ifstream in(file.value());
    std::string line;
    while (std::getline(in, line)) {
      if (line.empty() || line[0] == '#')
        continue;
      if (base::StartsWith(line, "@@", base::CompareCase::SENSITIVE)) {
        lists.allow_suffixes.insert(line.substr(2));
      } else if (line[0] == '/' && line.size() > 3) {
        lists.path_patterns.insert({line, cat});
      } else {
        lists.suffix_map.insert({line, cat});
      }
    }
  }
  return true;
}

bool MatchSuffix(const SuffixSet& set, const std::string& host) {
  std::string h = base::ToLowerASCII(host);
  size_t pos = std::string::npos;
  do {
    if (set.count(h))
      return true;
    pos = h.find('.');
    if (pos == std::string::npos)
      break;
    h = h.substr(pos + 1);
  } while (h.find('.') != std::string::npos);
  return set.count(h) > 0;
}

bool RuleIndexMatch(const GURL& url, const GURL& first_party, ResourceType type) {
  auto& lists = Get();
  const std::string host = url.host();
  if (MatchSuffix(lists.allow_suffixes, host))
    return false;  // whitelist menang
  if (MatchSuffix(lists.suffix_map, host))
    return true;
  const std::string path = base::ToLowerASCII(url.PathForRequest());
  for (const auto& [pat, cat] : lists.path_patterns) {
    if (path.find(base::ToLowerASCII(pat)) != std::string::npos)
      return true;
  }
  return false;
}

FortressCategory CategoryForHost(const std::string& host) {
  auto& lists = Get();
  std::string h = base::ToLowerASCII(host);
  while (true) {
    auto it = lists.suffix_map.find(h);
    if (it != lists.suffix_map.end())
      return it->second;
    size_t pos = h.find('.');
    if (pos == std::string::npos)
      return FortressCategory::kUnknown;
    h = h.substr(pos + 1);
  }
}

bool MatchHostByAddress(const std::string& host) {
  // CNAME uncloaking: dipanggil setelah HostResolver resolve.
  // Match suffix map pada resolved hostname/IP reverse-mapping.
  return MatchSuffix(Get().suffix_map, host);
}

}  // namespace fortress_rules
}  // namespace fortress_shield
