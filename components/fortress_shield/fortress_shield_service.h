// Fortress Shield — engine header (Chromium 105)
#ifndef COMPONENTS_FORTRESS_SHIELD_FORTRESS_SHIELD_SERVICE_H_
#define COMPONENTS_FORTRESS_SHIELD_FORTRESS_SHIELD_SERVICE_H_

#include <string>

#include "base/files/file_path.h"
#include "base/memory/singleton.h"
#include "base/strings/string_piece.h"
#include "url/gurl.h"
#include "url/scheme_host_port.h"

namespace fortress_shield {

enum class FortressCategory {
  kUnknown, kAds, kAnalytics, kFingerprint, kSessionReplay,
  kFontTracking, kPushTracking, kBadware,
};

enum class ShieldMode { kOff, kStandard, kStrict, kAggressive };

enum class Reason { kNone, kRuleMatch, kCategoryThirdParty, kCategoryAny, kCnameCloak };

struct FortressDecision {
  bool blocked = false;
  Reason reason = Reason::kNone;
  static FortressDecision Allow() { return FortressDecision{}; }
  static FortressDecision Block(Reason r) { return FortressDecision{true, r}; }
};

enum class ResourceType { kOther, kScript, kImage, kXhr, kSubframe };

class FortressShieldService {
 public:
  static FortressShieldService* GetInstance();
  void LoadRules(const base::FilePath& lists_dir);
  void SetMode(ShieldMode mode);
  FortressDecision CheckRequest(const GURL& request_url,
                                const GURL& first_party_url,
                                ResourceType resource_type) const;
  bool IsBlockedCategory(FortressCategory c) const;
  void AddUserAllow(const std::string& host);
  void RemoveUserAllow(const std::string& host);

 private:
  friend struct base::DefaultSingletonTraits<FortressShieldService>;
  FortressShieldService();
  ~FortressShieldService();

  class RuleIndex {
   public:
    bool Match(const GURL& url, const GURL& first_party, ResourceType t) const;
    FortressCategory CategoryForHost(const std::string& host) const;
    bool MatchHostByAddress(const std::string& host) const;
    bool loaded = false;
    // Impl detail: compiled suffix sets + regex pool (fortress_rules.cc)
    void* impl_ = nullptr;
  } rule_index_;

  base::flat_set<std::string> user_allowlist_;
  ShieldMode mode_ = ShieldMode::kStrict;  // default lebih ketat dari Brave
  bool lists_loaded_ = false;

  struct Stats { int blocked = 0; int allowed = 0; void Reset() { blocked = allowed = 0; } } stats_;
};

}  // namespace fortress_shield

#endif  // COMPONENTS_FORTRESS_SHIELD_FORTRESS_SHIELD_SERVICE_H_
