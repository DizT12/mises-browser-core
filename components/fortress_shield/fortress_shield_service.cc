// Fortress Shield — strict network request blocker (Chromium 105 / Mises fork)
// Deny-by-default checkpoint di network service. Mirip Brave Shields tapi
// agresif: blocklist kategori lokal + CNAME uncloaking + first-party tracker match.

#include "components/fortress_shield/fortress_shield_service.h"

#include <algorithm>
#include <utility>

#include "base/containers/flat_set.h"
#include "base/strings/string_util.h"
#include "components/fortress_shield/fortress_rules.h"
#include "net/base/url_util.h"

namespace fortress_shield {

namespace {

// Kategori yang diblok by default di strict mode.
constexpr FortressCategory kDefaultBlockedCategories[] = {
    FortressCategory::kAds,
    FortressCategory::kAnalytics,
    FortressCategory::kFingerprint,
    FortressCategory::kSessionReplay,
    FortressCategory::kFontTracking,
    FortressCategory::kPushTracking,
};

bool IsThirdParty(const GURL& request_url, const GURL& first_party_url) {
  if (!first_party_url.is_valid() || first_party_url.is_empty())
    return false;  // gak ada konteks first-party: perlakukan sama
  return net::registry_controlled_domains::SameDomainOrHost(
      request_url, first_party_url,
      net::registry_controlled_domains::PRIVATE_REGISTRY);
}

}  // namespace

FortressShieldService::FortressShieldService() = default;
FortressShieldService::~FortressShieldService() = default;

// static
FortressShieldService* FortressShieldService::GetInstance() {
  return base::Singleton<FortressShieldService,
                         base::LeakySingletonTraits<FortressShieldService>>::get();
}

void FortressShieldService::LoadRules(const base::FilePath& lists_dir) {
  // Parse semua file kategori di lists_dir menjadi suffix-set + regex pool.
  // File format: satu hostname/pattern per baris, komentar '#'.
  rule_index_ = fortress_rules::CompileDirectory(lists_dir);
  lists_loaded_ = true;
}

void FortressShieldService::SetMode(ShieldMode mode) {
  mode_ = mode;
  if (mode == ShieldMode::kOff)
    stats_.Reset();
}

FortressDecision FortressShieldService::CheckRequest(
    const GURL& request_url,
    const GURL& first_party_url,
    ResourceType resource_type) const {
  if (mode_ == ShieldMode::kOff)
    return FortressDecision::Allow();

  // 1. User whitelist (per-site, paling tinggi prioritas).
  if (user_allowlist_.contains(request_url.host()))
    return FortressDecision::Allow();

  // 2. Embedded rule index (EasyList/EasyPrivacy kompile + kategori).
  if (rule_index_.Match(request_url, first_party_url, resource_type))
    return FortressDecision::Block(Reason::kRuleMatch);

  // 3. Kategori host: third-party ke kategori terblokir SELALU keblok
  //    di strict mode — tidak seperti Brave yang kadang cuma downgrade.
  const bool third_party = IsThirdParty(request_url, first_party_url);
  const FortressCategory cat = rule_index_.CategoryForHost(request_url.host());
  if (cat != FortressCategory::kUnknown) {
    if (mode_ == ShieldMode::kStrict && third_party &&
        IsBlockedCategory(cat))
      return FortressDecision::Block(Reason::kCategoryThirdParty);
    if (mode_ == ShieldMode::kAggressive)  // strict juga blokir first-party
      return FortressDecision::Block(Reason::kCategoryAny);
  }

  // 4. CNAME/IP uncloaking: kategori dipaksa ikut IP tujuan, bukan hostname.
  if (third_party || mode_ == ShieldMode::kAggressive) {
    if (rule_index_.MatchHostByAddress(request_url.HostPortPair().host()))
      return FortressDecision::Block(Reason::kCnameCloak);
  }

  return FortressDecision::Allow();
}

bool FortressShieldService::IsBlockedCategory(FortressCategory c) const {
  for (auto k : kDefaultBlockedCategories) {
    if (k == c)
      return true;
  }
  return false;
}

void FortressShieldService::AddUserAllow(const std::string& host) {
  user_allowlist_.insert(host);
}

void FortressShieldService::RemoveUserAllow(const std::string& host) {
  user_allowlist_.erase(host);
}

}  // namespace fortress_shield
