-- SPDX-License-Identifier: GPL-3.0-or-later

local topics = (...).service_topics

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = topics.operation }
