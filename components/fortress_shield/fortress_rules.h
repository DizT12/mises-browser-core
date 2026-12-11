#ifndef COMPONENTS_FORTRESS_SHIELD_FORTRESS_RULES_H_
#define COMPONENTS_FORTRESS_SHIELD_FORTRESS_RULES_H_

#include "base/files/file_path.h"
#include "url/gurl.h"
#include "components/fortress_shield/fortress_shield_service.h"

namespace fortress_shield {
namespace fortress_rules {

bool CompileDirectory(const base::FilePath& dir);
bool RuleIndexMatch(const GURL& url, const GURL& first_party, ResourceType type);
FortressCategory CategoryForHost(const std::string& host);
bool MatchHostByAddress(const std::string& host);

}  // namespace fortress_rules
}  // namespace fortress_shield

#endif
