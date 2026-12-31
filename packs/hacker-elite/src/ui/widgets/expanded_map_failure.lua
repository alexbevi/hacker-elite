-- SPDX-License-Identifier: GPL-3.0-or-later

local failure = (...).map_failure

local function compose()
  failure.compose()
  failure.feedback("hover")
  failure.feedback("request")
  return nil
end

return { compose = compose }
