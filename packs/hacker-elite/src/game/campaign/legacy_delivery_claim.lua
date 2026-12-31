-- SPDX-License-Identifier: GPL-3.0-or-later

local function matches(body, wording)
  return wording ~= "" and host.contains_literal(body, wording)
end

return {matches = matches}
